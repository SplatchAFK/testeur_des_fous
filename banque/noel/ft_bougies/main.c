#include <stdio.h>

int	ft_bougies(unsigned int n);

int	main(void)
{
	unsigned int	t[] = {0, 1, 2, 3, 5, 7, 14, 0x2E, 0xF0F, 0xFF00FF0, 0x80000000u, 0xFFFFFFFFu, 0xFFFF7FFFu, 0xAAAAAAAAu};
	int				i;

	for (i = 0; i < 14; i++)
		printf("%x %d\n", t[i], ft_bougies(t[i]));
	return (0);
}
