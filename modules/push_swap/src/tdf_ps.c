#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/wait.h>

#define NOPS 11
#define SORTIE_MAX (64L * 1024 * 1024)

static const char	*g_ops[NOPS] = {"sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr"};

typedef struct s_buf
{
	char	*d;
	long	n;
	long	cap;
}	t_buf;

typedef struct s_res
{
	char	etat[12];
	int		signal;
	int		code;
	long	ms;
	long	lignes;
	char	tri[8];
	char	raison[200];
	long	ops[NOPS];
	int		bench;
	char	b_desordre[40];
	char	b_strategie[120];
	long	b_total;
	long	b_ops[NOPS];
	char	desordre[24];
	int		sans_fin;
}	t_res;

static unsigned long long	g_x = 88172645463325252ULL;

static unsigned long long	alea(void)
{
	g_x ^= g_x << 13;
	g_x ^= g_x >> 7;
	g_x ^= g_x << 17;
	return (g_x);
}

static void	graine(unsigned long long s)
{
	g_x = s * 2654435761ULL + 88172645463325252ULL;
	if (!g_x)
		g_x = 1;
	alea();
	alea();
}

static long	ms_now(void)
{
	struct timeval	t;

	gettimeofday(&t, NULL);
	return (t.tv_sec * 1000L + t.tv_usec / 1000);
}

static int	cmp_int(const void *a, const void *b)
{
	int	x;
	int	y;

	x = *(const int *)a;
	y = *(const int *)b;
	return ((x > y) - (x < y));
}

static void	generer(int n, unsigned long long s, int d100, int *out)
{
	int		*val;
	int		*c;
	int		*libre;
	long	total;
	long	reste;
	int		i;
	int		j;
	int		k;
	int		ok;

	val = malloc(sizeof(int) * n);
	c = calloc(n, sizeof(int));
	libre = malloc(sizeof(int) * n);
	graine(s);
	for (i = 0; i < n; i++)
	{
		do
		{
			val[i] = (int)((long)(alea() % 4000000001ULL) - 2000000000L);
			ok = 1;
			for (j = 0; j < i && ok; j++)
				ok = val[j] != val[i];
		} while (!ok);
	}
	qsort(val, n, sizeof(int), cmp_int);
	if (d100 < 0)
	{
		for (i = n - 1; i > 0; i--)
		{
			j = (int)(alea() % (unsigned long long)(i + 1));
			k = val[i];
			val[i] = val[j];
			val[j] = k;
		}
		memcpy(out, val, sizeof(int) * n);
	}
	else
	{
		total = (long)n * (n - 1) / 2;
		reste = (total * d100 + 50) / 100;
		while (reste > 0)
		{
			i = (int)(alea() % (unsigned long long)n);
			if (c[i] < n - 1 - i)
			{
				c[i]++;
				reste--;
			}
		}
		for (i = 0; i < n; i++)
			libre[i] = 1;
		for (i = 0; i < n; i++)
		{
			k = c[i];
			for (j = 0; j < n; j++)
				if (libre[j] && k-- == 0)
					break ;
			libre[j] = 0;
			out[i] = val[j];
		}
	}
	free(val);
	free(c);
	free(libre);
}

static void	desordre(int *a, int n, char *dst, size_t m)
{
	long	err;
	long	tot;
	int		i;
	int		j;

	err = 0;
	tot = 0;
	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
		{
			tot++;
			err += a[i] > a[j];
		}
	if (!tot)
		snprintf(dst, m, "0.00");
	else
		snprintf(dst, m, "%.2f", (double)err * 100.0 / (double)tot);
}

static void	buf_ajout(t_buf *b, const char *s, long n)
{
	char	*p;

	if (b->n + n + 1 > b->cap)
	{
		b->cap = (b->n + n + 1) * 2;
		p = realloc(b->d, b->cap);
		if (!p)
			exit(3);
		b->d = p;
	}
	memcpy(b->d + b->n, s, n);
	b->n += n;
	b->d[b->n] = '\0';
}

