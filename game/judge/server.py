#!/usr/bin/env python3
"""
Exam Quest local judge: serves the game and compiles super boss submissions with the real cc.

    python3 game/judge/server.py [port]        (or: make game)

POST /api/judge  {"ex": "vbc", "files": {"vbc.c": "..."}, "compile_only": false}
  -> {"compile": {"ok": bool, "log": str, "diags": [...]}, "tests": [...], "passed": n, "total": n}

Expected output is never stored: each test is also run against the reference solution
(game/solutions/<rank>/...) and stdout + exit code are compared. Only stdlib, no node.
"""
import hashlib
import http.server
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import webbrowser

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(GAME)
JUDGE = os.path.join(GAME, 'judge')
CC = os.environ.get('CC', 'cc')
CFLAGS = ['-Wall', '-Wextra', '-Werror']
OUT_CAP = 64 * 1024
DIAG = re.compile(r'^([^\s:][^:]*):(\d+):(\d+): (error|warning|note): (.*)$')

CACHE = {}
CACHE_LOCK = threading.Lock()


def load_tests():
    with open(os.path.join(JUDGE, 'tests.json')) as f:
        return {k: v for k, v in json.load(f).items() if not k.startswith('_')}


def run(cmd, cwd, stdin=b'', timeout=10):
    """Run in its own process group so a timeout also kills grandchildren (sandbox, picoshell)."""
    p = subprocess.Popen(cmd, cwd=cwd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, start_new_session=True)
    try:
        out, err = p.communicate(stdin, timeout=timeout)
        timed_out = False
    except subprocess.TimeoutExpired:
        os.killpg(p.pid, signal.SIGKILL)
        out, err = p.communicate()
        timed_out = True
    try:
        os.killpg(p.pid, signal.SIGKILL)  # stray children left running
    except (ProcessLookupError, PermissionError):
        pass
    code = p.returncode
    status = 'timeout' if timed_out else (f'signal {-code} ({signal.Signals(-code).name})' if code < 0 else f'exit {code}')
    return {'out': out[:OUT_CAP].decode('utf-8', 'replace'), 'err': err[:OUT_CAP].decode('utf-8', 'replace'),
            'code': code, 'status': status, 'timeout': timed_out}


def build(spec, files, cflags, work):
    """Compile the player's (or reference) files with -Werror, then link with the harness."""
    os.makedirs(work, exist_ok=True)
    for name, text in files.items():
        with open(os.path.join(work, name), 'w') as f:
            f.write(text)
    objs, log = [], ''
    for name in files:
        if not name.endswith('.c'):
            continue
        obj = name[:-2] + '.o'
        r = run([CC, *CFLAGS, *cflags, '-c', name, '-o', obj], work, timeout=60)
        log += r['err']
        if r['code'] != 0:
            return None, log
        objs.append(obj)
    if spec.get('harness'):
        shutil.copy(os.path.join(JUDGE, 'harness', spec['harness']), os.path.join(work, 'judge_main.c'))
        shutil.copy(os.path.join(JUDGE, 'harness', 'fds.h'), os.path.join(work, 'fds.h'))
        r = run([CC, '-w', '-I.', *cflags, '-c', 'judge_main.c', '-o', 'judge_main.o'], work, timeout=60)
        if r['code'] != 0:
            return None, log + r['err']
        objs.append('judge_main.o')
    r = run([CC, *objs, '-o', 'prog', *spec.get('link', [])], work, timeout=60)
    log += r['err']
    return (os.path.join(work, 'prog') if r['code'] == 0 else None), log


def reference_files(spec):
    files = {}
    for name in spec['files']:
        with open(os.path.join(GAME, 'solutions', spec['rank'], name)) as f:
            files[name] = f.read()
    if spec.get('header'):
        with open(os.path.join(ROOT, '.resources', spec['header'])) as f:
            files[os.path.basename(spec['header'])] = f.read()
    return files


def stdin_of(t):
    rep = t.get('stdin_repeat')
    return ((rep[0] * rep[1]) if rep else '').encode() + t.get('stdin', '').encode()


def expected(ex, spec, t):
    """Reference output for one test, cached until the solution file changes."""
    ref = reference_files(spec)
    key = hashlib.sha1(json.dumps([ex, ref, t, spec.get('harness')], sort_keys=True).encode()).hexdigest()
    with CACHE_LOCK:
        if key in CACHE:
            return CACHE[key]
    work = tempfile.mkdtemp(prefix='eq-ref-')
    try:
        prog, log = build(spec, ref, t.get('cflags', []), work)
        if not prog:
            raise RuntimeError(f'reference solution for {ex} does not compile:\n{log}')
        res = run([prog, *t.get('args', [])], work, stdin_of(t), t.get('timeout', 10))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    with CACHE_LOCK:
        CACHE[key] = res
    return res


