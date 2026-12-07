//# headers | Headers
//! Headers for the allowed functions, listed alphabetically.
//? Header for errno and EINTR
#include <errno.h>
//? Header for sigaction, sigemptyset and kill
#include <signal.h>
//? Header for bool
#include <stdbool.h>
//? Header for printf
#include <stdio.h>
//? Header for exit
#include <stdlib.h>
//? Header for strsignal
#include <string.h>
//? Header for waitpid and the W... macros
#include <sys/wait.h>
//? Header for fork and alarm
#include <unistd.h>

//# on_alarm | on_alarm()
//! A handler that does nothing. Having one at all is the point: SIGALRM no longer kills us, it just interrupts waitpid.
//? Declare the handler: it gets the signal number
static void	on_alarm(int sig)
{
//? Unused: say so to keep the compiler quiet
	(void)sig;
}

//# setup | sandbox() · handler & fork
//! Install the alarm handler, then run f in a child that exits 0 if f returns.
//? Declare: the function to test, the time limit, and whether to print
int	sandbox(void (*f)(void), unsigned int timeout, bool verbose)
{
//? Describes how to handle a signal
	struct sigaction	sa;
//? The child's id
	pid_t				pid;
//? How the child ended
	int					status;

//? Call on_alarm when the alarm rings
	sa.sa_handler = on_alarm;
//? No flags: in particular no SA_RESTART || Without SA_RESTART, waitpid stops with EINTR when the alarm rings.
	sa.sa_flags = 0;
//? Block no extra signals while the handler runs
	sigemptyset(&sa.sa_mask);
//? Install it for SIGALRM; did that fail?
	if (sigaction(SIGALRM, &sa, NULL) == -1)
//? Error in our function
		return (-1);
//? Split into parent and child
	pid = fork();
//? Did fork fail?
	if (pid == -1)
//? Error in our function
		return (-1);
//? Are we the child?
	if (pid == 0)
	{
//? Run the function under test || If it crashes, only the child dies.
		f();
//? f returned normally: exit with 0
		exit(0);
	}

//# timeout | sandbox() · wait or time out
//! Start the clock and wait. If waitpid was cut short by the alarm, the child ran too long: kill it and reap it.
//? Ring SIGALRM after timeout seconds
	alarm(timeout);
//? Wait for the child; did waitpid fail?
	if (waitpid(pid, &status, 0) == -1)
	{
//? Was it something other than the alarm interrupting?
		if (errno != EINTR)
//? A real error
			return (-1);
//? The alarm rang: kill the child for good || SIGKILL cannot be caught or ignored.
		kill(pid, SIGKILL);
//? Reap it so no zombie is left
		waitpid(pid, NULL, 0);
//? Print if asked
		if (verbose)
//? The timeout message
			printf("Bad function: timed out after %u seconds\n", timeout);
//? Bad function
		return (0);
	}
//? The child finished in time: cancel the alarm
	alarm(0);

//# verdict | sandbox() · verdict
//! Read how the child ended: exit 0 is nice, any other exit code or a signal is bad.
//? Did the child exit normally?
	if (WIFEXITED(status))
	{
//? With code 0?
		if (WEXITSTATUS(status) == 0)
		{
//? Print if asked
			if (verbose)
//? The nice message
				printf("Nice function!\n");
//? Nice function
			return (1);
		}
//? Print if asked
		if (verbose)
//? The exit-code message
			printf("Bad function: exited with code %d\n", WEXITSTATUS(status));
//? Bad function
		return (0);
	}
//? Was it killed by a signal?
	if (WIFSIGNALED(status))
	{
//? Print if asked
		if (verbose)
//? strsignal turns the signal number into text, e.g. "Segmentation fault"
			printf("Bad function: %s\n", strsignal(WTERMSIG(status)));
//? Bad function
		return (0);
	}
//? Anything else is unexpected
	return (-1);
}