static void	executer(char **av, long delai, t_buf *out, t_buf *err, t_res *r)
{
	int				po[2];
	int				pe[2];
	pid_t			pid;
	struct pollfd	f[2];
	char			tmp[65536];
	long			t0;
	long			reste;
	int				ouverts;
	int				st;
	int				i;
	ssize_t			k;

	if (pipe(po) || pipe(pe))
		exit(3);
	t0 = ms_now();
	pid = fork();
	if (pid < 0)
		exit(3);
	if (pid == 0)
	{
		setpgid(0, 0);
		dup2(po[1], 1);
		dup2(pe[1], 2);
		close(po[0]);
		close(pe[0]);
		close(po[1]);
		close(pe[1]);
		execvp(av[0], av);
		_exit(127);
	}
	close(po[1]);
	close(pe[1]);
	f[0].fd = po[0];
	f[1].fd = pe[0];
	f[0].events = POLLIN;
	f[1].events = POLLIN;
	ouverts = 2;
	snprintf(r->etat, sizeof(r->etat), "OK");
	while (ouverts > 0)
	{
		reste = delai - (ms_now() - t0);
		if (reste <= 0)
		{
			snprintf(r->etat, sizeof(r->etat), "BOUCLE");
			break ;
		}
		if (poll(f, 2, (int)(reste > 1000 ? 1000 : reste)) < 0)
		{
			if (errno == EINTR)
				continue ;
			break ;
		}
		for (i = 0; i < 2; i++)
		{
			if (f[i].fd < 0 || !(f[i].revents & (POLLIN | POLLHUP | POLLERR)))
				continue ;
			k = read(f[i].fd, tmp, sizeof(tmp));
			if (k <= 0)
			{
				close(f[i].fd);
				f[i].fd = -1;
				ouverts--;
				continue ;
			}
			buf_ajout(i ? err : out, tmp, k);
		}
		if (out->n > SORTIE_MAX || err->n > SORTIE_MAX)
		{
			snprintf(r->etat, sizeof(r->etat), "TROP");
			break ;
		}
	}
	if (strcmp(r->etat, "OK"))
	{
		kill(-pid, SIGKILL);
		kill(pid, SIGKILL);
	}
	for (i = 0; i < 2; i++)
		if (f[i].fd >= 0)
			close(f[i].fd);
	while (waitpid(pid, &st, 0) < 0 && errno == EINTR)
		;
	r->ms = ms_now() - t0;
	r->code = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
	if (!strcmp(r->etat, "OK") && WIFSIGNALED(st))
	{
		snprintf(r->etat, sizeof(r->etat), "CRASH");
		r->signal = WTERMSIG(st);
	}
	if (!strcmp(r->etat, "OK") && r->code == 127 && !out->n)
		snprintf(r->etat, sizeof(r->etat), "EXEC");
}

static int	op_num(const char *s, long n)
{
	int	i;

	for (i = 0; i < NOPS; i++)
		if ((long)strlen(g_ops[i]) == n && !strncmp(s, g_ops[i], n))
			return (i);
	return (-1);
}

static void	rot(int *p, int n, int sens)
{
	int	t;

	if (n < 2)
		return ;
	if (sens > 0)
	{
		t = p[0];
		memmove(p, p + 1, sizeof(int) * (n - 1));
		p[n - 1] = t;
	}
	else
	{
		t = p[n - 1];
		memmove(p + 1, p, sizeof(int) * (n - 1));
		p[0] = t;
	}
}

static void	echange(int *p, int n)
{
	int	t;

	if (n < 2)
		return ;
	t = p[0];
	p[0] = p[1];
	p[1] = t;
}

static void	pousser(int *src, int *ns, int *dst, int *nd)
{
	if (*ns == 0)
		return ;
	memmove(dst + 1, dst, sizeof(int) * *nd);
	dst[0] = src[0];
	(*nd)++;
	memmove(src, src + 1, sizeof(int) * (*ns - 1));
	(*ns)--;
}

