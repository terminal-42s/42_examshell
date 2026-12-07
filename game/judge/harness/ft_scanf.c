/* Judge harness for ft_scanf: argv[1] picks the format, input comes from stdin. */
#include <stdio.h>
#include <string.h>

int	ft_scanf(const char *, ...);

int	main(int argc, char **argv)
{
	int		a = -1, b = -1, r;
	char	s[256] = "-", t[256] = "-";
	char	c = '?', d = '?';

	if (argc < 2)
		return (2);
	if (!strcmp(argv[1], "dsc"))
	{
		r = ft_scanf("%d %s %c", &a, s, &c);
		printf("ret %d | %d | %s | %c\n", r, a, s, c);
	}
	else if (!strcmp(argv[1], "dd"))
	{
		r = ft_scanf("%d%d", &a, &b);
		printf("ret %d | %d | %d\n", r, a, b);
	}
	else if (!strcmp(argv[1], "ss"))
	{
		r = ft_scanf("%s %s", s, t);
		printf("ret %d | %s | %s\n", r, s, t);
	}
	else if (!strcmp(argv[1], "cc"))
	{
		r = ft_scanf("%c%c", &c, &d);
		printf("ret %d | [%c] | [%c]\n", r, c, d);
	}
	else if (!strcmp(argv[1], "lit"))
	{
		r = ft_scanf("x=%d, y=%d", &a, &b);
		printf("ret %d | %d | %d\n", r, a, b);
	}
	return (0);
}
