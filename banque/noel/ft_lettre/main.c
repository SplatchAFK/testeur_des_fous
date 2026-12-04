#include <stdio.h>
#include <stdlib.h>

char	**ft_lettre(char *lettre);

int	main(void)
{
	char	*t[] = {"velo, train\nballon", "velo,velo, velo ,Velo", "\n\n,,\n", "", "  un grand sapin  \n un grand sapin",
		"livre\n\tlivre\t,jeu de cartes,livre ", "a,b\nc,a\nb,d", "seul", 0};
	char	**r;
	int		i;
	int		j;

	for (i = 0; t[i]; i++)
	{
		r = ft_lettre(t[i]);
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
	printf("%s\n", ft_lettre(NULL) == NULL ? "NULL ok" : "NULL ATTENDU");
	return (0);
}
