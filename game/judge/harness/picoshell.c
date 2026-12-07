/* Judge harness for picoshell: the arguments are commands split by "|", like the exam's main. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "fds.h"

int	picoshell(char **cmds[]);

int	main(int argc, char **argv)
{
	char	**cmds[32] = {0};
	int		n = 0;
	int		before = open_fds();
	int		ret;

	setvbuf(stdout, NULL, _IONBF, 0);
	cmds[n++] = &argv[1];
	for (int i = 1; i < argc; i++)
		if (!strcmp(argv[i], "|"))
		{
			argv[i] = NULL;
			cmds[n++] = &argv[i + 1];
		}
	ret = picoshell(cmds);
	printf("return: %d\n", ret);
	printf("leaked fds: %d\n", open_fds() - before);
	printf("children left: %s\n", wait(NULL) == -1 ? "none" : "some");
	return (0);
}
