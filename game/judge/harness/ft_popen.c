/* Judge harness for ft_popen: argv[1] picks the scenario. */
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "fds.h"

int	ft_popen(const char *file, char *const argv[], char type);

static void	dump(int fd)
{
	char	buf[256];
	ssize_t	n;

	while ((n = read(fd, buf, sizeof(buf))) > 0)
		write(1, buf, n);
}

int	main(int argc, char **argv)
{
	int	before = open_fds();
	int	fd;

	setvbuf(stdout, NULL, _IONBF, 0);
	if (argc < 2)
		return (2);
	if (!strcmp(argv[1], "read"))
	{
		fd = ft_popen("echo", (char *const []){"echo", "hello from echo", NULL}, 'r');
		dump(fd);
		close(fd);
	}
	else if (!strcmp(argv[1], "write"))
	{
		fd = ft_popen("cat", (char *const []){"cat", NULL}, 'w');
		write(fd, "written into cat\n", 17);
		close(fd);
	}
	else if (!strcmp(argv[1], "chain"))
	{
		fd = ft_popen("printf", (char *const []){"printf", "abc\nxyz\ncat\n", NULL}, 'r');
		dup2(fd, 0);
		close(fd);
		fd = ft_popen("grep", (char *const []){"grep", "c", NULL}, 'r');
		dump(fd);
		close(fd);
		close(0);
		before--;
	}
	else if (!strcmp(argv[1], "invalid"))
	{
		printf("NULL file: %d\n", ft_popen(NULL, (char *const []){"ls", NULL}, 'r'));
		printf("NULL argv: %d\n", ft_popen("ls", NULL, 'r'));
		printf("type 'x': %d\n", ft_popen("ls", (char *const []){"ls", NULL}, 'x'));
	}
	else if (!strcmp(argv[1], "badcmd"))
	{
		fd = ft_popen("no_such_cmd_42", (char *const []){"no_such_cmd_42", NULL}, 'r');
		printf("fd valid: %s\n", fd >= 0 ? "yes" : "no");
		dump(fd);
		close(fd);
	}
	else if (!strcmp(argv[1], "loop"))
	{
		for (int i = 0; i < 50; i++)
		{
			fd = ft_popen("true", (char *const []){"true", NULL}, i % 2 ? 'r' : 'w');
			close(fd);
		}
		printf("50 calls done\n");
	}
	while (wait(NULL) > 0)
		;
	printf("leaked fds: %d\n", open_fds() - before);
	return (0);
}