static void	appliquer(int o, int *a, int *na, int *b, int *nb)
{
	if (o == 0 || o == 2)
		echange(a, *na);
	if (o == 1 || o == 2)
		echange(b, *nb);
	if (o == 3)
		pousser(b, nb, a, na);
	if (o == 4)
		pousser(a, na, b, nb);
	if (o == 5 || o == 7)
		rot(a, *na, 1);
	if (o == 6 || o == 7)
		rot(b, *nb, 1);
	if (o == 8 || o == 10)
		rot(a, *na, -1);
	if (o == 9 || o == 10)
		rot(b, *nb, -1);
}

static void	montrer(const char *s, long n, char *dst, size_t m)
{
	size_t	j;
	long	i;

	j = 0;
	for (i = 0; i < n && j + 5 < m; i++)
	{
		if (s[i] == '\n')
		{
			memcpy(dst + j, "\\n", 2);
			j += 2;
		}
		else if ((unsigned char)s[i] < 32 || s[i] == 127)
		{
			dst[j++] = '?';
		}
		else
			dst[j++] = s[i];
	}
	dst[j] = '\0';
}

static void	verifier(t_buf *out, int *init, int n, t_res *r)
{
	int		*a;
	int		*b;
	int		na;
	int		nb;
	long	i;
	long	deb;
	long	ligne;
	int		o;
	char	v[80];

	a = malloc(sizeof(int) * (n + 1));
	b = malloc(sizeof(int) * (n + 1));
	memcpy(a, init, sizeof(int) * n);
	na = n;
	nb = 0;
	deb = 0;
	ligne = 0;
	snprintf(r->tri, sizeof(r->tri), "OK");
	for (i = 0; i <= out->n; i++)
	{
		if (i < out->n && out->d[i] != '\n')
			continue ;
		if (i == out->n && deb == i)
			break ;
		ligne++;
		if (i == out->n)
			r->sans_fin = 1;
		o = op_num(out->d + deb, i - deb);
		if (o < 0)
		{
			montrer(out->d + deb, i - deb > 30 ? 30 : i - deb, v, sizeof(v));
			snprintf(r->tri, sizeof(r->tri), "KO");
			snprintf(r->raison, sizeof(r->raison), "op\t%ld\t%s", ligne, v);
			free(a);
			free(b);
			r->lignes = ligne;
			return ;
		}
		r->ops[o]++;
		appliquer(o, a, &na, b, &nb);
		deb = i + 1;
	}
	r->lignes = ligne;
	if (nb)
	{
		snprintf(r->tri, sizeof(r->tri), "KO");
		snprintf(r->raison, sizeof(r->raison), "b\t%d", nb);
	}
	else
		for (i = 0; i + 1 < na; i++)
			if (a[i] > a[i + 1])
			{
				snprintf(r->tri, sizeof(r->tri), "KO");
				snprintf(r->raison, sizeof(r->raison), "ordre\t%ld\t%d\t%d", i + 1, a[i], a[i + 1]);
				break ;
			}
	free(a);
	free(b);
}

static int	lettre(char c)
{
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_');
}

static int	pareil(const char *p, const char *m, size_t n)
{
	size_t	i;

	for (i = 0; i < n; i++)
		if (!p[i] || (p[i] | 32) != (m[i] | 32))
			return (0);
	return (1);
}

static const char	*mot(const char *l, const char *m)
{
	const char	*p;
	size_t		n;

	n = strlen(m);
	for (p = l; *p; p++)
		if (pareil(p, m, n) && (p == l || !lettre(p[-1])) && !lettre(p[n]))
			return (p + n);
	return (NULL);
}

static const char	*deux_points(const char *p)
{
	while (*p == ' ' || *p == '\t')
		p++;
	return (*p == ':' || *p == '=' ? p : NULL);
}

