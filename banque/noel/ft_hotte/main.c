#include <stdio.h>
#include <stdlib.h>
#include "ft_hotte.h"

static t_cadeau	g_pool[64];
static int		g_n;

static t_cadeau	*faire(int *p, int n)
{
	t_cadeau	*t;
	int			i;

	t = NULL;
	for (i = n - 1; i >= 0; i--)
	{
		g_pool[g_n].poids = p[i];
		g_pool[g_n].suivant = t;
		t = &g_pool[g_n++];
	}
	return (t);
}

static void	essai(int *a, int na, int *b, int nb)
{
	t_cadeau	*x;
	t_cadeau	*ya;
	t_cadeau	*yb;
	int			n;

	g_n = 0;
	ya = faire(a, na);
	yb = faire(b, nb);
	x = ft_hotte(ya, yb);
	n = 0;
	printf("[");
	while (x && n < 64)
	{
		printf("%d%s%s", x->poids, x >= g_pool && x < g_pool + na ? "a" : "b", x->suivant ? " " : "");
		x = x->suivant;
		n++;
	}
	printf("] %d/%d\n", n, na + nb);
}

int	main(void)
{
	int	a[] = {1, 3, 5, 7};
	int	b[] = {2, 4, 6};
	int	c[] = {1, 1, 2};
	int	d[] = {1, 2, 2};
	int	e[] = {10, 20};
	int	f[] = {-5, 0, 30};

	essai(a, 4, b, 3);
	essai(b, 3, a, 4);
	essai(c, 3, d, 3);
	essai(e, 2, f, 3);
	essai(a, 4, NULL, 0);
	essai(NULL, 0, b, 3);
	essai(NULL, 0, NULL, 0);
	essai(e, 2, e, 2);
	return (0);
}
