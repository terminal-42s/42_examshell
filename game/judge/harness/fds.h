/* Judge helper: count open file descriptors without /proc (works on macOS and Linux). */
#include <fcntl.h>
static int	open_fds(void)
{
	int	n = 0;
	for (int fd = 0; fd < 256; fd++)
		if (fcntl(fd, F_GETFD) != -1)
			n++;
	return (n);
}
