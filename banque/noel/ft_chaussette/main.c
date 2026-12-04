#include <stdio.h>
#include <stdlib.h>

char	**ft_chaussette(char *s);

int	main(void)
{
	char	*t[] = {"velo,train,ballon", " velo , petit train ,ballon ", "a,,b", ",,,", "", "seul", "\tun\t,\tdeux\t", "a b,c d", 0};
	char	**r;
	int		i;
	int		j;

	for (i = 0; t[i]; i++)
	{
		r = ft_chaussette(t[i]);
		if (!r)
		{
			printf("(null)\n");
			continue ;
		}
		for (j = 0; r[j]; j++)
		{
			printf("[%s]", r[j]);
			free(r[j]);
		}
		printf(" %d\n", j);
		free(r);
	}
	printf("%s\n", ft_chaussette(NULL) == NULL ? "NULL ok" : "NULL ATTENDU");
	return (0);
}
