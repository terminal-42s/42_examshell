/* Judge harness for get_next_line: prints every line read from stdin, then checks the end. */
#include <stdio.h>
#include <stdlib.h>
#include "get_next_line.h"

int	main(void)
{
	char	*line;
	int		n = 0;

	while ((line = get_next_line(0)))
	{
		printf("%d: [%s]\n", ++n, line);
		free(line);
	}
	printf("NULL after %d lines\n", n);
	printf("again: %s\n", get_next_line(0) ? "line" : "NULL");
	return (0);
}
