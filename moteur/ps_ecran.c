#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fous.h"

#define PMAX 200
#define POPS_MAX 200000

typedef struct s_pl
{
	int		section;
	char	st[12];
	char	titre[200];
	char	detail[400];
	char	rejeu[16];
}	t_pl;

typedef struct s_pb
{
	int		n;
	int		mn;
	int		mo;
	int		mx;
	int		s1;
	int		s2;
	int		s3;
}	t_pb;

static t_pl	g_pl[PMAX];
static int	g_npl;
static char	g_psec[24][120];
static int	g_npsec;
static char	g_pfatal[200];
static int	g_pok;
static int	g_pko;
static int	g_pinfo;
static t_pb	g_pbm[2];
static int	g_npbm;

static void	ps_lire(const char *path)
{
	char	l[1400];
	char	*c[10];
	char	*q;
	FILE	*f;
	int		n;

	g_npl = 0;
	g_npsec = 0;
	g_npbm = 0;
	g_pfatal[0] = '\0';
	g_pok = -1;
	g_pko = 0;
	g_pinfo = 0;
	f = fopen(path, "r");
	if (!f)
		return ;
	while (fgets(l, sizeof(l), f))
	{
		l[strcspn(l, "\r\n")] = '\0';
		n = 0;
		c[n++] = l;
		for (q = l; *q && n < 10; q++)
			if (*q == '\t')
			{
				*q = '\0';
				c[n++] = q + 1;
			}
		if (l[0] == 'S' && n >= 2 && g_npsec < 24)
			snprintf(g_psec[g_npsec++], sizeof(g_psec[0]), "%s", c[1]);
		else if (l[0] == 'L' && n >= 3 && g_npl < PMAX)
		{
			g_pl[g_npl].section = g_npsec - 1;
			snprintf(g_pl[g_npl].st, sizeof(g_pl[0].st), "%s", c[1]);
			snprintf(g_pl[g_npl].titre, sizeof(g_pl[0].titre), "%s", c[2]);
			snprintf(g_pl[g_npl].detail, sizeof(g_pl[0].detail), "%s", n > 3 ? c[3] : "");
			snprintf(g_pl[g_npl].rejeu, sizeof(g_pl[0].rejeu), "%s", n > 4 ? c[4] : "");
			g_npl++;
		}
		else if (l[0] == 'X' && n >= 2)
			snprintf(g_pfatal, sizeof(g_pfatal), "%s", c[1]);
		else if (l[0] == 'F' && n >= 4)
		{
			g_pok = atoi(c[1]);
			g_pko = atoi(c[2]);
			g_pinfo = atoi(c[3]);
		}
		else if (l[0] == 'B' && n >= 10 && g_npbm < 2)
		{
			g_pbm[g_npbm].n = atoi(c[1]);
			g_pbm[g_npbm].mn = atoi(c[2]);
			g_pbm[g_npbm].mo = atoi(c[3]);
			g_pbm[g_npbm].mx = atoi(c[4]);
			g_pbm[g_npbm].s1 = atoi(c[7]);
			g_pbm[g_npbm].s2 = atoi(c[8]);
			g_pbm[g_npbm].s3 = atoi(c[9]);
			g_npbm++;
		}
	}
	fclose(f);
}

static t_rgb	ps_vert(void)
{
	return (tdf_daltonien() ? rgb(90, 170, 255) : rgb(120, 230, 150));
}

static t_rgb	ps_rouge(void)
{
	return (tdf_daltonien() ? rgb(255, 150, 60) : rgb(255, 110, 110));
}

static t_rgb	ps_couleur(const char *st)
{
	if (!strcmp(st, "OK"))
		return (ps_vert());
	if (!strcmp(st, "INFO") || !strcmp(st, "NOTE"))
		return (rgb(255, 215, 120));
	return (ps_rouge());
}

