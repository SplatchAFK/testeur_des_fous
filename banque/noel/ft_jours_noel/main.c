#include <stdio.h>

int	ft_jours_noel(int jour, int mois);

int	main(void)
{
	int	t[][2] = {{25, 12}, {24, 12}, {1, 12}, {26, 12}, {31, 12}, {1, 1}, {28, 2}, {29, 2}, {1, 3}, {30, 4},
		{31, 4}, {0, 5}, {15, 0}, {15, 13}, {14, 7}, {30, 11}, {-1, 6}, {31, 10}, {32, 1}, {0, 0}};
	int	i;

	for (i = 0; i < 20; i++)
		printf("%d/%d %d\n", t[i][0], t[i][1], ft_jours_noel(t[i][0], t[i][1]));
	return (0);
}