def norm(out, sort):
    lines = out.split('\n')
    return sorted(lines) if sort else lines


def judge(ex, files, compile_only):
    tests = load_tests()
    if ex not in tests:
        return {'error': f'no tests for {ex}'}
    spec = tests[ex]
    allowed = set(spec['files']) | ({os.path.basename(spec['header'])} if spec.get('header') else set())
    files = {n: t for n, t in files.items() if n in allowed}
    work = tempfile.mkdtemp(prefix='eq-')
    try:
        builds, results = {}, []
        first_flags = (spec['tests'][0].get('cflags', []) if spec['tests'] else [])
        prog, log = build(spec, files, first_flags, os.path.join(work, 'b0'))
        builds[tuple(first_flags)] = prog
        diags = []
        for line in log.splitlines():
            m = DIAG.match(line)
            if m and m.group(1) in files:
                diags.append({'file': m.group(1), 'line': int(m.group(2)), 'col': int(m.group(3)), 'kind': m.group(4), 'msg': m.group(5)})
        comp = {'ok': bool(prog), 'log': log.replace(work, '.'), 'diags': diags,
                'cmd': f"{CC} {' '.join(CFLAGS)} {' '.join(n for n in files if n.endswith('.c'))}"}
        if not prog or compile_only:
            return {'compile': comp, 'tests': [], 'passed': 0, 'total': len(spec['tests'])}
        for i, t in enumerate(spec['tests']):
            flags = tuple(t.get('cflags', []))
            if flags not in builds:
                builds[flags], _ = build(spec, files, list(flags), os.path.join(work, f'b{len(builds)}'))
            want = expected(ex, spec, t)
            stdin = stdin_of(t)
            row = {'name': t['name'], 'args': t.get('args', []), 'stdin': stdin.decode()[:400] + ('…' if len(stdin) > 400 else ''),
                   'want': want['out'], 'want_status': want['status'], 'sort': bool(spec.get('sort'))}
            if not builds[flags]:
                row.update(ok=False, got='', status=f"does not compile with {' '.join(flags)}")
            else:
                got = run([builds[flags], *t.get('args', [])], os.path.dirname(builds[flags]), stdin, t.get('timeout', 10))
                ok = norm(got['out'], spec.get('sort')) == norm(want['out'], spec.get('sort')) and got['code'] == want['code']
                row.update(ok=ok, got=got['out'], status=got['status'], stderr=got['err'][:2000])
            results.append(row)
        return {'compile': comp, 'tests': results, 'passed': sum(r['ok'] for r in results), 'total': len(results)}
    finally:
        shutil.rmtree(work, ignore_errors=True)


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **kw):
        super().__init__(*a, directory=GAME, **kw)

    def log_message(self, fmt, *args):
        if '/api/' in (args[0] if args else ''):
            sys.stderr.write('judge: ' + (fmt % args) + '\n')

    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()

    def same_origin(self):
        # This endpoint runs code, so only this page may call it: block other websites
        # (Origin check) and DNS-rebinding tricks (Host check).
        port = self.server.server_address[1]
        hosts = {f'localhost:{port}', f'127.0.0.1:{port}'}
        origin = self.headers.get('Origin')
        return self.headers.get('Host') in hosts and (origin is None or origin.split('://', 1)[-1] in hosts)

    def reply(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == '/api/ping':
            if not self.same_origin():
                return self.reply(403, {'error': 'forbidden'})
            ver = run([CC, '--version'], GAME)['out'].split('\n')[0]
            return self.reply(200, {'ok': True, 'cc': f'{CC} ({ver})', 'flags': ' '.join(CFLAGS),
                                    'tests': {k: len(v['tests']) for k, v in load_tests().items()}})
        return super().do_GET()

    def do_POST(self):
        if self.path != '/api/judge':
            return self.reply(404, {'error': 'not found'})
        if not self.same_origin() or 'application/json' not in self.headers.get('Content-Type', ''):
            return self.reply(403, {'error': 'forbidden'})
        try:
            req = json.loads(self.rfile.read(min(int(self.headers.get('Content-Length', 0)), 2_000_000)))
            self.reply(200, judge(req['ex'], req.get('files', {}), bool(req.get('compile_only'))))
        except Exception as e:  # report, never crash the server
            self.reply(500, {'error': str(e)})


def main():
    port = next((int(a) for a in sys.argv[1:] if a.isdigit()), 4242)
    if not shutil.which(CC):
        print(f'warning: {CC} not found: the super boss will fall back to diff judging')
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', port), Handler)
    url = f'http://localhost:{port}/'
    print(f'Exam Quest running at {url}  (real compiler: {CC} {" ".join(CFLAGS)})  Ctrl+C to stop')
    if '--no-open' not in sys.argv:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print('\nbye')


if __name__ == '__main__':
    main()