static long	nombre_apres(const char *p)
{
	while (*p && (*p == ':' || *p == ' ' || *p == '\t' || *p == '='))
		p++;
	if (*p < '0' || *p > '9')
		return (-1);
	return (strtol(p, NULL, 10));
}

static const char	*apres_total(const char *l)
{
	const char	*p;

	if (!(p = mot(l, "total_ops")) && !(p = mot(l, "total")))
		return (NULL);
	while (*p == ' ' || *p == '_' || lettre(*p))
		p++;
	return (deux_points(p));
}

static void	lire_bench(t_buf *err, t_res *r)
{
	char		*l;
	char		*fin;
	const char	*p;
	char		*q;
	int			i;
	int			est;
	size_t		k;

	for (i = 0; i < NOPS; i++)
		r->b_ops[i] = -1;
	r->b_total = -1;
	snprintf(r->b_desordre, sizeof(r->b_desordre), "-");
	snprintf(r->b_strategie, sizeof(r->b_strategie), "-");
	if (!err->n)
		return ;
	for (l = err->d; l && *l; l = fin ? fin + 1 : NULL)
	{
		fin = strchr(l, '\n');
		if (fin)
			*fin = '\0';
		est = mot(l, "bench") || apres_total(l) || ((p = mot(l, "disorder")) && deux_points(p))
			|| ((p = mot(l, "strategy")) && deux_points(p));
		for (i = 0; i < NOPS && !est; i++)
			est = (p = mot(l, g_ops[i])) && deux_points(p);
		if (est)
		{
			r->bench = 1;
			if ((p = mot(l, "disorder")) && deux_points(p))
			{
				p = deux_points(p) + 1;
				while (*p == ' ' || *p == '\t')
					p++;
				for (k = 0; k + 1 < sizeof(r->b_desordre) && p[k] && p[k] != ' ' && p[k] != '\t' && p[k] != '\r'; k++)
					r->b_desordre[k] = p[k];
				r->b_desordre[k] = '\0';
			}
			if ((p = mot(l, "strategy")) && deux_points(p))
			{
				p = deux_points(p) + 1;
				while (*p == ' ' || *p == '\t')
					p++;
				snprintf(r->b_strategie, sizeof(r->b_strategie), "%s", p);
				for (q = r->b_strategie; *q; q++)
					if (*q == '\t' || *q == '\r')
						*q = ' ';
			}
			if ((p = apres_total(l)))
				r->b_total = nombre_apres(p);
			for (i = 0; i < NOPS; i++)
				if ((p = mot(l, g_ops[i])) && deux_points(p))
					r->b_ops[i] = nombre_apres(deux_points(p));
		}
		if (fin)
			*fin = '\n';
	}
}

static int	lire_nombres(char **av, int ac, int **out)
{
	int		n;
	int		i;
	long	v;
	char	*f;
	char	*p;
	int		*a;
	size_t	tot;

	tot = 1;
	for (i = 0; i < ac; i++)
		tot += strlen(av[i]) / 2 + 1;
	a = malloc(sizeof(int) * tot);
	*out = a;
	n = 0;
	for (i = 0; i < ac; i++)
	{
		if (av[i][0] == '-' && av[i][1] == '-')
			continue ;
		p = av[i];
		while (*p == ' ')
			p++;
		if (!*p)
			return (-1);
		while (*p)
		{
			v = strtol(p, &f, 10);
			if (f == p || (*f && *f != ' ') || v > INT_MAX || v < INT_MIN)
				return (-1);
			a[n++] = (int)v;
			p = f;
			while (*p == ' ')
				p++;
		}
	}
	return (n);
}

