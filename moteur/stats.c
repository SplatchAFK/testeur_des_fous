#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include "fous.h"

#define SMAXITEM 120
#define SMAXRUN 3000
#define SMAXKIND 10
#define SMAXX 3000
#define SGARDE 49
#define SVUE 50

typedef struct s_sitem
{
	char	mod[12];
	char	name[40];
	int		fails;
	long	last;
	char	kind[4][16];
	int		kn[4];
	int		nk;
}	t_sitem;

typedef struct s_sdata
{
	int		runs[5];
	long	first;
	long	last;
	int		days;
	int		streak;
	int		recent;
	int		before;
	int		nratio;
	int		best;
	float	ratio[SMAXRUN];
	long	day[SMAXRUN];
	long	rt[SMAXRUN];
	char	rmod[SMAXRUN];
	short	rok[SMAXRUN];
	short	rtot[SMAXRUN];
	short	kfail[SMAXRUN];
	int		dur[SMAXRUN];
	t_sitem	it[SMAXITEM];
	int		nit;
	char	kind[SMAXKIND][16];
	int		kn[SMAXKIND];
	int		nk;
	long	xt[SMAXX];
	long	xv[SMAXX];
	int		nx;
}	t_sdata;

static FILE		*g_sf;
static char		g_smod[12];
static long		g_st;
static t_sdata	g_sd;
static int		g_w = 80;

static void	stats_path(char *b, size_t n)
{
	snprintf(b, n, "%s/stats.txt", g_savedir);
}

static void	stats_trim(const char *path)
{
	FILE	*f;
	char	*buf;
	char	**ln;
	char	vu[8][12];
	char	m[12];
	char	tmpf[640];
	long	size;
	long	t;
	long	cut;
	int		n;
	int		nr;
	int		nv;
	int		ok;
	int		tot;
	int		dx;
	int		i;
	int		k;

	f = fopen(path, "rb");
	if (!f)
		return ;
	fseek(f, 0, SEEK_END);
	size = ftell(f);
	rewind(f);
	buf = size >= 0 ? malloc(size + 1) : NULL;
	if (!buf || fread(buf, 1, size, f) != (size_t)size)
	{
		free(buf);
		fclose(f);
		return ;
	}
	fclose(f);
	buf[size] = '\0';
	for (n = 1, i = 0; i < size; i++)
		n += buf[i] == '\n';
	ln = malloc(sizeof(char *) * n);
	if (!ln)
	{
		free(buf);
		return ;
	}
	for (n = 0, nr = 0, i = 0; i <= size; n++)
	{
		ln[n] = buf + i;
		while (i < size && buf[i] != '\n')
			i++;
		buf[i++] = '\0';
		nr += ln[n][0] == 'R';
	}
	cut = 0;
	for (k = 0, i = 0; nr > SGARDE && i < n; i++)
		if (ln[i][0] == 'R' && ++k == nr - SGARDE + 1 && sscanf(ln[i], "R %ld", &cut) != 1)
			cut = 0;
	snprintf(tmpf, sizeof(tmpf), "%s.tmp", path);
	f = cut ? fopen(tmpf, "wb") : NULL;
	if (f)
	{
		nv = 0;
		dx = -1;
		for (i = 0; i < n; i++)
		{
			if (sscanf(ln[i], "V %ld %11s", &t, m) == 2
				|| (sscanf(ln[i], "R %ld %11s %d %d", &t, m, &ok, &tot) == 4 && tot > 0 && ok == tot && t < cut))
			{
				for (k = 0; k < nv && strcmp(vu[k], m); k++)
					;
				if (k == nv && nv < 8)
				{
					snprintf(vu[nv++], 12, "%s", m);
					fprintf(f, "V %ld %s\n", t, m);
				}
			}
			else if (sscanf(ln[i], "X %ld", &t) == 1 && t < cut)
				dx = i;
		}
		if (dx >= 0)
			fprintf(f, "%s\n", ln[dx]);
		for (i = 0; i < n; i++)
			if (ln[i][0] && ln[i][0] != 'V' && sscanf(ln[i] + 1, " %ld", &t) == 1 && t >= cut)
				fprintf(f, "%s\n", ln[i]);
		fclose(f);
		rename(tmpf, path);
		chmod(path, 0600);
	}
	free(ln);
	free(buf);
}

void	tdf_stats_xp(long xp)
{
	static int	lu;
	static long	dernier = -1;
	FILE		*f;
	char		path[620];
	char		l[200];
	long		t;
	long		v;

	if (!g_savedir || xp <= 0 || getenv("TDF_SANS_STATS"))
		return ;
	stats_path(path, sizeof(path));
	if (!lu)
	{
		lu = 1;
		f = fopen(path, "r");
		while (f && fgets(l, sizeof(l), f))
			if (sscanf(l, "X %ld %ld", &t, &v) == 2)
				dernier = v;
		if (f)
			fclose(f);
	}
	if (xp == dernier)
		return ;
	f = fopen(path, "a");
	if (!f)
		return ;
	fprintf(f, "X %ld %ld\n", (long)time(NULL), xp);
	fclose(f);
	chmod(path, 0600);
	dernier = xp;
}

static void	stats_word(char *dst, size_t n, const char *src)
{
	size_t	i;

	for (i = 0; src && src[i] && i + 1 < n; i++)
		dst[i] = (src[i] == ' ' || src[i] == '\t' || src[i] == '\n') ? '_' : src[i];
	dst[i] = '\0';
	if (!i && n > 1)
	{
		dst[0] = '?';
		dst[1] = '\0';
	}
}

void	tdf_stats_begin(const char *module)
{
	char	path[620];

	if (getenv("TDF_SANS_STATS"))
		return ;
	stats_path(path, sizeof(path));
	stats_trim(path);
	g_sf = fopen(path, "a");
	if (!g_sf)
		return ;
	chmod(path, 0600);
	stats_word(g_smod, sizeof(g_smod), module);
	g_st = (long)time(NULL);
}

void	tdf_stats_fail(const char *name, const char *kind)
{
	char	a[40];
	char	b[16];

	if (!g_sf)
		return ;
	stats_word(a, sizeof(a), name);
	stats_word(b, sizeof(b), kind);
	fprintf(g_sf, "K %ld %s %s %s\n", g_st, g_smod, a, b);
}

void	tdf_stats_marquer(const char *module)
{
	char	path[620];
	FILE	*f;

	if (getenv("TDF_SANS_STATS"))
		return ;
	stats_path(path, sizeof(path));
	f = fopen(path, "a");
	if (!f)
		return ;
	fprintf(f, "V %ld %s\n", (long)time(NULL), module);
	fclose(f);
}

void	tdf_stats_end(int ok, int total)
{
	if (!g_sf)
		return ;
	fprintf(g_sf, "R %ld %s %d %d\n", g_st, g_smod, ok, total);
	fprintf(g_sf, "D %ld %s %ld\n", g_st, g_smod, (long)time(NULL) - g_st);
	fclose(g_sf);
	g_sf = NULL;
}

#ifndef TDF_STATS_SEUL

static long	day_of(long t)
{
	time_t		tt;
	struct tm	tmv;

	tt = (time_t)t;
	tmv = *localtime(&tt);
	tmv.tm_hour = 12;
	tmv.tm_min = 0;
	tmv.tm_sec = 0;
	return ((long)mktime(&tmv) / 86400);
}

static void	kind_add(char kind[][16], int *kn, int *nk, int max, const char *k)
{
	int	i;

	for (i = 0; i < *nk; i++)
	{
		if (!strcmp(kind[i], k))
		{
			kn[i]++;
			return ;
		}
	}
	if (*nk >= max)
		return ;
	snprintf(kind[*nk], 16, "%s", k);
	kn[*nk] = 1;
	(*nk)++;
}

static void	item_add(long t, const char *mod, const char *name, const char *kind)
{
	t_sitem	*it;
	int		i;

	for (i = 0; i < g_sd.nit; i++)
		if (!strcmp(g_sd.it[i].name, name) && !strcmp(g_sd.it[i].mod, mod))
			break ;
	if (i == g_sd.nit)
	{
		if (g_sd.nit >= SMAXITEM)
			return ;
		it = &g_sd.it[g_sd.nit++];
		memset(it, 0, sizeof(*it));
		snprintf(it->mod, sizeof(it->mod), "%s", mod);
		snprintf(it->name, sizeof(it->name), "%s", name);
	}
	it = &g_sd.it[i];
	it->fails++;
	if (t > it->last)
		it->last = t;
	kind_add(it->kind, it->kn, &it->nk, 4, kind);
	kind_add(g_sd.kind, g_sd.kn, &g_sd.nk, SMAXKIND, kind);
}

static int	item_cmp(const void *a, const void *b)
{
	const t_sitem	*x = a;
	const t_sitem	*y = b;

	if (x->fails != y->fails)
		return (y->fails - x->fails);
	return (y->last > x->last) - (y->last < x->last);
}

static void	stats_window(void)
{
	double	a;
	double	b;
	int		n;
	int		i;
	int		w;

	n = g_sd.nratio;
	w = n >= 20 ? 10 : n / 2;
	g_sd.recent = -1;
	g_sd.before = -1;
	if (n == 0)
		return ;
	if (w == 0)
		w = 1;
	a = 0;
	for (i = n - w; i < n; i++)
		a += g_sd.ratio[i];
	g_sd.recent = (int)(100.0 * a / w + 0.5);
	if (n - 2 * w < 0)
		return ;
	b = 0;
	for (i = n - 2 * w; i < n - w; i++)
		b += g_sd.ratio[i];
	g_sd.before = (int)(100.0 * b / w + 0.5);
}

static void	stats_days(void)
{
	long	today;
	long	prev;
	int		i;

	g_sd.days = 0;
	g_sd.streak = 0;
	g_sd.best = 0;
	prev = -1;
	today = 0;
	for (i = 0; i < g_sd.nratio; i++)
	{
		if (g_sd.day[i] != prev)
		{
			g_sd.days++;
			today = (prev >= 0 && g_sd.day[i] - prev == 1) ? today + 1 : 1;
			if (today > g_sd.best)
				g_sd.best = (int)today;
		}
		prev = g_sd.day[i];
	}
	if (!g_sd.nratio)
		return ;
	today = day_of((long)time(NULL));
	prev = g_sd.day[g_sd.nratio - 1];
	if (today - prev > 1)
		return ;
	g_sd.streak = 1;
	for (i = g_sd.nratio - 2; i >= 0; i--)
	{
		if (g_sd.day[i] == prev)
			continue ;
		if (prev - g_sd.day[i] != 1)
			break ;
		g_sd.streak++;
		prev = g_sd.day[i];
	}
}

static int	mod_num(const char *m)
{
	if (!strcmp(m, "printf"))
		return (1);
	if (!strcmp(m, "exam"))
		return (2);
	if (!strcmp(m, "gnl"))
		return (3);
	if (!strcmp(m, "push_swap"))
		return (4);
	return (0);
}

