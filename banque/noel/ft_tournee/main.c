#include <stdio.h>
#include "ft_tournee.h"

static t_maison	g_m[32];

static t_maison	*faire(char **r, int *n, int k)
{
	int	i;

	for (i = 0; i < k; i++)
	{
		g_m[i].rue = r[i];
		g_m[i].numero = n[i];
		g_m[i].suivante = i + 1 < k ? &g_m[i + 1] : NULL;
	}
	return (k ? &g_m[0] : NULL);
}

static void	essai(char **r, int *n, int k)
{
	t_maison	*l;
	int			c;

	l = faire(r, n, k);
	ft_tournee(&l);
	c = 0;
	while (l && c < 32)
	{
		printf("%s %d #%d%s", l->rue, l->numero, (int)(l - g_m), l->suivante ? " | " : "");
		l = l->suivante;
		c++;
	}
	printf(" (%d/%d)\n", c, k);
}

int	main(void)
{
	char	*r1[] = {"Sapins", "Houx", "Sapins", "Gui", "Houx"};
	int		n1[] = {3, 1, 1, 8, 12};
	char	*r2[] = {"b", "a", "b", "a", "a"};
	int		n2[] = {1, 2, 1, 2, 1};
	char	*r3[] = {"Rue", "rue", "Rue ", "Ru"};
	int		n3[] = {1, 1, 1, 1};
	char	*r4[] = {"Etoile"};
	int		n4[] = {-4};
	char	*r5[] = {"a", "a", "a", "a"};
	int		n5[] = {4, 3, 2, 1};

	essai(r1, n1, 5);
	essai(r2, n2, 5);
	essai(r3, n3, 4);
	essai(r4, n4, 1);
	essai(r5, n5, 4);
	essai(NULL, NULL, 0);
	ft_tournee(NULL);
	printf("NULL ok\n");
	return (0);
}
