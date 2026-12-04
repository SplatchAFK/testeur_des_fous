#include <stdio.h>
#include <string.h>

char	*ft_lutin(char *s);

int	main(void)
{
	char	*t[] = {"joyeux noel", "AEIOUY aeiouy", "", "bcdfg", "Yule", "42 !", 0};
	char	b[64];
	char	*r;
	int		i;

	for (i = 0; t[i]; i++)
	{
		strcpy(b, t[i]);
		r = ft_lutin(b);
		printf("[%s] %s\n", b, r == b ? "meme zone" : "AUTRE ZONE");
	}
	printf("%s\n", ft_lutin(NULL) == NULL ? "NULL ok" : "NULL ATTENDU");
	return (0);
}