static void	afficher(t_res *r, t_buf *out, t_buf *err)
{
	char	v[260];
	int		i;

	printf("etat\t%s\nsignal\t%d\ncode\t%d\nms\t%ld\nlignes\t%ld\ntri\t%s\nraison\t%s\nsans_fin\t%d\n",
		r->etat, r->signal, r->code, r->ms, r->lignes, r->tri, r->raison, r->sans_fin);
	printf("ops");
	for (i = 0; i < NOPS; i++)
		printf("\t%ld", r->ops[i]);
	printf("\nout_octets\t%ld\nerr_octets\t%ld\n", out->n, err->n);
	montrer(out->n ? out->d : "", out->n > 80 ? 80 : out->n, v, sizeof(v));
	printf("out_debut\t%s\n", v);
	montrer(err->n ? err->d : "", err->n > 120 ? 120 : err->n, v, sizeof(v));
	printf("err_debut\t%s\n", v);
	printf("bench\t%d\nb_desordre\t%s\nb_strategie\t%s\nb_total\t%ld\nb_ops", r->bench, r->b_desordre, r->b_strategie, r->b_total);
	for (i = 0; i < NOPS; i++)
		printf("\t%ld", r->b_ops[i]);
	printf("\ndesordre\t%s\n", r->desordre);
}

static void	une_fois(char **av, long delai, int *a, int n, t_res *r, t_buf *out, t_buf *err)
{
	memset(r, 0, sizeof(*r));
	out->n = 0;
	err->n = 0;
	if (out->d)
		out->d[0] = '\0';
	if (err->d)
		err->d[0] = '\0';
	executer(av, delai, out, err, r);
	if (a && n >= 0 && !strcmp(r->etat, "OK"))
		verifier(out, a, n, r);
	desordre(a, n > 0 ? n : 0, r->desordre, sizeof(r->desordre));
	lire_bench(err, r);
}

static int	m_run(int ac, char **av)
{
	t_res	r;
	t_buf	out;
	t_buf	err;
	int		*a;
	int		n;
	FILE	*f;

	if (ac < 4)
		return (2);
	memset(&out, 0, sizeof(out));
	memset(&err, 0, sizeof(err));
	n = lire_nombres(av + 4, ac - 4, &a);
	une_fois(av + 3, atol(av[1]), n >= 0 ? a : NULL, n, &r, &out, &err);
	afficher(&r, &out, &err);
	if (strcmp(av[2], "-"))
	{
		f = fopen(av[2], "w");
		if (f)
		{
			fwrite(out.d ? out.d : "", 1, out.n, f);
			fclose(f);
		}
	}
	free(a);
	free(out.d);
	free(err.d);
	return (0);
}

static int	m_gen(int ac, char **av)
{
	int		*a;
	int		n;
	int		i;

	if (ac < 3)
		return (2);
	n = atoi(av[1]);
	if (n < 1 || n > 100000)
		return (2);
	a = malloc(sizeof(int) * n);
	generer(n, strtoull(av[2], NULL, 10), ac > 3 ? atoi(av[3]) : -1, a);
	for (i = 0; i < n; i++)
		printf(i ? " %d" : "%d", a[i]);
	printf("\n");
	free(a);
	return (0);
}

static int	m_serie(int ac, char **av)
{
	t_res				r;
	t_buf				out;
	t_buf				err;
	int					*a;
	char				**argv;
	int					nf;
	int					n;
	int					k;
	int					i;
	int					j;
	unsigned long long	s;

	if (ac < 6)
		return (2);
	n = atoi(av[2]);
	k = atoi(av[3]);
	s = strtoull(av[4], NULL, 10);
	nf = ac - 6;
	a = malloc(sizeof(int) * n);
	argv = malloc(sizeof(char *) * (n + nf + 2));
	memset(&out, 0, sizeof(out));
	memset(&err, 0, sizeof(err));
	argv[0] = av[5];
	for (j = 0; j < nf; j++)
		argv[1 + j] = av[6 + j];
	for (j = 0; j < n; j++)
		argv[1 + nf + j] = malloc(16);
	argv[1 + nf + n] = NULL;
	for (i = 0; i < k; i++)
	{
		if (getenv("TDF_PS_STOP") && access(getenv("TDF_PS_STOP"), F_OK) == 0)
			break ;
		generer(n, s + i, ac > 0 && getenv("TDF_PS_DESORDRE") ? atoi(getenv("TDF_PS_DESORDRE")) : -1, a);
		for (j = 0; j < n; j++)
			snprintf(argv[1 + nf + j], 16, "%d", a[j]);
		une_fois(argv, atol(av[1]), a, n, &r, &out, &err);
		printf("R\t%llu\t%s\t%s\t%ld\t%ld\t%d\t%s\t%s\t%ld\t%s\n", s + i, r.etat, r.tri[0] ? r.tri : "-", r.lignes, r.ms, r.signal,
			r.raison[0] ? r.raison : "-", r.bench ? r.b_strategie : "-", r.b_total, r.desordre);
		fflush(stdout);
		if (strcmp(r.etat, "OK") && getenv("TDF_PS_STOP"))
			fclose(fopen(getenv("TDF_PS_STOP"), "w"));
	}
	for (j = 0; j < n; j++)
		free(argv[1 + nf + j]);
	free(argv);
	free(a);
	free(out.d);
	free(err.d);
	return (0);
}

