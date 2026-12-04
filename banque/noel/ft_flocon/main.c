#include <stdio.h>

int	ft_flocon(char *s);

int	main(void)
{
	char	*t[] = {"*", "", "***", "a*b*c", "* * *", "sans flocon", "**\t**", "*\n*", "+-*/", 0};
	int		i;

	for (i = 0; t[i]; i++)
		printf("%d\n", ft_flocon(t[i]));
	printf("NULL %d\n", ft_flocon(NULL));
	return (0);
}
