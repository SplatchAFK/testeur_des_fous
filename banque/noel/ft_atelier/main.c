#include <stdio.h>
#include "ft_atelier.h"

static void	etat(t_atelier *a)
{
	printf("n=%d tete=%s queue=%s\n", a->n, a->tete ? a->tete->jouet : "NULL", a->queue ? a->queue->jouet : "NULL");
}

int	main(void)
{
	t_atelier	a;
	char		*s;

	a.tete = NULL;
	a.queue = NULL;
	a.n = 0;
	s = ft_atelier_sert(&a);
	printf("%s\n", s ? s : "NULL");
	printf("%d %d %d\n", ft_atelier_ajoute(&a, "velo"), ft_atelier_ajoute(&a, "train"), ft_atelier_ajoute(&a, "poupee"));
	etat(&a);
	s = ft_atelier_sert(&a);
	printf("%s\n", s ? s : "NULL");
	etat(&a);
	printf("%d\n", ft_atelier_ajoute(&a, "toupie"));
	etat(&a);
	while ((s = ft_atelier_sert(&a)))
		printf("%s ", s);
	printf("\n");
	etat(&a);
	printf("%d\n", ft_atelier_ajoute(&a, "luge"));
	etat(&a);
	ft_atelier_ajoute(&a, "ski");
	ft_atelier_ajoute(&a, "puzzle");
	ft_atelier_vide(&a);
	etat(&a);
	ft_atelier_vide(&a);
	etat(&a);
	printf("%d\n", ft_atelier_ajoute(NULL, "x"));
	s = ft_atelier_sert(NULL);
	printf("%s\n", s ? s : "NULL");
	ft_atelier_vide(NULL);
	return (0);
}