static int	m_perms(int ac, char **av)
{
	t_res	r;
	t_buf	out;
	t_buf	err;
	int		a[8];
	int		p[8];
	char	nb[8][16];
	char	*argv[12];
	int		n;
	int		i;
	int		j;
	int		t;
	int		fini;

	if (ac < 4)
		return (2);
	n = atoi(av[2]);
	if (n < 1 || n > 7)
		return (2);
	memset(&out, 0, sizeof(out));
	memset(&err, 0, sizeof(err));
	for (i = 0; i < n; i++)
		p[i] = i;
	argv[0] = av[3];
	fini = 0;
	while (!fini)
	{
		for (i = 0; i < n; i++)
		{
			a[i] = p[i] * 3 - 4;
			snprintf(nb[i], sizeof(nb[i]), "%d", a[i]);
			argv[1 + i] = nb[i];
		}
		argv[1 + n] = NULL;
		une_fois(argv, atol(av[1]), a, n, &r, &out, &err);
		printf("P\t");
		for (i = 0; i < n; i++)
			printf(i ? " %d" : "%d", a[i]);
		printf("\t%s\t%s\t%ld\t%d\t%s\n", r.etat, r.tri[0] ? r.tri : "-", r.lignes, r.signal, r.raison[0] ? r.raison : "-");
		fflush(stdout);
		for (i = n - 2; i >= 0 && p[i] > p[i + 1]; i--)
			;
		if (i < 0)
			fini = 1;
		else
		{
			for (j = n - 1; p[j] < p[i]; j--)
				;
			t = p[i];
			p[i] = p[j];
			p[j] = t;
			for (j = i + 1, t = n - 1; j < t; j++, t--)
			{
				int	x;

				x = p[j];
				p[j] = p[t];
				p[t] = x;
			}
		}
	}
	free(out.d);
	free(err.d);
	return (0);
}

static int	m_desordre(int ac, char **av)
{
	int		*a;
	int		n;
	char	d[24];

	n = lire_nombres(av + 1, ac - 1, &a);
	desordre(a, n > 0 ? n : 0, d, sizeof(d));
	printf("%s\n", d);
	free(a);
	return (0);
}

int	main(int ac, char **av)
{
	signal(SIGPIPE, SIG_IGN);
	if (ac > 1 && !strcmp(av[1], "run"))
		return (m_run(ac - 1, av + 1));
	if (ac > 1 && !strcmp(av[1], "gen"))
		return (m_gen(ac - 1, av + 1));
	if (ac > 1 && !strcmp(av[1], "serie"))
		return (m_serie(ac - 1, av + 1));
	if (ac > 1 && !strcmp(av[1], "perms"))
		return (m_perms(ac - 1, av + 1));
	if (ac > 1 && !strcmp(av[1], "desordre"))
		return (m_desordre(ac - 1, av + 1));
	fprintf(stderr, "tdf_ps run|gen|serie|perms|desordre\n");
	return (2);
}
