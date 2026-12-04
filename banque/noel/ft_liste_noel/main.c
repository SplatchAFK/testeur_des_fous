#include <stdio.h>
#include <stdlib.h>
#include "ft_voeu.h"

static void	voir(t_voeu *l)
{
	printf("[");
	while (l)
	{
		printf("%s%s", l->nom, l->suivant ? " " : "");
		l = l->suivant;
	}
	printf("]\n");
}

static void	vider(t_voeu *l)
{
	t_voeu	*s;

	while (l)
	{
		s = l->suivant;
		free(l);
		l = s;
	}
}

int	main(void)
{
	t_voeu	*l;
	char	velo[] = "velo";
	char	velo2[] = "velo";
	char	*t[] = {"train", velo, "ballon", velo2, "train", "Train", "", "", "velos", 0};
	int		i;

	l = NULL;
	for (i = 0; t[i]; i++)
		printf("%d ", ft_liste_noel(&l, t[i]));
	printf("\n");
	voir(l);
	printf("%s\n", l && l->suivant && l->suivant->nom == velo ? "meme pointeur" : "POINTEUR COPIE");
	printf("%d %d\n", ft_liste_noel(NULL, "a"), ft_liste_noel(&l, NULL));
	vider(l);
	l = NULL;
	printf("%d\n", ft_liste_noel(&l, "seul"));
	voir(l);
	vider(l);
	return (0);
}
