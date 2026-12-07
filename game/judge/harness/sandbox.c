/* Judge harness for sandbox: argv[1] picks the function under test. */
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int	sandbox(void (*f)(void), unsigned int timeout, bool verbose);

static void	nice_fn(void) {}
static void	exits(void) { exit(42); }
static void	segv(void) { *(volatile int *)0 = 1; }
static void	aborts(void) { abort(); }
static void	loops(void) { for (;;) ; }
static void	sleeps(void) { sleep(10); }
static void	ign_alarm(void) { signal(SIGALRM, SIG_IGN); for (;;) ; }
static void	slow_ok(void) { usleep(300000); }

int	main(int argc, char **argv)
{
	const char	*names[] = {"nice", "exit", "segv", "abort", "loop", "sleep", "ign_alarm", "slow_ok", NULL};
	void		(*fns[])(void) = {nice_fn, exits, segv, aborts, loops, sleeps, ign_alarm, slow_ok};
	bool		verbose = argc < 3 || strcmp(argv[2], "quiet");

	setvbuf(stdout, NULL, _IONBF, 0);
	for (int i = 0; argc > 1 && names[i]; i++)
		if (!strcmp(argv[1], names[i]))
		{
			printf("return: %d\n", sandbox(fns[i], 1, verbose));
			printf("children left: %s\n", wait(NULL) == -1 ? "none" : "some");
			return (0);
		}
	return (2);
}
