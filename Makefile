all:
	@bash exam.sh

# Exam Quest: gamified memory trainer (see game/)
# Runs the local judge so the super boss compiles with the real cc. Ctrl+C stops it.
game:
	@if command -v node >/dev/null 2>&1; then node game/build.js; else echo "node not found: using the prebuilt game/data.js"; fi
	@if command -v python3 >/dev/null 2>&1; then exec python3 game/judge/server.py; fi; \
	echo "python3 not found: opening the game without the judge (super boss uses diff mode)"; \
	f="$$(pwd)/game/index.html"; \
	for o in open xdg-open wslview sensible-browser firefox google-chrome chromium; do \
		if command -v $$o >/dev/null 2>&1; then $$o "$$f" >/dev/null 2>&1 & exit 0; fi; \
	done; echo "Open this file in your browser: $$f"

.PHONY: all game
