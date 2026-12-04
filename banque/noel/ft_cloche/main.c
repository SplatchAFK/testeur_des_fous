#include <stdio.h>
#include <stdlib.h>

char	*ft_cloche(unsigned int n);

int	main(void)
{
	unsigned int	t[] = {0, 1, 2, 5, 25, 255, 256, 1024, 2147483648u, 4294967295u};
	char			*r;
	int				i;

	for (i = 0; i < 10; i++)
	{
		r = ft_cloche(t[i]);
		printf("%u [%s]\n", t[i], r ? r : "(null)");
		free(r);
	}
	return (0);
}
