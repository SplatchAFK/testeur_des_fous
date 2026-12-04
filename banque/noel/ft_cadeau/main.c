#include <stdio.h>
#include <stdlib.h>

char	*ft_cadeau(char *s);

int	main(void)
{
	char	*t[] = {"abc", "", "velo", "un train electrique", "a b", 0};
	char	*r;
	int		i;

	for (i = 0; t[i]; i++)
	{
		r = ft_cadeau(t[i]);
		printf("%s\n.\n", r ? r : "(null)");
		free(r);
	}
	printf("%s\n", ft_cadeau(NULL) == NULL ? "NULL ok" : "NULL ATTENDU");
	return (0);
}