static void	stats_load(void)
{
	FILE	*f;
	char	path[620];
	char	line[200];
	char	mod[12];
	char	name[40];
	char	kind[16];
	long	t;
	long	kt;
	int		kn;
	int		ok;
	int		tot;

	kt = 0;
	kn = 0;
	memset(&g_sd, 0, sizeof(g_sd));
	stats_path(path, sizeof(path));
	f = fopen(path, "r");
	while (f && fgets(line, sizeof(line), f))
	{
		if (sscanf(line, "R %ld %11s %d %d", &t, mod, &ok, &tot) == 4 && tot > 0)
		{
			g_sd.runs[mod_num(mod)]++;
			if (!g_sd.first || t < g_sd.first)
				g_sd.first = t;
			if (t > g_sd.last)
				g_sd.last = t;
			if (g_sd.nratio == SMAXRUN)
			{
				memmove(g_sd.ratio, g_sd.ratio + 1, sizeof(float) * (SMAXRUN - 1));
				memmove(g_sd.day, g_sd.day + 1, sizeof(long) * (SMAXRUN - 1));
				memmove(g_sd.rt, g_sd.rt + 1, sizeof(long) * (SMAXRUN - 1));
				memmove(g_sd.rmod, g_sd.rmod + 1, SMAXRUN - 1);
				memmove(g_sd.rok, g_sd.rok + 1, sizeof(short) * (SMAXRUN - 1));
				memmove(g_sd.rtot, g_sd.rtot + 1, sizeof(short) * (SMAXRUN - 1));
				memmove(g_sd.kfail, g_sd.kfail + 1, sizeof(short) * (SMAXRUN - 1));
				memmove(g_sd.dur, g_sd.dur + 1, sizeof(int) * (SMAXRUN - 1));
				g_sd.nratio--;
			}
			g_sd.ratio[g_sd.nratio] = (float)ok / tot;
			g_sd.rt[g_sd.nratio] = t;
			g_sd.rmod[g_sd.nratio] = (char)mod_num(mod);
			g_sd.rok[g_sd.nratio] = (short)ok;
			g_sd.rtot[g_sd.nratio] = (short)tot;
			g_sd.kfail[g_sd.nratio] = (short)(kt == t ? kn : 0);
			g_sd.dur[g_sd.nratio] = 0;
			g_sd.day[g_sd.nratio++] = day_of(t);
			kn = 0;
		}
		else if (sscanf(line, "K %ld %11s %39s %15s", &t, mod, name, kind) == 4)
		{
			item_add(t, mod, name, kind);
			kn = kt == t ? kn + 1 : 1;
			kt = t;
		}
		else if (sscanf(line, "D %ld %11s %d", &t, mod, &ok) == 3 && g_sd.nratio && g_sd.rt[g_sd.nratio - 1] == t)
			g_sd.dur[g_sd.nratio - 1] = ok;
		else if (sscanf(line, "X %ld %d", &t, &ok) == 2)
		{
			if (g_sd.nx == SMAXX)
			{
				memmove(g_sd.xt, g_sd.xt + 1, sizeof(long) * (SMAXX - 1));
				memmove(g_sd.xv, g_sd.xv + 1, sizeof(long) * (SMAXX - 1));
				g_sd.nx--;
			}
			g_sd.xt[g_sd.nx] = t;
			g_sd.xv[g_sd.nx++] = ok;
		}
	}
	if (f)
		fclose(f);
	qsort(g_sd.it, g_sd.nit, sizeof(t_sitem), item_cmp);
	stats_window();
	stats_days();
}

static void	save_key(const char *key, char *out, size_t n)
{
	FILE	*f;
	char	path[620];
	char	line[9000];
	size_t	kl;

	out[0] = '\0';
	snprintf(path, sizeof(path), "%s/save.txt", g_savedir);
	f = fopen(path, "r");
	if (!f)
		return ;
	kl = strlen(key);
	while (fgets(line, sizeof(line), f))
	{
		if (!strncmp(line, key, kl) && line[kl] == '=')
		{
			line[strcspn(line, "\r\n")] = '\0';
			snprintf(out, n, "%s", line + kl + 1);
			break ;
		}
	}
	fclose(f);
}

static int	ones(const char *s)
{
	int	n;

	for (n = 0; *s; s++)
		n += *s == '1';
	return (n);
}

static void	date_of(long t, char *b, size_t n)
{
	time_t	tt;

	tt = (time_t)t;
	if (!t || !strftime(b, n, "%d/%m/%Y", localtime(&tt)))
		snprintf(b, n, "-");
}

static void	ago(long t, char *b, size_t n)
{
	long	d;

	d = day_of((long)time(NULL)) - day_of(t);
	if (d <= 0)
		snprintf(b, n, "%s", L("aujourd'hui", "today"));
	else if (d == 1)
		snprintf(b, n, "%s", L("hier", "yesterday"));
	else
		snprintf(b, n, L("il y a %ld j", "%ld d ago"), d);
}

static void	line_bar(int x, int y, const char *label, int v, int max)
{
	char	tmp[80];

	text_at(x, y, theme()->text, label);
	bar(x + 22, y, 10, max ? (double)v / max : 0, theme()->accent, theme()->accent2);
	snprintf(tmp, sizeof(tmp), "%d/%d", v, max);
	text_at(x + 33, y, v == max ? rgb(120, 230, 150) : theme()->dim, tmp);
}

static int	draw_progress(int x, int y)
{
	char	v[300];
	char	tmp[160];
	int		done;
	int		n;
	int		big;

	done = 0;
	text_at(x, y++, theme()->accent2, L("PROGRESSION", "PROGRESS"));
	snprintf(tmp, sizeof(tmp), L("Niveau %d · %ld XP · %ld Octets", "Level %d · %ld XP · %ld Octets"),
		level_of(g_save.xp), g_save.xp, g_save.octets);
	text_at(x, y++, theme()->text, tmp);
	snprintf(tmp, sizeof(tmp), L("Rang : %s · prochain rang au niveau %d", "Rank: %s · next rank at level %d"),
		tdf_rang(level_of(g_save.xp), v, sizeof(v)), (level_of(g_save.xp) - 1) / 10 * 10 + 11);
	text_at(x, y++, theme()->accent2, tmp);
	n = ones(g_save.cleared);
	done += n;
	line_bar(x, y++, L("Libft · fonctions", "Libft · functions"), n, NFN);
	n = g_save.boss[0] + g_save.boss[1] + g_save.boss[2];
	done += n;
	line_bar(x, y++, L("Libft · boss", "Libft · bosses"), n, 3);
	n = ones(g_save.exo);
	done += n;
	line_bar(x, y++, L("Libft · entraînement", "Libft · training"), n, NEXO);
	save_key("printf.chains", v, sizeof(v));
	n = ones(v);
	done += n;
	line_bar(x, y++, L("printf · chaînes", "printf · chains"), n, 9);
	save_key("printf.big", v, sizeof(v));
	big = atoi(v) != 0;
	done += big;
	line_bar(x, y++, L("printf · ft_printf", "printf · ft_printf"), big, 1);
	save_key("printf.dlc", v, sizeof(v));
	n = ones(v);
	done += n;
	line_bar(x, y++, L("printf · flags", "printf · flags"), n, 6);
	save_key("printf.exo", v, sizeof(v));
	n = ones(v);
	done += n;
	line_bar(x, y++, L("printf · entraînement", "printf · training"), n, 16);
	n = NFN + 3 + NEXO + 9 + 1 + 6 + 16;
	text_at(x, y, theme()->accent, L("Avancement global", "Overall progress"));
	bar(x + 22, y, 10, (double)done / n, rgb(120, 230, 150), rgb(255, 215, 0));
	snprintf(tmp, sizeof(tmp), "%d %%", (int)(100.0 * done / n + 0.5));
	text_at(x + 33, y++, theme()->text, tmp);
	return (y);
}

static void	draw_activity(int x, int y)
{
	char	v[300];
	char	tmp[200];
	char	d1[24];
	char	d2[24];
	int		ach;

	text_at(x, y++, theme()->accent2, L("ACTIVITÉ", "ACTIVITY"));
	save_key("printf.runs", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Lancements : Libft %d · printf %d", "Runs: Libft %d · printf %d"),
		g_save.runs, atoi(v));
	text_at(x, y++, theme()->text, tmp);
	snprintf(tmp, sizeof(tmp), L("Jours actifs : %d · série : %d j", "Active days: %d · streak: %d d"),
		g_sd.days, g_sd.streak);
	text_at(x, y++, theme()->text, tmp);
	date_of(g_sd.first, d1, sizeof(d1));
	date_of(g_sd.last, d2, sizeof(d2));
	snprintf(tmp, sizeof(tmp), L("Suivi : du %s au %s", "Tracked: %s to %s"), d1, d2);
	text_at(x, y++, theme()->dim, tmp);
	if (g_sd.recent < 0)
		snprintf(tmp, sizeof(tmp), "%s", L("Réussite récente : -", "Recent success: -"));
	else if (g_sd.before < 0)
		snprintf(tmp, sizeof(tmp), L("Réussite récente : %d %%", "Recent success: %d %%"), g_sd.recent);
	else
		snprintf(tmp, sizeof(tmp), L("Réussite récente : %d %%  %s %+d", "Recent success: %d %%  %s %+d"),
			g_sd.recent, g_sd.recent >= g_sd.before ? "▲" : "▼", g_sd.recent - g_sd.before);
	text_at(x, y++, g_sd.recent >= g_sd.before ? rgb(120, 230, 150) : rgb(255, 150, 90), tmp);
	save_key("printf.ach", v, sizeof(v));
	ach = ones(g_save.ach) + ones(v);
	snprintf(tmp, sizeof(tmp), L("Succès : %d · Badges : %d/%d", "Achievements: %d · Badges: %d/%d"),
		ach, ones(g_save.badges), NBADGE);
	text_at(x, y++, theme()->text, tmp);
	snprintf(tmp, sizeof(tmp), L("Objets : %d · Titres : %d", "Items: %d · Titles: %d"),
		ones(g_save.items), ones(g_save.titles));
	text_at(x, y++, theme()->text, tmp);
	snprintf(tmp, sizeof(tmp), L("Plantages du menu évités : %d", "Menu crashes avoided: %d"), g_save.crashes);
	text_at(x, y++, theme()->dim, tmp);
}

static const char	*g_lf[NFN] = {
	"isalpha", "isdigit", "isalnum", "isascii", "isprint", "strlen",
	"memset", "bzero", "memcpy", "memmove", "strlcpy", "strlcat",
	"toupper", "tolower", "strchr", "strrchr", "strncmp", "memchr",
	"memcmp", "strnstr", "atoi", "calloc", "strdup",
	"substr", "strjoin", "strtrim", "split", "itoa", "strmapi", "striteri",
	"putchar_fd", "putstr_fd", "putendl_fd", "putnbr_fd",
	"lstnew", "lstadd_front", "lstsize", "lstlast", "lstadd_back",
	"lstdelone", "lstclear", "lstiter", "lstmap"
};