static const char	*ps_sens(const char *st)
{
	if (!strcmp(st, "OK"))
		return (L("Tout est bon pour cette vérification.", "Everything is fine for this check."));
	if (!strcmp(st, "INFO") || !strcmp(st, "NOTE"))
		return (L("Pour info : ce point ne compte pas dans le résultat.", "For info: this point does not count in the result."));
	if (!strcmp(st, "CRASH"))
		return (L("Plantage : le sujet interdit segfault, bus error et double free, même sur une entrée bizarre.",
				"Crash: the subject forbids segfault, bus error and double free, even on a strange input."));
	if (!strcmp(st, "FUITE"))
		return (L("Fuite mémoire : un malloc n'est jamais libéré.", "Memory leak: a malloc is never freed."));
	if (!strcmp(st, "BOUCLE"))
		return (L("Boucle infinie ou bien trop lent : le temps limite est dépassé.", "Infinite loop or far too slow: the time limit is exceeded."));
	return (L("Résultat faux : à corriger.", "Wrong result: to fix."));
}

static void	ps_jauge(int x, int y, int w, t_pb *b)
{
	char	tmp[200];
	int		lb;
	int		i;
	int		pos;
	double	v;
	t_rgb	c;

	snprintf(tmp, sizeof(tmp), L("%d nombres : pire %d · moyenne %d", "%d numbers: worst %d · average %d"), b->n, b->mx, b->mo);
	text_at(x, y, b->mx < b->s1 ? theme()->text : ps_rouge(), tmp);
	lb = w - 46;
	if (lb > 50)
		lb = 50;
	if (lb < 10)
		return ;
	at(x + 44, y);
	pos = (int)((double)b->mx * lb / (b->s1 * 1.25));
	for (i = 0; i < lb; i++)
	{
		v = (double)(i + 1) * b->s1 * 1.25 / lb;
		c = v <= b->s3 ? rgb(80, 200, 140) : v <= b->s2 ? rgb(150, 210, 110) : v <= b->s1 ? rgb(240, 200, 90) : rgb(230, 90, 90);
		if (tdf_daltonien())
			c = v <= b->s3 ? rgb(70, 150, 255) : v <= b->s2 ? rgb(130, 190, 255) : v <= b->s1 ? rgb(240, 200, 90) : rgb(255, 140, 40);
		fg(i <= pos ? c : mix(c, theme()->bg, 0.7));
		out(i == pos ? "▲" : "■");
	}
	fg(theme()->dim);
	outf(" %d/%d/%d", b->s3, b->s2, b->s1);
}

static int	ps_rangs(int *v, int n, int *r)
{
	int	i;
	int	j;

	for (i = 0; i < n; i++)
	{
		r[i] = 0;
		for (j = 0; j < n; j++)
			r[i] += v[j] < v[i];
	}
	return (0);
}

static int	ps_op(const char *s)
{
	static const char	*ops[11] = {"sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr"};
	int					i;

	for (i = 0; i < 11; i++)
		if (!strcmp(s, ops[i]))
			return (i);
	return (-1);
}

