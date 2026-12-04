#include <stdio.h>

int	ft_traineau(int *poids, int n, int max);

int	main(void)
{
	int	a[] = {3, 4, 2, 8, 1};
	int	b[] = {10, 1, 1, 1};
	int	c[] = {5, 5, 5};
	int	d[] = {0, -2, 3, 7};
	int	e[] = {2147483647, 1};

	printf("%d\n", ft_traineau(a, 5, 10));
	printf("%d\n", ft_traineau(a, 5, 9));
	printf("%d\n", ft_traineau(b, 4, 3));
	printf("%d\n", ft_traineau(b, 4, 10));
	printf("%d\n", ft_traineau(c, 3, 15));
	printf("%d\n", ft_traineau(c, 3, 4));
	printf("%d\n", ft_traineau(d, 4, 10));
	printf("%d\n", ft_traineau(e, 2, 2147483647));
	printf("%d\n", ft_traineau(a, 0, 10));
	printf("%d\n", ft_traineau(a, 5, 0));
	printf("%d\n", ft_traineau(NULL, 5, 10));
	return (0);
}