static t_rgb	vert(void)
{
	return (rgb(120, 230, 150));
}

static t_rgb	orange(void)
{
	return (rgb(255, 150, 90));
}

static void	title(int x, int y, const char *s)
{
	text_at(x, y, theme()->accent2, s);
}

static void	spark(int x, int y, int w, int mod, const char *label)
{
	static const char	*b[8] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
	int					idx[200];
	int					n;
	int					i;
	int					k;
	float				r;

	n = 0;
	for (i = g_sd.nratio - 1; i >= 0 && n < w && n < 200; i--)
		if (mod < 0 || g_sd.rmod[i] == mod)
			idx[n++] = i;
	text_at(x, y, theme()->text, label);
	if (!n)
	{
		text_at(x, y + 1, theme()->dim, L("pas encore de lancement", "no run yet"));
		return ;
	}
	at(x, y + 1);
	for (k = n - 1; k >= 0; k--)
	{
		r = g_sd.ratio[idx[k]];
		fg(r >= 0.999f ? vert() : r >= 0.75f ? rgb(255, 215, 0) : orange());
		outf("%s", b[(int)(r * 7.0f + 0.5f)]);
	}
	text_at(x, y + 2, theme()->dim, L("ancien  →  récent  (hauteur : part de réussite)", "older  →  newer  (height: success share)"));
}

static int	weak(int x, int y, int maxy, int mod, int max)
{
	static const char	*mods[5] = {"libft", "printf", "exam", "gnl", "push_swap"};
	char				tmp[220];
	char				when[40];
	char				nom[48];
	t_sitem				*it;
	t_rgb				c;
	int					i;
	int					k;
	int					best;
	int					shown;

	title(x, y++, L("CE QUI ÉCHOUE LE PLUS", "WHAT FAILS MOST"));
	shown = 0;
	for (i = 0; i < g_sd.nit && y < maxy && shown < max; i++)
	{
		it = &g_sd.it[i];
		if (mod >= 0 && strcmp(it->mod, mods[mod]))
			continue ;
		if (!strcmp(it->name, "niveau"))
			continue ;
		best = 0;
		for (k = 1; k < it->nk; k++)
			if (it->kn[k] > it->kn[best])
				best = k;
		ago(it->last, when, sizeof(when));
		snprintf(nom, sizeof(nom), "%s", it->name);
		for (k = 0; (!strcmp(it->mod, "gnl") || !strcmp(it->mod, "push_swap")) && nom[k]; k++)
			if (nom[k] == '_')
				nom[k] = ' ';
		c = shown < 3 ? orange() : theme()->text;
		if (mod < 0)
		{
			text_clip(x, y, c, !strcmp(it->mod, "push_swap") ? "ps" : it->mod, 7);
			text_clip(x + 8, y, c, nom, 30);
			snprintf(tmp, sizeof(tmp), L("%3d échec(s) · %s", "%3d failure(s) · %s"), it->fails, when);
			text_at(x + 40, y++, c, tmp);
		}
		else
		{
			text_clip(x, y, c, nom, 34);
			snprintf(tmp, sizeof(tmp), L("%3d échec(s) · surtout %-7s · %s", "%3d failure(s) · mostly %-7s · %s"),
				it->fails, it->kind[best], when);
			text_at(x + 36, y++, c, tmp);
		}
		shown++;
	}
	if (!shown)
		text_at(x, y++, theme()->dim, L("Aucun échec enregistré.", "No failure recorded."));
	return (y);
}

static long	jours_avant(const char *iso)
{
	struct tm	t;
	time_t		fin;

	memset(&t, 0, sizeof(t));
	if (sscanf(iso, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday) != 3)
		return (-100000);
	t.tm_year -= 1900;
	t.tm_mon -= 1;
	t.tm_hour = 23;
	t.tm_min = 59;
	t.tm_isdst = -1;
	fin = mktime(&t);
	if (fin == (time_t)-1)
		return (-100000);
	return ((long)((fin - time(NULL)) / 86400));
}

int	tdf_date_ok(const char *s, char *iso, size_t n)
{
	int	a;
	int	m;
	int	j;

	if (sscanf(s, "%d-%d-%d", &a, &m, &j) == 3 && a > 1999)
		;
	else if (sscanf(s, "%d/%d/%d", &j, &m, &a) == 3 && a > 1999)
		;
	else
		return (0);
	if (m < 1 || m > 12 || j < 1 || j > 31 || a > 2100)
		return (0);
	snprintf(iso, n, "%04d-%02d-%02d", a, m, j);
	return (1);
}

int	tdf_echeances(t_ech *e, int max)
{
	char	p[700];
	char	l[200];
	char	*b;
	FILE	*f;
	int		n;

	n = 0;
	snprintf(p, sizeof(p), "%s/echeances.txt", g_savedir ? g_savedir : ".");
	f = fopen(p, "r");
	if (!f)
	{
		const char	*nm[9];

		nm[0] = L("Milestone 1 · Libft", "Milestone 1 · Libft");
		nm[1] = L("Milestone 2 · ft_printf et get_next_line", "Milestone 2 · ft_printf and get_next_line");
		nm[2] = L("Milestone 3 · push_swap", "Milestone 3 · push_swap");
		nm[3] = L("Milestone 4 · Python", "Milestone 4 · Python");
		nm[4] = L("Milestone 5", "Milestone 5");
		nm[5] = L("Milestone 6", "Milestone 6");
		nm[6] = L("Milestone 7 · Treenity ou Agent Smith", "Milestone 7 · Treenity or Agent Smith");
		nm[7] = L("Milestone 8 · ft_resume et ft_transcendence", "Milestone 8 · ft_resume and ft_transcendence");
		nm[8] = L("Fin du Common Core", "End of the Common Core");
		for (n = 0; n < 9 && n < max; n++)
		{
			snprintf(e[n].date, sizeof(e[n].date), "%s", g_jdef[n]);
			snprintf(e[n].nom, sizeof(e[n].nom), "%s", nm[n]);
		}
	}
	while (f && n < max && fgets(l, sizeof(l), f))
	{
		l[strcspn(l, "\r\n")] = '\0';
		b = strchr(l, '|');
		if (!b || b - l != 10)
			continue ;
		*b = '\0';
		if (!strcmp(l, "2027-01-27") && !strncmp(b + 1, "Milestone 2 ", 12))
			snprintf(l, sizeof(l), "2027-01-21");
		snprintf(e[n].date, sizeof(e[n].date), "%s", l);
		snprintf(e[n].nom, sizeof(e[n].nom), "%s", b + 1);
		n++;
	}
	if (f)
		fclose(f);
	for (int i = 0; i < n; i++)
		e[i].jours = jours_avant(e[i].date);
	return (n);
}

void	tdf_echeances_ecrire(t_ech *e, int n)
{
	char	p[700];
	FILE	*f;
	int		i;

	snprintf(p, sizeof(p), "%s/echeances.txt", g_savedir ? g_savedir : ".");
	f = fopen(p, "w");
	if (!f)
		return ;
	for (i = 0; i < n; i++)
		fprintf(f, "%s|%s\n", e[i].date, e[i].nom);
	fclose(f);
}

static void	draw_echeances(int x, int y)
{
	t_ech		e[12];
	char		tmp[200];
	struct tm	*tm;
	time_t		now;
	int			n;
	int			i;
	int			k;

	n = tdf_echeances(e, 12);
	now = time(NULL);
	tm = localtime(&now);
	k = 0;
	for (i = 0; i < n && k < 2; i++)
	{
		if (e[i].jours < 0)
			continue ;
		if (k == 1 && tm && tm->tm_wday == 5)
			break ;
		snprintf(tmp, sizeof(tmp), L("%s : J-%ld (%.2s/%.2s)", "%s: D-%ld (%.2s/%.2s)"), e[i].nom, e[i].jours,
			e[i].date + 8, e[i].date + 5);
		text_at(x, y + k++, e[i].jours <= 7 ? rgb(255, 110, 110) : (e[i].jours <= 21 ? rgb(255, 200, 80) : theme()->text), tmp);
	}
	if (k < 2 && tm && tm->tm_wday == 5)
		text_at(x, y + k, rgb(255, 200, 80), L("Vendredi : inscriptions aux exams vers 18h42 sur l'intra.",
				"Friday: exam sign-ups around 6:42 pm on the intra."));
}

static void	page_resume(int x, int y, int maxy)
{
	char	tmp[200];
	int		yy;

	yy = draw_progress(x, y);
	draw_activity(x + g_w / 2, y);
	snprintf(tmp, sizeof(tmp), L("Plus longue série : %d j · lancements suivis : %d", "Longest streak: %d d · tracked runs: %d"),
		g_sd.best, g_sd.nratio);
	text_at(x + g_w / 2, y + 9, theme()->text, tmp);
	draw_echeances(x + g_w / 2, y + 10);
	spark(x, yy + 2, g_w - 4, -1, L("TES DERNIERS LANCEMENTS (tous modules)", "YOUR LATEST RUNS (all modules)"));
	weak(x, yy + 7, maxy, -1, 8);
}

static void	page_libft(int x, int y, int maxy)
{
	static const int	part[4] = {0, 23, 34, 43};
	static const char	*pn[3] = {"Partie 1 · libc", "Partie 2 · ajouts", "Partie 3 · listes"};
	char				tmp[400];
	size_t				n;
	int					p;
	int					i;
	int					c;
	int					yy;

	title(x, y++, L("FONCTIONS VALIDÉES (au moins une fois)", "FUNCTIONS CLEARED (at least once)"));
	for (p = 0; p < 3; p++)
	{
		for (c = 0, i = part[p]; i < part[p + 1]; i++)
			c += g_save.cleared[i] == '1';
		line_bar(x, y++, pn[p], c, part[p + 1] - part[p]);
	}
	line_bar(x, y++, L("Boss battus", "Bosses beaten"), g_save.boss[0] + g_save.boss[1] + g_save.boss[2], 3);
	line_bar(x, y++, L("Entraînement", "Training"), ones(g_save.exo), NEXO);
	y++;
	title(x, y++, L("PAS ENCORE VALIDÉES", "NOT CLEARED YET"));
	n = 0;
	tmp[0] = '\0';
	for (i = 0; i < NFN; i++)
		if (g_save.cleared[i] != '1' && n < sizeof(tmp) - 20)
			n += snprintf(tmp + n, sizeof(tmp) - n, "%sft_%s", n ? ", " : "", g_lf[i]);
	yy = text_wrap(x, y, y + 4, g_w / 2 - 4, n ? orange() : vert(), n ? tmp : L("Toutes ! Bravo.", "All of them! Well done."));
	y = (yy > y ? yy : y + 1) + 1;
	spark(x + g_w / 2, 4, g_w / 2 - 4, 0, L("TES LANCEMENTS LIBFT", "YOUR LIBFT RUNS"));
	weak(x, y, maxy, 0, 8);
}