static void	ps_rot(int *p, int n, int s)
{
	int	t;

	if (n < 2)
		return ;
	if (s > 0)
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

static void	ps_push(int *s, int *ns, int *d, int *nd)
{
	if (!*ns)
		return ;
	memmove(d + 1, d, sizeof(int) * *nd);
	d[0] = s[0];
	(*nd)++;
	memmove(s, s + 1, sizeof(int) * (*ns - 1));
	(*ns)--;
}

static void	ps_swap(int *p, int n)
{
	int	t;

	if (n < 2)
		return ;
	t = p[0];
	p[0] = p[1];
	p[1] = t;
}

static void	ps_appliquer(int o, int *a, int *na, int *b, int *nb)
{
	if (o == 0 || o == 2)
		ps_swap(a, *na);
	if (o == 1 || o == 2)
		ps_swap(b, *nb);
	if (o == 3)
		ps_push(b, nb, a, na);
	if (o == 4)
		ps_push(a, na, b, nb);
	if (o == 5 || o == 7)
		ps_rot(a, *na, 1);
	if (o == 6 || o == 7)
		ps_rot(b, *nb, 1);
	if (o == 8 || o == 10)
		ps_rot(a, *na, -1);
	if (o == 9 || o == 10)
		ps_rot(b, *nb, -1);
}

static void	ps_pile(int x, int y, int h, int w, int *p, int np, int *v, int *rg, int n, int haut)
{
	char	tmp[40];
	int		i;
	int		lb;
	int		k;

	for (i = 0; i < h && i < np; i++)
	{
		if (i == h - 1 && np > h)
		{
			snprintf(tmp, sizeof(tmp), L("… et %d de plus", "… and %d more"), np - h + 1);
			text_at(x, y + i, theme()->dim, tmp);
			break ;
		}
		at(x, y + i);
		fg(i == 0 && haut ? theme()->accent2 : theme()->dim);
		outf("%11d ", v[p[i]]);
		lb = n > 1 ? 1 + rg[p[i]] * (w - 14) / (n - 1) : 1;
		fg(mix(rgb(90, 170, 255), rgb(255, 90, 170), n > 1 ? (double)rg[p[i]] / (n - 1) : 0));
		for (k = 0; k < lb; k++)
			out("█");
	}
}

static void	ps_pas(const char *id)
{
	char	path[800];
	char	l[64];
	char	*buf;
	char	*p;
	char	*f;
	int		*v;
	int		*rg;
	int		*ops;
	int		*a;
	int		*b;
	int		n;
	int		nops;
	int		bad;
	int		pas;
	int		i;
	int		na;
	int		nb;
	int		k;
	int		lecture;
	int		delai;
	int		w;
	int		h;
	long	lu;
	FILE	*fp;
	char	tmp[300];
	static const char	*noms[11] = {"sa", "sb", "ss", "pa", "pb", "ra", "rb", "rr", "rra", "rrb", "rrr"};

	snprintf(path, sizeof(path), "%s/derniere/push_swap/%s.txt", g_savedir, id);
	fp = fopen(path, "r");
	if (!fp)
		return ;
	buf = malloc(1 << 20);
	if (!buf || !fgets(buf, 1 << 20, fp))
	{
		free(buf);
		fclose(fp);
		return ;
	}
	n = 0;
	for (p = buf; *p; p++)
		if (*p == '-' || (*p >= '0' && *p <= '9'))
		{
			n++;
			while (*p && *p != ' ' && *p != '\n')
				p++;
			if (!*p)
				break ;
		}
	v = malloc(sizeof(int) * (n + 1));
	rg = malloc(sizeof(int) * (n + 1));
	a = malloc(sizeof(int) * (n + 1));
	b = malloc(sizeof(int) * (n + 1));
	ops = malloc(sizeof(int) * POPS_MAX);
	n = 0;
	for (p = buf; *p; )
	{
		lu = strtol(p, &f, 10);
		if (f == p)
		{
			p++;
			continue ;
		}
		v[n++] = (int)lu;
		p = f;
	}
	nops = 0;
	bad = 0;
	while (nops < POPS_MAX && fgets(l, sizeof(l), fp))
	{
		l[strcspn(l, "\r\n")] = '\0';
		ops[nops] = ps_op(l);
		if (ops[nops] < 0)
		{
			bad = 1;
			break ;
		}
		nops++;
	}
	fclose(fp);
	free(buf);
	ps_rangs(v, n, rg);
	pas = 0;
	lecture = 0;
	delai = n > 50 ? 30 : 300;
	tdf_key_vider();
	cls();
	while (1)
	{
		na = n;
		nb = 0;
		for (i = 0; i < n; i++)
			a[i] = i;
		for (i = 0; i < pas; i++)
			ps_appliquer(ops[i], a, &na, b, &nb);
		w = term_cols();
		h = term_rows() - 7;
		if (h < 3)
			h = 3;
		bgc(theme()->bg);
		frame();
		if (pas > 0)
			snprintf(tmp, sizeof(tmp), L("PAS À PAS · coup %d sur %d · %s", "STEP BY STEP · move %d of %d · %s"), pas, nops, noms[ops[pas - 1]]);
		else
			snprintf(tmp, sizeof(tmp), L("PAS À PAS · départ · %d coups", "STEP BY STEP · start · %d moves"), nops);
		center(1, theme()->accent, tmp);
		if (pas == nops)
		{
			k = nb == 0;
			for (i = 0; k && i + 1 < na; i++)
				k = rg[a[i]] < rg[a[i + 1]];
			if (bad)
				center(2, ps_rouge(), L("Arrêt : la ligne suivante n'est pas une opération.", "Stop: the next line is not an operation."));
			else
				center(2, k ? ps_vert() : ps_rouge(), k ? L("Fin : la pile a est triée, la pile b est vide.", "End: stack a is sorted, stack b is empty.")
					: L("Fin : ce n'est pas trié.", "End: it is not sorted."));
		}
		text_at(2, 3, theme()->accent2, L("pile a", "stack a"));
		text_at(w / 2 + 1, 3, theme()->accent2, L("pile b", "stack b"));
		ps_pile(2, 4, h, w / 2 - 3, a, na, v, rg, n, pas > 0);
		ps_pile(w / 2 + 1, 4, h, w / 2 - 3, b, nb, v, rg, n, pas > 0);
		foot_line(2, lecture ? L("Espace : pause   ◀ ▶ un coup   ▲ ▼ vitesse   Échap : retour", "Space: pause   ◀ ▶ one move   ▲ ▼ speed   Esc: back")
			: L("◀ ▶ un coup   Espace : lecture   ▲ ▼ vitesse   Entrée : aller à la fin   Échap : retour",
				"◀ ▶ one move   Space: play   ▲ ▼ speed   Enter: jump to the end   Esc: back"));
		flush();
		k = key_dir(key_read(lecture ? delai : 300));
		if (k <= 0 && lecture)
		{
			if (pas < nops)
				pas++;
			else
				lecture = 0;
		}
		else if (k == 1002 && pas < nops)
			pas++;
		else if (k == 1003 && pas > 0)
			pas--;
		else if (k == 1000 && delai > 10)
			delai = delai * 2 / 3;
		else if (k == 1001 && delai < 2000)
			delai = delai * 3 / 2 + 1;
		else if (k == ' ')
			lecture = !lecture;
		else if (k == '\r' || k == '\n')
			pas = pas == nops ? 0 : nops;
		else if (key_quit(k) || k == 127 || k == 8)
			break ;
		if (k > 0)
			cls();
	}
	free(v);
	free(rg);
	free(a);
	free(b);
	free(ops);
	cls();
}

static int	ps_hauteur(int top, int sel)
{
	int	y;
	int	i;
	int	sec;

	y = 0;
	sec = top > 0 ? g_pl[top - 1].section : -2;
	for (i = top; i <= sel && i < g_npl; i++)
	{
		if (g_pl[i].section != sec)
		{
			sec = g_pl[i].section;
			if (sec >= 0)
				y += y > 0 ? 2 : 1;
		}
		y++;
	}
	return (y);
}

void	tdf_ecran_ps(const char *path)
{
	char	tmp[400];
	char	np[700];
	int		sel;
	int		top;
	int		h;
	int		lw;
	int		w;
	int		x;
	int		y;
	int		y0;
	int		i;
	int		k;
	int		nb;
	int		nf;
	int		sec;

	ps_lire(path);
	snprintf(np, sizeof(np), "%s/derniere/norme_push_swap.txt", g_savedir);
	sel = 0;
	for (i = 0; i < g_npl; i++)
		if (strcmp(g_pl[i].st, "OK") && strcmp(g_pl[i].st, "INFO") && strcmp(g_pl[i].st, "NOTE"))
		{
			sel = i;
			break ;
		}
	top = 0;
	tdf_key_vider();
	cls();
	while (1)
	{
		w = term_cols() - 4 < 130 ? term_cols() - 4 : 130;
		x = (term_cols() - w) / 2;
		lw = w * 55 / 100;
		bgc(theme()->bg);
		frame();
		if (g_pok < 0)
			snprintf(tmp, sizeof(tmp), "%s", L("RÉSULTATS PUSH_SWAP BÊTA · test interrompu", "PUSH_SWAP RESULTS BETA · test interrupted"));
		else
			snprintf(tmp, sizeof(tmp), L("RÉSULTATS PUSH_SWAP BÊTA  ·  %d OK  ·  %d en échec  ·  %d pour info",
					"PUSH_SWAP RESULTS BETA  ·  %d OK  ·  %d failing  ·  %d for info"), g_pok, g_pko, g_pinfo);
		center(1, g_pok >= 0 && g_pko == 0 && !g_pfatal[0] ? ps_vert() : ps_rouge(), tmp);
		y0 = 2;
		if (g_pfatal[0])
			center(y0++, ps_rouge(), g_pfatal);
		for (i = 0; i < g_npbm; i++)
			ps_jauge(x, y0++, w, &g_pbm[i]);
		nb = tdf_norme_compte(np, &nf);
		if (nb > 0)
			snprintf(tmp, sizeof(tmp), L("NORMINETTE : %d erreur(s) dans %d fichier(s) · n pour les voir",
					"NORMINETTE: %d error(s) in %d file(s) · n to see them"), nb, nf);
		else
			snprintf(tmp, sizeof(tmp), "%s", nb == 0 ? L("norminette : aucune erreur", "norminette: no error")
				: L("norminette : pas lancée", "norminette: not run"));
		text_at(x, y0, nb > 0 ? ps_rouge() : nb == 0 ? ps_vert() : theme()->dim, tmp);
		y0 += 2;
		h = term_rows() - y0 - 3;
		if (h < 4)
			h = 4;
		if (sel < top)
			top = sel;
		while (top < sel && ps_hauteur(top, sel) > h - 1)
			top++;
		y = y0;
		sec = top > 0 ? g_pl[top - 1].section : -2;
		for (i = top; i < g_npl && y < y0 + h; i++)
		{
			if (g_pl[i].section != sec)
			{
				sec = g_pl[i].section;
				if (sec >= 0)
				{
					if (y > y0)
						y++;
					if (y >= y0 + h)
						break ;
					text_clip(x, y++, theme()->accent2, g_psec[sec], lw);
					if (y >= y0 + h)
						break ;
				}
			}
			at(x, y);
			if (i == sel)
				bgc(mix(theme()->bg, theme()->accent, 0.22));
			fg(ps_couleur(g_pl[i].st));
			outf(" %s %-6s ", i == sel ? "▶" : " ", g_pl[i].st);
			bgc(theme()->bg);
			text_clip(x + 11, y, i == sel ? theme()->accent2 : theme()->text, g_pl[i].titre, lw - 14);
			if (g_pl[i].rejeu[0])
				text_at(x + lw - 2, y, theme()->dim, "▸");
			y++;
		}
		if (g_npl)
		{
			y = y0;
			text_at(x + lw + 3, y++, ps_couleur(g_pl[sel].st), g_pl[sel].st);
			y = text_wrap(x + lw + 3, y, y + 4, w - lw - 4, theme()->text, g_pl[sel].titre) + 1;
			if (g_pl[sel].detail[0])
				y = text_wrap(x + lw + 3, y, y + 8, w - lw - 4, theme()->dim, g_pl[sel].detail) + 1;
			y = text_wrap(x + lw + 3, y, y + 4, w - lw - 4, ps_couleur(g_pl[sel].st), ps_sens(g_pl[sel].st)) + 1;
			if (g_pl[sel].rejeu[0])
			{
				at(x + lw + 3, y);
				bgc(rgb(150, 195, 255));
				fg(rgb(20, 20, 30));
				out(L(" Entrée : voir pas à pas ", " Enter: watch step by step "));
				bgc(theme()->bg);
				if (tdf_nouveau("3.9"))
				{
					out(" ");
					tdf_badge_new();
				}
			}
		}
		else
			text_at(x, y0, theme()->dim, L("Aucun résultat : relance le test de ton push_swap.", "No result: run the test of your push_swap again."));
		foot_line(x, L("▲ ▼ choisir   Entrée : pas à pas (▸)   n : norminette   Échap : retour au menu",
				"▲ ▼ pick   Enter: step by step (▸)   n: norminette   Esc: back to the menu"));
		flush();
		k = key_dir(key_read(200));
		if (k == 1000 && sel > 0)
			sel--;
		else if (k == 1001 && sel < g_npl - 1)
			sel++;
		else if (k == 'n' || k == 'N')
			tdf_norme_voir(np, "push_swap");
		else if ((k == '\r' || k == '\n') && g_npl && g_pl[sel].rejeu[0])
			ps_pas(g_pl[sel].rejeu);
		else if (k == '\r' || k == '\n' || key_quit(k) || k == 127 || k == 8)
			break ;
		if (k > 0)
			cls();
	}
	cls();
}