static void	page_printf(int x, int y, int maxy)
{
	static const char	*conv[9] = {"%c", "%s", "%p", "%d", "%i", "%u", "%x", "%X", "%%"};
	static const char	*flags[6] = {"-", "0", "largeur", ".", "#", "+ et espace"};
	char				v[300];
	char				tmp[200];
	int					i;

	title(x, y++, L("CONVERSIONS (chaînes brisées)", "CONVERSIONS (chains broken)"));
	save_key("printf.chains", v, sizeof(v));
	for (i = 0; i < 9; i++)
	{
		if (i == 0 || i == 5)
			at(x, y++);
		fg(v[i] == '1' ? vert() : theme()->dim);
		outf("%s %s   ", v[i] == '1' ? "✓" : "·", conv[i]);
	}
	save_key("printf.big", v, sizeof(v));
	text_at(x, y++, atoi(v) ? vert() : theme()->dim, atoi(v) ? L("✓ ft_printf vaincu", "✓ ft_printf beaten") : L("· ft_printf pas encore vaincu", "· ft_printf not beaten yet"));
	y++;
	title(x, y++, L("DLC · FLAGS", "DLC · FLAGS"));
	save_key("printf.dlc", v, sizeof(v));
	for (i = 0; i < 6; i++)
	{
		if (i == 0 || i == 4)
			at(x, y++);
		fg(v[i] == '1' ? vert() : theme()->dim);
		outf("%s %s   ", v[i] == '1' ? "✓" : "·", flags[i]);
	}
	save_key("printf.exo", v, sizeof(v));
	line_bar(x, y++, L("Entraînement", "Training"), ones(v), 16);
	save_key("printf.runs", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Lancements printf : %s", "printf runs: %s"), v[0] ? v : "0");
	text_at(x, y++, theme()->text, tmp);
	spark(x + g_w / 2, 4, g_w / 2 - 4, 1, L("TES LANCEMENTS PRINTF", "YOUR PRINTF RUNS"));
	weak(x, y + 1, maxy, 1, 8);
}

static int	bank_level(const char *name)
{
	FILE		*f;
	char		path[900];
	const char	*r;
	int			lv;

	r = getenv("TDF_RACINE");
	if (!r)
		return (0);
	snprintf(path, sizeof(path), "%s/banque/exam/%s/meta", r, name);
	f = fopen(path, "r");
	if (!f)
		return (0);
	lv = 0;
	while (fscanf(f, " niveau=%d", &lv) != 1 && fgetc(f) != EOF)
		;
	fclose(f);
	return (lv);
}

static void	bank_counts(int *tot)
{
	DIR				*d;
	struct dirent	*e;
	char			path[900];
	const char		*r;
	int				lv;

	memset(tot, 0, sizeof(int) * 5);
	r = getenv("TDF_RACINE");
	if (!r)
		return ;
	snprintf(path, sizeof(path), "%s/banque/exam", r);
	d = opendir(path);
	while (d && (e = readdir(d)))
	{
		if (e->d_name[0] == '.')
			continue ;
		lv = bank_level(e->d_name);
		if (lv >= 1 && lv <= 4)
			tot[lv]++;
	}
	if (d)
		closedir(d);
}

static void	page_exam(int x, int y, int maxy)
{
	char	v[2600];
	char	tmp[200];
	char	*tok;
	int		tot[5];
	int		got[5];
	int		lv;
	long	bt;

	title(x, y++, L("EXAM EN C", "C EXAM"));
	save_key("exam.runs", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Exams passés : %d", "Exams taken: %d"), atoi(v));
	text_at(x, y++, theme()->text, tmp);
	save_key("exam.passed", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Exams validés (100/100) : %d", "Exams passed (100/100): %d"), atoi(v));
	text_at(x, y++, atoi(v) ? vert() : theme()->text, tmp);
	save_key("exam.best", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Meilleure note : %d/100", "Best score: %d/100"), atoi(v));
	text_at(x, y++, theme()->text, tmp);
	save_key("exam.besttime", v, sizeof(v));
	bt = atol(v);
	if (bt > 0)
		snprintf(tmp, sizeof(tmp), L("Meilleur temps validé : %ld h %02ld min", "Best passing time: %ld h %02ld min"), bt / 3600, bt / 60 % 60);
	else
		snprintf(tmp, sizeof(tmp), "%s", L("Meilleur temps validé : -", "Best passing time: -"));
	text_at(x, y++, theme()->text, tmp);
	save_key("exam.cheats", v, sizeof(v));
	snprintf(tmp, sizeof(tmp), L("Cheats utilisés : %d", "Cheats used: %d"), atoi(v));
	text_at(x, y++, theme()->dim, tmp);
	y++;
	title(x, y++, L("EXERCICES RÉUSSIS AU MOINS UNE FOIS", "EXERCISES SOLVED AT LEAST ONCE"));
	bank_counts(tot);
	memset(got, 0, sizeof(got));
	save_key("exam.done", v, sizeof(v));
	for (tok = strtok(v, ","); tok; tok = strtok(NULL, ","))
	{
		lv = bank_level(tok);
		if (lv >= 1 && lv <= 4)
			got[lv]++;
	}
	for (lv = 1; lv <= 4; lv++)
	{
		snprintf(tmp, sizeof(tmp), L("Niveau %d", "Level %d"), lv);
		line_bar(x, y++, tmp, got[lv], tot[lv]);
	}
	spark(x + g_w / 2, 4, g_w / 2 - 4, 2, L("TES PASSAGES (corrections et exams)", "YOUR ATTEMPTS (gradings and exams)"));
	weak(x, y + 1, maxy, 2, 8);
}

static t_rgb	coul_mod(int m)
{
	static const int	c[5][3] = {{90, 200, 255}, {230, 120, 255}, {255, 215, 0}, {120, 230, 150}, {255, 140, 200}};

	if (m < 0 || m > 4)
		m = 0;
	return (rgb(c[m][0], c[m][1], c[m][2]));
}

static const char	*nom_mod(int m)
{
	static const char	*n[5] = {"Libft", "ft_printf", "Exam", "get_next_line", "push_swap"};

	if (m < 0 || m > 4)
		m = 0;
	return (n[m]);
}

static void	colonnes(int x, int y, int h, int n, int bw, const double *v, const t_rgb *c)
{
	static const char	*b[9] = {" ", "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
	int					k;
	int					r;
	int					q;
	int					j;

	for (k = 0; k < n; k++)
	{
		for (r = 0; r < h; r++)
		{
			q = (int)(v[k] * h * 8 + 0.5) - r * 8;
			if (r == 0 && q < 1 && v[k] > 0)
				q = 1;
			q = q < 0 ? 0 : q > 8 ? 8 : q;
			at(x + k * bw, y + h - 1 - r);
			for (j = 0; j < bw; j++)
			{
				if (!q && h >= 4 && (r == h / 2 || r == h - 1))
				{
					fg(mix(theme()->bg, theme()->dim, 0.55));
					out("┈");
				}
				else
				{
					fg(mix(c[k], rgb(255, 255, 255), 0.35 * r / (h > 1 ? h - 1 : 1)));
					out(b[q]);
				}
			}
		}
	}
	at(x, y + h);
	fg(theme()->dim);
	for (k = 0; k < n * bw; k++)
		out("▔");
}

static long	xp_a(int i)
{
	long	lim;
	long	v;
	int		k;

	lim = i + 1 < g_sd.nratio ? g_sd.rt[i + 1] : 0;
	v = -1;
	for (k = 0; k < g_sd.nx; k++)
		if (!lim || g_sd.xt[k] < lim)
			v = g_sd.xv[k];
	if (!lim && g_save.xp > v)
		v = g_save.xp;
	return (v);
}

typedef struct s_pt
{
	double	v;
	double	raw;
	double	attendu;
	t_rgb	c;
	long	t0;
	int		n;
	int		mod;
}	t_pt;

static int	g_cset;
static int	g_caxe;
static int	g_cfoc;
static int	g_csel;
static int	g_cpt = -1;

static const int	g_cjeu[3][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {8, 9, -1, -1}};

static int	c_nb(int set)
{
	int	n;

	n = 0;
	while (n < 4 && g_cjeu[set][n] >= 0)
		n++;
	return (n);
}

static const char	*c_titre(int ch)
{
	if (ch == 0)
		return (L("RÉUSSITE (tous projets)", "SUCCESS (all projects)"));
	if (ch == 1)
		return (L("NIVEAU ET XP", "LEVEL AND XP"));
	if (ch == 2)
		return (L("ACTIVITÉ", "ACTIVITY"));
	if (ch == 3)
		return (L("EXERCICES RÉUSSIS CUMULÉS", "EXERCISES PASSED, CUMULATED"));
	if (ch == 4)
		return (L("RÉUSSITE · Libft", "SUCCESS · Libft"));
	if (ch == 5)
		return (L("RÉUSSITE · ft_printf", "SUCCESS · ft_printf"));
	if (ch == 6)
		return (L("RÉUSSITE · get_next_line", "SUCCESS · get_next_line"));
	if (ch == 7)
		return (L("ÉCHECS RELEVÉS", "FAILURES FOUND"));
	if (ch == 8)
		return (L("AVANCE SUR L'ÉCHÉANCE", "PACE AGAINST THE DEADLINE"));
	return (L("DURÉE DES TENTATIVES", "ATTEMPT DURATION"));
}

static int	c_pourcent(int ch)
{
	return (ch == 0 || (ch >= 4 && ch <= 6) || ch == 8);
}

static void	c_echeance(long *debut, long *fin, int *jalon)
{
	t_ech	e[12];
	int		n;
	int		i;
	int		k;

	for (k = 0, i = 0; i < g_sd.nratio; i++)
		if (g_sd.rmod[i] == 0 && g_sd.ratio[i] >= 0.999f)
			k = 1;
	*jalon = k ? 2 : 1;
	*debut = g_sd.first;
	*fin = 0;
	n = tdf_echeances(e, 12);
	for (i = 0; i < n; i++)
		if (!strncmp(e[i].nom, k ? "Milestone 2" : "Milestone 1", 11))
			*fin = (long)time(NULL) + e[i].jours * 86400;
}

static int	c_points(int ch, t_pt *p, int max)
{
	long	cle;
	long	der;
	long	xpm;
	long	debut;
	long	fin;
	double	val;
	double	best[5];
	int		jalon;
	int		cum;
	int		axe;
	int		n;
	int		i;
	int		m;

	n = 0;
	der = 0;
	xpm = -1;
	cum = 0;
	memset(best, 0, sizeof(best));
	c_echeance(&debut, &fin, &jalon);
	axe = ch == 2 && g_caxe == 0 ? 1 : g_caxe;
	for (i = 0; i < g_sd.nratio; i++)
	{
		m = g_sd.rmod[i];
		if (ch >= 4 && ch <= 6 && m != (ch == 4 ? 0 : ch == 5 ? 1 : 3))
			continue ;
		if ((ch == 9 && g_sd.dur[i] <= 0) || (ch == 8 && (jalon == 1 ? m != 0 : (m != 1 && m != 3))))
			continue ;
		if (ch == 1)
		{
			xpm = xp_a(i) > xpm ? xp_a(i) : xpm;
			val = (double)xpm;
		}
		else if (ch == 2)
			val = 1;
		else if (ch == 3)
		{
			cum += m == 2 ? g_sd.rok[i] : 0;
			val = cum;
		}
		else if (ch == 7)
			val = g_sd.kfail[i];
		else if (ch == 8)
		{
			best[m] = g_sd.ratio[i] > best[m] ? g_sd.ratio[i] : best[m];
			val = jalon == 1 ? best[0] : (best[1] + best[3]) / 2;
		}
		else if (ch == 9)
			val = g_sd.dur[i];
		else
			val = g_sd.ratio[i];
		cle = axe == 0 ? i : axe == 1 ? g_sd.day[i] : (g_sd.day[i] + 3) / 7;
		if (!n || cle != der)
		{
			if (n == max)
			{
				memmove(p, p + 1, sizeof(t_pt) * (max - 1));
				n--;
			}
			memset(&p[n], 0, sizeof(t_pt));
			p[n].t0 = g_sd.rt[i];
			n++;
			der = cle;
		}
		p[n - 1].mod = p[n - 1].n && p[n - 1].mod != m ? -1 : m;
		p[n - 1].n++;
		if (ch == 1 || ch == 3 || ch == 8)
			p[n - 1].raw = val;
		else
			p[n - 1].raw += val;
		if (ch == 8 && fin > debut)
		{
			p[n - 1].attendu = (double)(g_sd.rt[i] - debut) / (fin - debut);
			p[n - 1].attendu = p[n - 1].attendu < 0 ? 0 : p[n - 1].attendu > 1 ? 1 : p[n - 1].attendu;
		}
	}
	for (i = 0; i < n; i++)
		if (ch == 0 || (ch >= 4 && ch <= 6) || ch == 9)
			p[i].raw /= p[i].n;
	return (n);
}

static void	c_couleurs(int ch, t_pt *p, int n)
{
	double	mx;
	double	lo;
	int		i;

	mx = 0;
	lo = -1;
	for (i = 0; i < n; i++)
	{
		mx = p[i].raw > mx ? p[i].raw : mx;
		lo = lo < 0 || p[i].raw < lo ? p[i].raw : lo;
	}
	for (i = 0; i < n; i++)
	{
		if (c_pourcent(ch))
			p[i].v = p[i].raw;
		else if (ch == 1)
			p[i].v = mx > lo ? 0.12 + 0.88 * (p[i].raw - lo) / (mx - lo) : 1;
		else
			p[i].v = mx > 0 ? p[i].raw / mx : 0;
		if (ch == 0 || (ch >= 4 && ch <= 6))
			p[i].c = p[i].mod < 0 ? theme()->accent : coul_mod(p[i].mod);
		else if (ch == 1)
			p[i].c = theme()->accent2;
		else if (ch == 2)
			p[i].c = theme()->accent;
		else if (ch == 3)
			p[i].c = rgb(255, 215, 0);
		else if (ch == 7)
			p[i].c = rgb(255, 120, 90);
		else if (ch == 8)
			p[i].c = p[i].raw + 0.001 >= p[i].attendu ? rgb(80, 230, 140) : rgb(255, 165, 70);
		else
			p[i].c = rgb(120, 200, 255);
	}
}

static void	c_date(const t_pt *p, char *out, size_t n)
{
	time_t		t;
	struct tm	*tm;

	t = (time_t)p->t0;
	tm = localtime(&t);
	if (!tm)
		snprintf(out, n, "?");
	else if (g_caxe == 0)
		snprintf(out, n, "%02d/%02d %02dh%02d", tm->tm_mday, tm->tm_mon + 1, tm->tm_hour, tm->tm_min);
	else if (g_caxe == 1)
		snprintf(out, n, "%02d/%02d", tm->tm_mday, tm->tm_mon + 1);
	else
		snprintf(out, n, L("sem. du %02d/%02d", "week of %02d/%02d"), tm->tm_mday, tm->tm_mon + 1);
}

static void	c_detail(int ch, const t_pt *p, char *out, size_t n)
{
	char	d[40];
	int		k;

	c_date(p, d, sizeof(d));
	k = snprintf(out, n, "%s · ", d);
	if (c_pourcent(ch) && ch != 8)
		snprintf(out + k, n - k, L("%s · %d %% réussi · %d tentative(s)", "%s · %d %% passed · %d attempt(s)"),
			p->mod < 0 ? L("plusieurs projets", "several projects") : nom_mod(p->mod), (int)(p->raw * 100 + 0.5), p->n);
	else if (ch == 1)
		snprintf(out + k, n - k, L("%ld XP · niveau %d", "%ld XP · level %d"), (long)p->raw, level_of((long)p->raw));
	else if (ch == 2)
		snprintf(out + k, n - k, L("%d tentative(s)", "%d attempt(s)"), p->n);
	else if (ch == 3)
		snprintf(out + k, n - k, L("%d exercice(s) réussi(s) au total", "%d exercise(s) passed in total"), (int)p->raw);
	else if (ch == 7)
		snprintf(out + k, n - k, L("%d échec(s) relevé(s) sur %d tentative(s)", "%d failure(s) found over %d attempt(s)"), (int)p->raw, p->n);
	else if (ch == 8)
		snprintf(out + k, n - k, L("%d %% fait · %d %% du temps écoulé · %s", "%d %% done · %d %% of the time gone · %s"),
			(int)(p->raw * 100 + 0.5), (int)(p->attendu * 100 + 0.5),
			p->raw + 0.001 >= p->attendu ? L("en avance", "ahead") : L("en retard", "behind"));
	else
		snprintf(out + k, n - k, L("%d s en moyenne · %d tentative(s)", "%d s on average · %d attempt(s)"), (int)(p->raw + 0.5), p->n);
}

static void	c_dessiner(int ch, int x, int y, int w, int h, int choisie)
{
	t_pt	p[SVUE];
	double	v[SVUE];
	t_rgb	c[SVUE];
	char	tmp[200];
	double	mx;
	int		n;
	int		bw;
	int		i;

	n = c_points(ch, p, w - 6 < SVUE ? w - 6 : SVUE);
	text_at(x, y, choisie ? theme()->accent2 : mix(theme()->accent2, theme()->dim, 0.35), c_titre(ch));
	if (choisie && g_cfoc)
		text_at(x + ulen(c_titre(ch)) + 1, y, rgb(255, 215, 0), "◆");
	if (!n)
	{
		text_wrap(x, y + 2, y + h, w, theme()->dim, ch == 9 ? L("Enregistrée à partir de la 3.6.0 : lance un test.", "Recorded from 3.6.0 on: run a test.")
			: L("Pas encore de données : lance des tests.", "No data yet: run some tests."));
		return ;
	}
	c_couleurs(ch, p, n);
	for (mx = 0, i = 0; i < n; i++)
		mx = p[i].raw > mx ? p[i].raw : mx;
	if (c_pourcent(ch))
		snprintf(tmp, sizeof(tmp), "100%%");
	else
		snprintf(tmp, sizeof(tmp), "%ld", (long)(mx + 0.5));
	text_at(x + 4 - ulen(tmp) < x ? x : x + 4 - ulen(tmp), y + 1, theme()->dim, tmp);
	text_at(x + 3, y + h, theme()->dim, "0");
	if (choisie && g_cfoc && (g_cpt < 0 || g_cpt >= n))
		g_cpt = n - 1;
	for (i = 0; i < n; i++)
	{
		v[i] = p[i].v;
		c[i] = choisie && g_cfoc && i == g_cpt ? rgb(255, 255, 255) : p[i].c;
	}
	bw = (w - 6) / n > 1 ? (w - 6) / n : 1;
	bw = bw > 4 ? 4 : bw;
	colonnes(x + 5, y + 1, h, n, bw, v, c);
	if (choisie && g_cfoc)
	{
		text_at(x + 5 + g_cpt * bw, y + h + 2, rgb(255, 215, 0), "▲");
		c_detail(ch, &p[g_cpt], tmp, sizeof(tmp));
		text_clip(x, y + h + 3, theme()->text, tmp, w);
	}
	else
	{
		c_date(&p[0], tmp, sizeof(tmp));
		text_at(x + 5, y + h + 2, theme()->dim, tmp);
		if (n > 1 && n * bw > ulen(tmp) * 2 + 2)
		{
			c_date(&p[n - 1], tmp, sizeof(tmp));
			text_at(x + 5 + n * bw - ulen(tmp), y + h + 2, theme()->dim, tmp);
		}
	}
}

static void	page_courbes(int x, int y, int maxy)
{
	static const char	*axes[3][2] = {{"par tentative", "per attempt"}, {"par jour", "per day"}, {"par semaine", "per week"}};
	char				tmp[300];
	int					nb;
	int					cw;
	int					ch;
	int					i;

	nb = c_nb(g_cset);
	if (g_csel >= nb)
		g_csel = 0;
	snprintf(tmp, sizeof(tmp), L("COURBES %d/3 · %s (t pour changer) · %s", "CHARTS %d/3 · %s (t to change) · %s"), g_cset + 1,
		L(axes[g_caxe][0], axes[g_caxe][1]), g_cfoc ? L("◀ ▶ point · ▲ ▼ courbe · Échap : sortir", "◀ ▶ point · ▲ ▼ chart · Esc: leave")
		: L("▲ ▼ autres courbes · Entrée : explorer", "▲ ▼ other charts · Enter: explore"));
	text_clip(x, y, theme()->dim, tmp, g_w);
	cw = g_w / 2 - 3;
	ch = (maxy - y - 2 - 10) / 2;
	ch = ch < 3 ? 3 : ch > 9 ? 9 : ch;
	for (i = 0; i < nb; i++)
		c_dessiner(g_cjeu[g_cset][i], x + (i % 2) * (cw + 5), y + 2 + (i / 2) * (ch + 5), cw, ch, i == g_csel);
}

static int	courbes_touche(int k)
{
	int	nb;

	nb = c_nb(g_cset);
	if (k == 't' || k == 'T')
	{
		g_caxe = (g_caxe + 1) % 3;
		g_cpt = -1;
		return (1);
	}
	if (!g_cfoc && (k == 1000 || k == 1001))
	{
		g_cset = (g_cset + (k == 1001 ? 1 : 2)) % 3;
		g_csel = 0;
		return (1);
	}
	if (!g_cfoc && (k == '\r' || k == '\n'))
	{
		g_cfoc = 1;
		g_cpt = -1;
		return (1);
	}
	if (!g_cfoc)
		return (0);
	if (k == 27)
		g_cfoc = 0;
	else if (k == 1000 || k == 1001)
	{
		g_csel = (g_csel + (k == 1001 ? 1 : nb - 1)) % nb;
		g_cpt = -1;
	}
	else if (k == 1003 && g_cpt > 0)
		g_cpt--;
	else if (k == 1002)
		g_cpt++;
	else
		return (0);
	return (1);
}

static int	comp_fonctions(const char *liste)
{
	char	nom[24];
	int		n;
	int		i;
	int		k;

	n = 0;
	while (*liste)
	{
		k = (int)strcspn(liste, " ");
		snprintf(nom, sizeof(nom), "%.*s", k, liste);
		for (i = 0; i < NFN; i++)
			if (!strcmp(g_lf[i], nom) && g_save.cleared[i] == '1')
				n++;
		liste += k;
		while (*liste == ' ')
			liste++;
	}
	return (n);
}

static int	comp_mots(const char *liste)
{
	int	n;

	n = *liste ? 1 : 0;
	while (*liste)
		if (*liste++ == ' ')
			n++;
	return (n);
}

static int	comp_rendu(void)
{
	char	p[700];
	char	l[1400];
	char	*f[8];
	char	*c;
	FILE	*fp;
	int		n;
	int		k;
	int		ok[3];

	memset(ok, 0, sizeof(ok));
	snprintf(p, sizeof(p), "%s/preuves.txt", g_savedir);
	fp = fopen(p, "r");
	while (fp && fgets(l, sizeof(l), fp))
	{
		n = 0;
		f[n++] = l;
		while (n < 8 && (c = strchr(f[n - 1], '\t')))
		{
			*c = '\0';
			f[n++] = c + 1;
		}
		k = !strcmp(f[0], "libft") ? 0 : !strcmp(f[0], "printf") ? 1 : !strcmp(f[0], "gnl") ? 2 : -1;
		if (k >= 0 && n >= 7)
			ok[k] = f[5][0] == '1' && f[6][0] == '1';
	}
	if (fp)
		fclose(fp);
	return (ok[0] + ok[1] + ok[2]);
}

static void	page_competences(int x, int y, int maxy)
{
	static const char	*fns[7] = {
		"isalpha isdigit isalnum isascii isprint toupper tolower",
		"strlen strlcpy strlcat strchr strrchr strncmp strnstr substr strjoin strtrim strmapi striteri",
		"memset bzero memcpy memmove memchr memcmp",
		"calloc strdup substr strjoin strtrim split itoa strmapi lstnew lstmap",
		"atoi itoa",
		"putchar_fd putstr_fd putendl_fd putnbr_fd",
		"lstnew lstadd_front lstsize lstlast lstadd_back lstdelone lstclear lstiter lstmap",
	};
	const char			*nom[10];
	const char			*quoi[10];
	char				v[300];
	int					i;

	nom[0] = L("Caractères", "Characters");
	quoi[0] = L("tester et convertir un caractère (is*, toupper, tolower)", "test and convert a character (is*, toupper, tolower)");
	nom[1] = L("Chaînes", "Strings");
	quoi[1] = L("parcourir, copier, chercher et découper des chaînes", "walk, copy, search and cut strings");
	nom[2] = L("Mémoire", "Memory");
	quoi[2] = L("manipuler des octets bruts, chevauchement compris", "handle raw bytes, overlap included");
	nom[3] = L("Allocation", "Allocation");
	quoi[3] = L("malloc, tailles exactes, libérer en cas d'échec", "malloc, exact sizes, free on failure");
	nom[4] = L("Conversions", "Conversions");
	quoi[4] = L("nombres et texte dans les deux sens (atoi, itoa)", "numbers and text both ways (atoi, itoa)");
	nom[5] = L("Descripteurs", "File descriptors");
	quoi[5] = L("écrire sur un fd avec write (put*_fd)", "write to an fd with write (put*_fd)");
	nom[6] = L("Listes chaînées", "Linked lists");
	quoi[6] = L("créer, parcourir et libérer des maillons", "create, walk and free nodes");
	nom[7] = L("Fonctions variadiques", "Variadic functions");
	quoi[7] = L("va_list et les conversions de ft_printf", "va_list and the ft_printf conversions");
	nom[8] = L("Lecture et buffers", "Reading and buffers");
	quoi[8] = L("read, variable statique, BUFFER_SIZE (get_next_line)", "read, static variable, BUFFER_SIZE (get_next_line)");
	nom[9] = L("Rendu et Makefile", "Submission and Makefile");
	quoi[9] = L("rendu conforme et norminette propre, par projet", "clean submission and norminette, per project");
	title(x, y++, L("COMPÉTENCES", "SKILLS"));
	text_at(x, y++, theme()->dim, L("Ce que tes tests réussis montrent, compétence par compétence.", "What your passed tests show, skill by skill."));
	y++;
	for (i = 0; i < 10 && y + 1 < maxy; i++)
	{
		if (i < 7)
			line_bar(x, y, nom[i], comp_fonctions(fns[i]), comp_mots(fns[i]));
		else if (i == 7)
		{
			save_key("printf.chains", v, sizeof(v));
			line_bar(x, y, nom[i], ones(v), 9);
		}
		else if (i == 8)
			line_bar(x, y, nom[i], tdf_stats_valide("gnl"), 1);
		else
			line_bar(x, y, nom[i], comp_rendu(), 3);
		text_clip(x + 42, y, theme()->dim, quoi[i], g_w - 44);
		y += 2;
	}
}

static int	g_hsel;
static int	g_htop;

static int	echecs_de(int x, int y, int maxy, int w, long t, int mod)
{
	static const char	*mods[5] = {"libft", "printf", "exam", "gnl", "push_swap"};
	FILE				*f;
	char				path[620];
	char				l[200];
	char				m[12];
	char				nom[40];
	char				kind[16];
	char				tmp[120];
	long				tt;
	int					col;
	int					n;

	stats_path(path, sizeof(path));
	f = fopen(path, "r");
	n = 0;
	col = 0;
	while (f && fgets(l, sizeof(l), f))
	{
		if (sscanf(l, "K %ld %11s %39s %15s", &tt, m, nom, kind) != 4 || tt != t || strcmp(m, mods[mod < 0 || mod > 4 ? 0 : mod]))
			continue ;
		if (y >= maxy)
		{
			n++;
			continue ;
		}
		snprintf(tmp, sizeof(tmp), "✗ %s (%s)", nom, kind);
		text_clip(x + col * (w / 2), y, orange(), tmp, w / 2 - 1);
		col = w >= 44 ? !col : 0;
		if (!col)
			y++;
		n++;
	}
	if (f)
		fclose(f);
	return (n);
}

static void	page_histo(int x, int y, int maxy)
{
	char	tmp[200];
	char	d[40];
	time_t	tt;
	int		n;
	int		h;
	int		i;
	int		r;
	int		p;
	int		xd;
	int		wd;

	n = g_sd.nratio < SVUE ? g_sd.nratio : SVUE;
	snprintf(tmp, sizeof(tmp), L("HISTORIQUE · tes %d dernières tentatives", "HISTORY · your last %d attempts"), n);
	title(x, y++, tmp);
	y = text_wrap(x, y, y + 2, g_w - 2, rgb(255, 190, 70), L("⚠ Seules les 50 dernières tentatives sont gardées : au-delà, les plus anciennes sont supprimées.", "⚠ Only the last 50 attempts are kept: beyond that, the oldest ones are deleted.")) + 1;
	if (!n)
	{
		text_at(x, y, theme()->dim, L("Rien pour l'instant : lance des tests.", "Nothing yet: run some tests."));
		return ;
	}
	if (g_hsel >= n)
		g_hsel = n - 1;
	if (g_hsel < 0)
		g_hsel = 0;
	h = maxy - y;
	if (h < 3)
		h = 3;
	if (g_hsel < g_htop)
		g_htop = g_hsel;
	if (g_hsel >= g_htop + h)
		g_htop = g_hsel - h + 1;
	for (r = g_htop; r < n && r < g_htop + h; r++)
	{
		i = g_sd.nratio - 1 - r;
		tt = (time_t)g_sd.rt[i];
		strftime(d, sizeof(d), "%d/%m %H:%M", localtime(&tt));
		at(x, y + r - g_htop);
		if (r == g_hsel)
			bgc(mix(theme()->bg, theme()->accent, 0.22));
		fg(r == g_hsel ? theme()->text : theme()->dim);
		outf(" %s %s  ", r == g_hsel ? "▶" : " ", d);
		fg(coul_mod(g_sd.rmod[i]));
		outf("%-13s", nom_mod(g_sd.rmod[i]));
		fg(g_sd.ratio[i] >= 0.999f ? vert() : orange());
		outf("%3d/%-3d ", g_sd.rok[i], g_sd.rtot[i]);
		bgc(theme()->bg);
	}
	if (g_htop > 0)
		text_at(x + 36, y, theme()->dim, "▲");
	if (g_htop + h < n)
		text_at(x + 36, y + h - 1, theme()->dim, "▼");
	i = g_sd.nratio - 1 - g_hsel;
	xd = x + 40;
	wd = g_w - 42;
	tt = (time_t)g_sd.rt[i];
	strftime(d, sizeof(d), "%d/%m/%Y %H:%M", localtime(&tt));
	snprintf(tmp, sizeof(tmp), L("TENTATIVE %d SUR %d", "ATTEMPT %d OF %d"), n - g_hsel, n);
	title(xd, y, tmp);
	text_at(xd, y + 1, theme()->dim, d);
	text_at(xd, y + 2, coul_mod(g_sd.rmod[i]), nom_mod(g_sd.rmod[i]));
	snprintf(tmp, sizeof(tmp), L("Score : %d/%d · %d %%", "Score: %d/%d · %d %%"), g_sd.rok[i], g_sd.rtot[i], (int)(g_sd.ratio[i] * 100 + 0.5f));
	text_at(xd, y + 4, theme()->text, tmp);
	bar(xd, y + 5, wd < 40 ? wd : 40, g_sd.ratio[i], g_sd.ratio[i] >= 0.999f ? vert() : orange(), g_sd.ratio[i] >= 0.999f ? vert() : rgb(255, 215, 0));
	for (p = i - 1; p >= 0 && g_sd.rmod[p] != g_sd.rmod[i]; p--)
		;
	if (p < 0)
		snprintf(tmp, sizeof(tmp), "%s", L("Première tentative gardée pour ce projet.", "First attempt kept for this project."));
	else if (g_sd.rok[i] == g_sd.rok[p])
		snprintf(tmp, sizeof(tmp), "%s", L("Même score que la tentative d'avant.", "Same score as the attempt before."));
	else
		snprintf(tmp, sizeof(tmp), L("%+d par rapport à la tentative d'avant.", "%+d compared to the attempt before."), g_sd.rok[i] - g_sd.rok[p]);
	text_at(xd, y + 6, p >= 0 && g_sd.rok[i] < g_sd.rok[p] ? orange() : vert(), tmp);
	title(xd, y + 8, L("CE QUI A ÉCHOUÉ", "WHAT FAILED"));
	if (g_sd.rok[i] >= g_sd.rtot[i])
		text_at(xd, y + 9, vert(), L("Rien : tout est passé.", "Nothing: everything passed."));
	else if (!echecs_de(xd, y + 9, maxy, wd, g_sd.rt[i], g_sd.rmod[i]))
		text_at(xd, y + 9, theme()->dim, L("Détail pas enregistré pour cette tentative.", "No detail recorded for this attempt."));
}

static void	page_gnl(int x, int y, int maxy)
{
	char	tmp[200];
	char	d[40];
	char	b[64];
	char	p[700];
	FILE	*f;
	time_t	tt;
	int		i;
	int		n;
	int		der;
	int		best;
	int		nok;

	title(x, y++, L("GET_NEXT_LINE · LE PUITS", "GET_NEXT_LINE · THE WELL"));
	for (n = 0, der = -1, best = -1, i = 0; i < g_sd.nratio; i++)
	{
		if (g_sd.rmod[i] != 3)
			continue ;
		n++;
		der = i;
		if (best < 0 || g_sd.ratio[i] > g_sd.ratio[best])
			best = i;
	}
	snprintf(tmp, sizeof(tmp), L("Passages gardés : %d", "Runs kept: %d"), n);
	text_at(x, y++, theme()->text, tmp);
	if (der >= 0)
	{
		tt = (time_t)g_sd.rt[der];
		strftime(d, sizeof(d), "%d/%m/%Y %H:%M", localtime(&tt));
		snprintf(tmp, sizeof(tmp), L("Dernier passage : %d/%d · %s", "Last run: %d/%d · %s"), g_sd.rok[der], g_sd.rtot[der], d);
		text_clip(x, y++, g_sd.ratio[der] >= 0.999f ? vert() : orange(), tmp, g_w / 2 - 2);
		snprintf(tmp, sizeof(tmp), L("Meilleur passage : %d/%d", "Best run: %d/%d"), g_sd.rok[best], g_sd.rtot[best]);
		text_at(x, y++, theme()->text, tmp);
	}
	else
		text_at(x, y++, theme()->dim, L("Pas encore de passage : teste ton get_next_line depuis « Tester mon projet ».",
				"No run yet: test your get_next_line from Test my project."));
	text_at(x, y++, tdf_stats_valide("gnl") ? vert() : theme()->dim, tdf_stats_valide("gnl")
		? L("✓ validé au moins une fois sans échec", "✓ passed at least once without failure")
		: L("· pas encore validé sans échec", "· not passed without failure yet"));
	y++;
	snprintf(p, sizeof(p), "%s/puits.txt", g_savedir);
	b[0] = '\0';
	f = fopen(p, "r");
	if (f && fgets(b, sizeof(b), f))
		b[strcspn(b, "\r\n")] = '\0';
	if (f)
		fclose(f);
	if (b[0])
	{
		for (nok = 0, i = 0; b[i]; i++)
			nok += b[i] == 'O';
		snprintf(tmp, sizeof(tmp), L("LE DERNIER PUITS · %d anneaux sur 22", "THE LAST WELL · %d rings out of 22"), nok);
		title(x, y++, tmp);
		at(x, y++);
		for (i = 0; b[i] && i < 22; i++)
		{
			fg(b[i] == 'O' ? rgb(118, 222, 238) : rgb(220, 70, 60));
			out("● ");
		}
		text_at(x, y++, theme()->dim, L("bleu : le test passe · rouge : il échoue", "blue: the test passes · red: it fails"));
		y++;
	}
	spark(x + g_w / 2, 4, g_w / 2 - 4, 3, L("TES PASSAGES GET_NEXT_LINE", "YOUR GET_NEXT_LINE RUNS"));
	weak(x, y, maxy, 3, 8);
}

static void	page_push_swap(int x, int y, int maxy)
{
	char	tmp[200];
	char	d[40];
	char	l[300];
	char	p[700];
	FILE	*f;
	time_t	tt;
	int		i;
	int		n;
	int		der;
	int		best;
	int		vu;
	int		v[10];

	title(x, y++, L("PUSH_SWAP · BÊTA", "PUSH_SWAP · BETA"));
	for (n = 0, der = -1, best = -1, i = 0; i < g_sd.nratio; i++)
	{
		if (g_sd.rmod[i] != 4)
			continue ;
		n++;
		der = i;
		if (best < 0 || g_sd.ratio[i] > g_sd.ratio[best])
			best = i;
	}
	snprintf(tmp, sizeof(tmp), L("Passages gardés : %d", "Runs kept: %d"), n);
	text_at(x, y++, theme()->text, tmp);
	if (der >= 0)
	{
		tt = (time_t)g_sd.rt[der];
		strftime(d, sizeof(d), "%d/%m/%Y %H:%M", localtime(&tt));
		snprintf(tmp, sizeof(tmp), L("Dernier passage : %d/%d · %s", "Last run: %d/%d · %s"), g_sd.rok[der], g_sd.rtot[der], d);
		text_clip(x, y++, g_sd.ratio[der] >= 0.999f ? vert() : orange(), tmp, g_w / 2 - 2);
		snprintf(tmp, sizeof(tmp), L("Meilleur passage : %d/%d", "Best run: %d/%d"), g_sd.rok[best], g_sd.rtot[best]);
		text_at(x, y++, theme()->text, tmp);
	}
	else
		text_at(x, y++, theme()->dim, L("Pas encore de passage : teste ton push_swap depuis « Tester mon projet ».",
				"No run yet: test your push_swap from Test my project."));
	text_at(x, y++, tdf_stats_valide("push_swap") ? vert() : theme()->dim, tdf_stats_valide("push_swap")
		? L("✓ validé au moins une fois sans échec", "✓ passed at least once without failure")
		: L("· pas encore validé sans échec", "· not passed without failure yet"));
	y++;
	snprintf(p, sizeof(p), "%s/derniere/push_swap.res", g_savedir);
	f = fopen(p, "r");
	vu = 0;
	while (f && fgets(l, sizeof(l), f))
	{
		if (sscanf(l, "B\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) != 9)
			continue ;
		if (!vu++)
			title(x, y++, L("TES COUPS AU DERNIER PASSAGE", "YOUR MOVES IN THE LAST RUN"));
		snprintf(tmp, sizeof(tmp), L("%d nombres : pire %d · moyenne %d", "%d numbers: worst %d · average %d"), v[0], v[3], v[2]);
		text_at(x, y++, v[3] < v[6] ? vert() : orange(), tmp);
		snprintf(tmp, sizeof(tmp), "%s", v[3] < v[8] ? L("  palier excellent", "  excellent level") : v[3] < v[7]
			? L("  palier bien", "  good level") : v[3] < v[6] ? L("  palier passe", "  pass level") : L("  sous le palier du sujet", "  below the subject level"));
		text_at(x, y++, theme()->dim, tmp);
	}
	if (f)
		fclose(f);
	if (vu)
		y++;
	spark(x + g_w / 2, 4, g_w / 2 - 4, 4, L("TES PASSAGES PUSH_SWAP", "YOUR PUSH_SWAP RUNS"));
	weak(x, y, maxy, 4, 8);
}

typedef struct s_det
{
	char	nom[64];
	char	cle[40];
	int		etat;
	t_sitem	*it;
}	t_det;

static t_det	g_det[200];
static int		g_ndet;
static int		g_dfocus;
static int		g_dsel;
static int		g_dtop;

static t_sitem	*det_item(const char *mod, const char *cle)
{
	int	i;

	for (i = 0; i < g_sd.nit; i++)
		if (!strcmp(g_sd.it[i].mod, mod) && !strcmp(g_sd.it[i].name, cle))
			return (&g_sd.it[i]);
	return (NULL);
}

static void	det_ajout(const char *mod, const char *nom, const char *cle, int etat)
{
	int	i;

	for (i = 0; i < g_ndet; i++)
		if (!strcmp(g_det[i].cle, cle))
			return ;
	if (g_ndet >= 200)
		return ;
	snprintf(g_det[g_ndet].nom, sizeof(g_det[0].nom), "%s", nom);
	snprintf(g_det[g_ndet].cle, sizeof(g_det[0].cle), "%s", cle);
	g_det[g_ndet].etat = etat;
	g_det[g_ndet].it = det_item(mod, cle);
	g_ndet++;
}

static void	det_cle(const char *nom, char *cle, size_t n)
{
	size_t	i;

	for (i = 0; nom[i] && i + 1 < n; i++)
		cle[i] = (nom[i] == ' ' || nom[i] == '\t') ? '_' : nom[i];
	cle[i] = '\0';
}

static void	det_charger(int mod)
{
	static const char	*mods[5] = {"libft", "printf", "exam", "gnl", "push_swap"};
	char				v[2600];
	char				l[1200];
	char				cle[40];
	char				nom[64];
	char				p[700];
	char				*c;
	char				*tok;
	FILE				*f;
	int					i;

	g_ndet = 0;
	if (mod == 0)
		for (i = 0; i < NFN; i++)
		{
			snprintf(nom, sizeof(nom), "ft_%s", g_lf[i]);
			det_ajout("libft", nom, g_lf[i], g_save.cleared[i] == '1');
		}
	if (mod == 3 || mod == 4)
	{
		snprintf(p, sizeof(p), "%s/derniere/%s.res", g_savedir, mod == 3 ? "gnl" : "push_swap");
		f = fopen(p, "r");
		while (f && fgets(l, sizeof(l), f))
		{
			l[strcspn(l, "\r\n")] = '\0';
			if (strncmp(l, "L\t", 2) || !(c = strchr(l + 2, '\t')))
				continue ;
			*c++ = '\0';
			tok = strchr(c, '\t');
			if (tok)
				*tok = '\0';
			det_cle(c, cle, sizeof(cle));
			det_ajout(mods[mod], c, cle, !strcmp(l + 2, "OK") || !strcmp(l + 2, "NOTE") || !strcmp(l + 2, "INFO"));
		}
		if (f)
			fclose(f);
	}
	if (mod == 2)
	{
		save_key("exam.done", v, sizeof(v));
		for (tok = strtok(v, ","); tok; tok = strtok(NULL, ","))
			det_ajout("exam", tok, tok, 1);
	}
	for (i = 0; i < g_sd.nit; i++)
		if (!strcmp(g_sd.it[i].mod, mods[mod]) && strcmp(g_sd.it[i].name, "niveau"))
		{
			snprintf(nom, sizeof(nom), "%s", g_sd.it[i].name);
			for (c = nom; (mod == 3 || mod == 4) && *c; c++)
				if (*c == '_')
					*c = ' ';
			det_ajout(mods[mod], nom, g_sd.it[i].name, -1);
		}
}

static void	page_details(int x, int y, int maxy, int mod)
{
	static const char	*titres[5] = {"LIBFT", "FT_PRINTF", "EXAM", "GET_NEXT_LINE", "PUSH_SWAP"};
	char				tmp[200];
	char				d[40];
	t_det				*e;
	time_t				tt;
	int					h;
	int					i;
	int					k;
	int					xd;
	int					yd;

	det_charger(mod);
	snprintf(tmp, sizeof(tmp), L("DÉTAILS · %s · %d élément(s)", "DETAILS · %s · %d item(s)"), titres[mod], g_ndet);
	title(x, y++, tmp);
	y++;
	if (!g_ndet)
	{
		text_at(x, y, theme()->dim, L("Rien à détailler pour l'instant : lance des tests.", "Nothing to detail yet: run some tests."));
		return ;
	}
	if (g_dsel >= g_ndet)
		g_dsel = g_ndet - 1;
	h = maxy - y;
	if (h < 3)
		h = 3;
	if (g_dsel < g_dtop)
		g_dtop = g_dsel;
	if (g_dsel >= g_dtop + h)
		g_dtop = g_dsel - h + 1;
	for (i = g_dtop; i < g_ndet && i < g_dtop + h; i++)
	{
		e = &g_det[i];
		at(x, y + i - g_dtop);
		if (i == g_dsel)
			bgc(mix(theme()->bg, theme()->accent, 0.22));
		fg(e->etat == 1 ? vert() : e->etat == 0 ? orange() : theme()->dim);
		outf(" %s %s ", i == g_dsel ? "▶" : " ", e->etat == 1 ? "✓" : e->etat == 0 ? "✗" : "·");
		bgc(theme()->bg);
		text_clip(x + 6, y + i - g_dtop, i == g_dsel ? theme()->accent2 : theme()->text, e->nom, 30);
		if (e->it)
		{
			snprintf(tmp, sizeof(tmp), L("%d échec(s)", "%d failure(s)"), e->it->fails);
			text_at(x + 38, y + i - g_dtop, e->it->fails > 2 ? orange() : theme()->dim, tmp);
		}
	}
	e = &g_det[g_dsel];
	xd = x + g_w / 2 + 4;
	yd = y;
	text_clip(xd, yd++, theme()->accent2, e->nom, g_w / 2 - 6);
	yd++;
	if (mod == 0)
		text_at(xd, yd++, e->etat == 1 ? vert() : orange(), e->etat == 1
			? L("✓ validée au moins une fois", "✓ cleared at least once")
			: L("✗ pas encore validée", "✗ not cleared yet"));
	else if ((mod == 3 || mod == 4) && e->etat >= 0)
		text_at(xd, yd++, e->etat == 1 ? vert() : orange(), e->etat == 1
			? L("✓ passe au dernier test", "✓ passes in the last test")
			: L("✗ échoue au dernier test", "✗ fails in the last test"));
	else if (mod == 2 && e->etat == 1)
		text_at(xd, yd++, vert(), L("✓ réussi au moins une fois", "✓ passed at least once"));
	if (!e->it)
	{
		text_at(xd, yd++, theme()->dim, L("Aucun échec enregistré dans tes 50 dernières tentatives.",
				"No failure recorded in your last 50 attempts."));
		return ;
	}
	snprintf(tmp, sizeof(tmp), L("Échecs : %d dans tes 50 dernières tentatives", "Failures: %d in your last 50 attempts"), e->it->fails);
	text_at(xd, yd++, orange(), tmp);
	tt = (time_t)e->it->last;
	strftime(d, sizeof(d), "%d/%m/%Y %H:%M", localtime(&tt));
	ago(e->it->last, tmp, sizeof(tmp));
	snprintf(tmp + strlen(tmp), sizeof(tmp) - strlen(tmp), " · %s", d);
	text_at(xd, yd++, theme()->text, L("Dernier échec :", "Last failure:"));
	text_at(xd + 2, yd++, theme()->dim, tmp);
	yd++;
	text_at(xd, yd++, theme()->text, L("Par type d'échec :", "By kind of failure:"));
	for (k = 0; k < e->it->nk; k++)
	{
		snprintf(tmp, sizeof(tmp), "  %-10s %d", e->it->kind[k], e->it->kn[k]);
		text_at(xd, yd++, theme()->dim, tmp);
	}
	if (mod == 0 && e->etat != 1)
		text_at(xd, yd + 1, rgb(255, 215, 0), L("Première validation : +20 ◈ et +40 XP", "First clear: +20 ◈ and +40 XP"));
}

static int	page_det(int page)
{
	if (page == 2)
		return (0);
	if (page == 3)
		return (1);
	if (page == 4)
		return (3);
	if (page == 5)
		return (2);
	if (page == 8)
		return (4);
	return (-1);
}

static int	onglet_new(int i)
{
	return ((i == 4 && tdf_nouveau("3.2")) || ((i == 1 || i == 7) && tdf_nouveau("3.6")) || (i == 8 && tdf_nouveau("3.9")));
}

static int	onglets_large(const char **noms, int marge, int cap)
{
	int	i;
	int	n;
	int	l;

	for (n = 0, i = 0; i < 9; i++)
	{
		l = ulen(noms[i]);
		n += (cap && l > cap ? cap : l) + marge + (onglet_new(i) ? 5 : 0);
	}
	return (n);
}

static void	onglet_nom(const char *s, int cap)
{
	char	b[64];
	size_t	i;
	int		cols;

	for (cols = 0, i = 0; s[i] && i < sizeof(b) - 1; i++)
	{
		if (((unsigned char)s[i] & 0xC0) != 0x80 && cap && cols++ == cap)
			break ;
		b[i] = s[i];
	}
	b[i] = '\0';
	out(b);
}

void	tdf_screen_stats(void)
{
	static const int	ordre[9] = {0, 1, 2, 3, 4, 8, 5, 6, 7};
	static int			page;
	const char			*noms[9];
	int					x;
	int					i;
	int					j;
	int					k;
	int					pos;
	int					large;
	int					sep;
	int					cap;
	int					place;

	noms[0] = L("Résumé", "Summary");
	noms[1] = L("Courbes", "Charts");
	noms[2] = "Libft";
	noms[3] = "ft_printf";
	noms[4] = "get_next_line";
	noms[5] = "Exam";
	noms[6] = L("Historique", "History");
	noms[7] = L("Compétences", "Skills");
	noms[8] = "push_swap";
	save_write();
	stats_load();
	g_hsel = 0;
	g_htop = 0;
	g_dfocus = 0;
	cls();
	while (1)
	{
		g_w = term_cols() - 8;
		if (g_w > 140)
			g_w = 140;
		if (g_w < 80)
			g_w = 80;
		x = (term_cols() - g_w) / 2;
		if (x < 0)
			x = 0;
		bgc(theme()->bg);
		frame();
		noms[4] = "get_next_line";
		noms[3] = "ft_printf";
		noms[8] = "push_swap";
		place = term_cols() - x - 1;
		large = onglets_large(noms, 4, 0);
		sep = large <= place ? 2 : large - 9 <= place ? 1 : 0;
		cap = 0;
		if (!sep)
		{
			noms[4] = "gnl";
			noms[3] = "printf";
			if (onglets_large(noms, 2, 0) > place)
				noms[8] = "ps";
			if (onglets_large(noms, 2, 0) > place)
				for (sep = -1, cap = 12; cap > 3 && onglets_large(noms, 1, cap) > place; cap--)
					;
		}
		at(sep < 0 ? (term_cols() - onglets_large(noms, 1, cap)) / 2 : x, 1);
		for (j = 0; j < 9; j++)
		{
			i = ordre[j];
			if (i == page)
			{
				bgc(mix(theme()->bg, theme()->accent, 0.3));
				fg(theme()->accent2);
			}
			else
				fg(theme()->dim);
			if (sep < 0)
				onglet_nom(noms[i], cap);
			else
				outf(" %s ", noms[i]);
			bgc(theme()->bg);
			if (onglet_new(i))
				tdf_badge_new();
			outf("%s", sep == 2 ? "  " : sep == 1 || sep < 0 ? " " : "");
		}
		if (g_dfocus && page_det(page) >= 0)
			page_details(x, 4, term_rows() - 3, page_det(page));
		else if (page == 0)
			page_resume(x, 4, term_rows() - 3);
		else if (page == 1)
			page_courbes(x, 4, term_rows() - 3);
		else if (page == 2)
			page_libft(x, 4, term_rows() - 3);
		else if (page == 3)
			page_printf(x, 4, term_rows() - 3);
		else if (page == 4)
			page_gnl(x, 4, term_rows() - 3);
		else if (page == 5)
			page_exam(x, 4, term_rows() - 3);
		else if (page == 7)
			page_competences(x, 4, term_rows() - 3);
		else if (page == 8)
			page_push_swap(x, 4, term_rows() - 3);
		else
			page_histo(x, 4, term_rows() - 3);
		if (page == 6)
			foot_line(x, L("▲ ▼ choisir une tentative   ◀ ▶ changer de page   Échap : retour", "▲ ▼ pick an attempt   ◀ ▶ change page   Esc: back"));
		else if (page_det(page) >= 0 && g_dfocus)
			foot_line(x, L("▲ ▼ choisir   ◀ ▶ changer de page   Échap : retour au résumé", "▲ ▼ pick   ◀ ▶ change page   Esc: back to the summary"));
		else if (page_det(page) >= 0)
		{
			foot_line(x, L("▼ voir les détails   ◀ ▶ changer de page   Échap : retour", "▼ see the details   ◀ ▶ change page   Esc: back"));
			if (tdf_nouveau("3.2"))
			{
				at(x + ulen(L("▼ voir les détails   ◀ ▶ changer de page   Échap : retour", "▼ see the details   ◀ ▶ change page   Esc: back")) + 2, term_rows() - 1);
				tdf_badge_new();
			}
		}
		else if (page == 1 && g_cfoc)
			foot_line(x, L("◀ ▶ choisir un point   ▲ ▼ choisir une courbe   t : axe   Échap : sortir", "◀ ▶ pick a point   ▲ ▼ pick a chart   t: axis   Esc: leave"));
		else
			foot_line(x, L("◀ ▶ changer de page   Échap : retour", "◀ ▶ change page   Esc: back"));
		flush();
		k = key_dir(key_read(200));
		if (page == 1 && courbes_touche(k))
		{
			cls();
			continue ;
		}
		if (page != 1)
			g_cfoc = 0;
		if (page_det(page) >= 0 && g_dfocus && (k == 1000 || k == 1001 || k == 27))
		{
			if (k == 27 || (k == 1000 && g_dsel == 0))
				g_dfocus = 0;
			else if (k == 1000)
				g_dsel--;
			else
				g_dsel++;
			cls();
			continue ;
		}
		if (page_det(page) >= 0 && !g_dfocus && k == 1001)
		{
			g_dfocus = 1;
			g_dsel = 0;
			g_dtop = 0;
			cls();
			continue ;
		}
		for (pos = 0; pos < 9 && ordre[pos] != page; pos++)
			;
		if (k == 1002 || k == 1003)
			g_dfocus = 0;
		if (k == 1003)
			page = ordre[(pos + 8) % 9];
		else if (k == 1002)
			page = ordre[(pos + 1) % 9];
		else if (k == 1000 && page == 6)
			g_hsel--;
		else if (k == 1001 && page == 6)
			g_hsel++;
		else if (k >= '1' && k <= '9')
			page = ordre[k - '1'];
		else if (key_quit(k) || k == 127 || k == 8 || k == '\r' || k == '\n')
			break ;
		if (k > 0)
			cls();
	}
	cls();
}

#endif
