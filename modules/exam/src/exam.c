#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <termios.h>
#include "fous.h"

#define XMAXEXO 160
#define XMAXTEST 64
#define XMAXARG 24
#define XOUT 262144
#define XTMO 5
#define XLEVELS 4
#define XPOINTS 25

typedef struct s_xexo
{
	char	name[48];
	int		level;
	int		prog;
	char	files[6][64];
	int		nfiles;
	char	allowed[32][32];
	int		nallowed;
}	t_xexo;

typedef struct s_xcfg
{
	int	mode;
	int	chrono;
	int	wait;
	int	trace;
	int	lang;
	int	real;
	int	level;
	int	serie;
	int	diff;
}	t_xcfg;

typedef struct s_xstate
{
	int		active;
	int		mode;
	int		level;
	int		exo;
	long	start;
	long	limit;
	int		points;
	int		fails;
	int		tfails;
	int		cheats;
	long	lastfail;
	int		solved;
	int		wait;
	int		trace;
	int		lang;
}	t_xstate;

typedef struct s_xsave
{
	int		runs;
	int		best;
	int		passed;
	long	besttime;
	int		cheats;
	long	lastreward;
	char	done[2400];
	char	code[600];
	char	bdone[2400];
}	t_xsave;

static t_xexo	g_bank[XMAXEXO];
static int		g_nbank;
static t_xcfg	g_cfg = {0, 1, 0, 2, 0, 0, 1, 4, 0};

static void	sujet_chemin(char *dst, size_t n, int lang)
{
	char	dir[4096];

	snprintf(dir, sizeof(dir), "%s", dst);
	snprintf(dst, n, "%s/sujet.%s.txt", dir, langue_code(lang));
	if (access(dst, R_OK) != 0)
		snprintf(dst, n, "%s/sujet.%s.txt", dir, lang == 0 ? "fr" : "en");
}
static t_xstate	g_st;
static t_xsave	g_xs;
static char		g_root[900];
static char		g_bankdir[1000];
static char		g_work[1000];
static char		g_build[1100];
static char		g_home[900];
static int		g_color;

void	bell(void)
{
}

void	toast(const char *title, const char *msg, t_rgb c)
{
	(void)c;
	printf("  %s · %s\n", title, msg);
}

void	game_reset(void)
{
	memset(&g_xs, 0, sizeof(g_xs));
}

void	game_hold(int restore)
{
	static t_xsave	keep;

	if (restore)
		g_xs = keep;
	else
		keep = g_xs;
}

void	game_kv(const char *k, const char *v)
{
	if (!strcmp(k, "runs"))
		g_xs.runs = atoi(v);
	else if (!strcmp(k, "best"))
		g_xs.best = atoi(v);
	else if (!strcmp(k, "passed"))
		g_xs.passed = atoi(v);
	else if (!strcmp(k, "besttime"))
		g_xs.besttime = atol(v);
	else if (!strcmp(k, "cheats"))
		g_xs.cheats = atoi(v);
	else if (!strcmp(k, "lastreward"))
		g_xs.lastreward = atol(v);
	else if (!strcmp(k, "done"))
		snprintf(g_xs.done, sizeof(g_xs.done), "%s", v);
	else if (!strcmp(k, "code"))
		snprintf(g_xs.code, sizeof(g_xs.code), "%s", v);
	else if (!strcmp(k, "bdone"))
		snprintf(g_xs.bdone, sizeof(g_xs.bdone), "%s", v);
}

void	game_text(char *b, size_t n)
{
	snprintf(b, n, "exam.runs=%d\nexam.best=%d\nexam.passed=%d\nexam.besttime=%ld\nexam.cheats=%d\n"
		"exam.lastreward=%ld\nexam.done=%s\nexam.code=%s\nexam.bdone=%s\n", g_xs.runs, g_xs.best, g_xs.passed, g_xs.besttime,
		g_xs.cheats, g_xs.lastreward, g_xs.done, g_xs.code, g_xs.bdone);
}

static const char	*col(const char *code)
{
	return (g_color ? code : "");
}

#define C_R col("\033[0m")
#define C_B col("\033[1m")
#define C_D col("\033[2m")
#define C_OK col("\033[1;32m")
#define C_KO col("\033[1;31m")
#define C_WN col("\033[1;33m")
#define C_AC col("\033[1;36m")

static const char	*level_color(int level)
{
	static const char	*c[5] = {"", "\033[1;32m", "\033[1;33m", "\033[38;5;208m", "\033[1;31m"};

	return (col(c[level < 1 || level > 4 ? 0 : level]));
}

static void	die(const char *msg)
{
	fprintf(stderr, "exam : %s\n", msg);
	exit(1);
}

static int	sh(const char *fmt, ...)
{
	char	cmd[8000];
	va_list	ap;
	int		r;

	va_start(ap, fmt);
	vsnprintf(cmd, sizeof(cmd), fmt, ap);
	va_end(ap);
	r = system(cmd);
	if (r == -1 || !WIFEXITED(r))
		return (-1);
	return (WEXITSTATUS(r));
}

static const char	*q(const char *s)
{
	static char	buf[6][2400];
	static int	k;
	char		*b;
	size_t		n;

	b = buf[k++ % 6];
	n = 0;
	b[n++] = '\'';
	for (; *s && n < sizeof(buf[0]) - 8; s++)
	{
		if (*s == '\'')
		{
			memcpy(b + n, "'\\''", 4);
			n += 4;
		}
		else
			b[n++] = *s;
	}
	b[n++] = '\'';
	b[n] = '\0';
	return (b);
}

static char	*slurp(const char *path, size_t *len)
{
	FILE	*f;
	char	*b;
	long	n;

	f = fopen(path, "rb");
	if (!f)
		return (NULL);
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	b = malloc(n + 1);
	if (!b || fread(b, 1, n, f) != (size_t)n)
	{
		free(b);
		fclose(f);
		return (NULL);
	}
	fclose(f);
	b[n] = '\0';
	if (len)
		*len = n;
	return (b);
}

static void	split_words(const char *v, char dst[][64], int *n, int max, size_t width)
{
	char	tmp[600];
	char	*tok;

	snprintf(tmp, sizeof(tmp), "%s", v);
	for (tok = strtok(tmp, " \t,"); tok && *n < max; tok = strtok(NULL, " \t,"))
		snprintf(dst[(*n)++], width, "%s", tok);
}

static int	exo_cmp(const void *a, const void *b)
{
	const t_xexo	*x = a;
	const t_xexo	*y = b;

	if (x->level != y->level)
		return (x->level - y->level);
	return (strcmp(x->name, y->name));
}

static int	exo_lire(const char *dir, const char *nom, t_xexo *x)
{
	FILE	*f;
	char	path[1200];
	char	line[700];
	char	words[32][64];
	int		n;
	int		i;

	snprintf(path, sizeof(path), "%s/%s/meta", dir, nom);
	f = fopen(path, "r");
	if (!f)
		return (0);
	memset(x, 0, sizeof(*x));
	snprintf(x->name, sizeof(x->name), "%s", nom);
	while (fgets(line, sizeof(line), f))
	{
		line[strcspn(line, "\r\n")] = '\0';
		if (!strncmp(line, "niveau=", 7))
			x->level = atoi(line + 7);
		else if (!strncmp(line, "type=", 5))
			x->prog = !strcmp(line + 5, "programme");
		else if (!strncmp(line, "fichiers=", 9))
			split_words(line + 9, x->files, &x->nfiles, 6, 64);
		else if (!strncmp(line, "autorise=", 9))
		{
			n = 0;
			split_words(line + 9, words, &n, 32, 64);
			for (i = 0; i < n && x->nallowed < 32; i++)
				snprintf(x->allowed[x->nallowed++], 32, "%s", words[i]);
		}
	}
	fclose(f);
	return (x->level >= 1 && x->level <= XLEVELS && x->nfiles > 0);
}

static void	bank_load(void)
{
	DIR				*d;
	struct dirent	*e;

	d = opendir(g_bankdir);
	if (!d)
		die(L("banque d'exercices introuvable", "exercise bank not found"));
	while ((e = readdir(d)) && g_nbank < XMAXEXO)
	{
		if (e->d_name[0] == '.')
			continue ;
		if (exo_lire(g_bankdir, e->d_name, &g_bank[g_nbank]))
			g_nbank++;
	}
	closedir(d);
	qsort(g_bank, g_nbank, sizeof(t_xexo), exo_cmp);
	if (!g_nbank)
		die(L("la banque d'exercices est vide", "the exercise bank is empty"));
}

static void	cfg_path(char *b, size_t n)
{
	snprintf(b, n, "%s/exam.cfg", g_home);
}

static void	cfg_load(void)
{
	FILE	*f;
	char	path[1000];
	char	k[40];
	int		v;

	cfg_path(path, sizeof(path));
	f = fopen(path, "r");
	if (!f)
		return ;
	while (fscanf(f, "%39[a-z]=%d\n", k, &v) == 2)
	{
		if (!strcmp(k, "mode") && v >= 0 && v <= 2)
			g_cfg.mode = v;
		else if (!strcmp(k, "serie") && v >= 1 && v <= 5)
			g_cfg.serie = v;
		else if (!strcmp(k, "difficulte") && v >= 0 && v <= XLEVELS)
			g_cfg.diff = v;
		else if (!strcmp(k, "chrono"))
			g_cfg.chrono = v != 0;
		else if (!strcmp(k, "attente"))
			g_cfg.wait = v != 0;
		else if (!strcmp(k, "trace") && v >= 0 && v <= 2)
			g_cfg.trace = v;
		else if (!strcmp(k, "langue") && v >= 0 && v < NLANG)
			g_cfg.lang = v;
		else if (!strcmp(k, "reel"))
			g_cfg.real = v != 0;
		else if (!strcmp(k, "niveau") && v >= 1 && v <= XLEVELS)
			g_cfg.level = v;
	}
	fclose(f);
}

static void	cfg_save(void)
{
	FILE	*f;
	char	path[1000];

	cfg_path(path, sizeof(path));
	f = fopen(path, "w");
	if (!f)
		return ;
	fprintf(f, "mode=%d\nchrono=%d\nattente=%d\ntrace=%d\nlangue=%d\nreel=%d\nniveau=%d\nserie=%d\ndifficulte=%d\n",
		g_cfg.mode, g_cfg.chrono, g_cfg.wait, g_cfg.trace, g_cfg.lang, g_cfg.real, g_cfg.level, g_cfg.serie,
		g_cfg.diff);
	fclose(f);
}

static void	state_path(char *b, size_t n)
{
	snprintf(b, n, "%s/etat", g_work);
}

static void	state_save(void)
{
	FILE	*f;
	char	path[1200];

	state_path(path, sizeof(path));
	if (!g_st.active)
	{
		unlink(path);
		return ;
	}
	f = fopen(path, "w");
	if (!f)
		return ;
	fprintf(f, "%d %d %d %s %ld %ld %d %d %d %d %ld %d %d %d %d\n", g_st.active, g_st.mode, g_st.level,
		g_bank[g_st.exo].name, g_st.start, g_st.limit, g_st.points, g_st.fails, g_st.tfails, g_st.cheats,
		g_st.lastfail, g_st.solved, g_st.wait, g_st.trace, g_st.lang);
	fclose(f);
}

static int	exo_find(const char *name)
{
	int	i;

	for (i = 0; i < g_nbank; i++)
		if (!strcmp(g_bank[i].name, name))
			return (i);
	return (-1);
}

static int	state_load(void)
{
	FILE	*f;
	char	path[1200];
	char	name[48];
	int		ok;

	state_path(path, sizeof(path));
	f = fopen(path, "r");
	if (!f)
		return (0);
	ok = fscanf(f, "%d %d %d %47s %ld %ld %d %d %d %d %ld %d %d %d %d", &g_st.active, &g_st.mode, &g_st.level,
			name, &g_st.start, &g_st.limit, &g_st.points, &g_st.fails, &g_st.tfails, &g_st.cheats,
			&g_st.lastfail, &g_st.solved, &g_st.wait, &g_st.trace, &g_st.lang) == 15;
	fclose(f);
	g_st.exo = ok ? exo_find(name) : -1;
	if (!ok || g_st.exo < 0 || !g_st.active)
	{
		memset(&g_st, 0, sizeof(g_st));
		return (0);
	}
	return (1);
}

static int	done_has(const char *name)
{
	const char	*p;
	size_t		n;

	n = strlen(name);
	for (p = g_xs.done; (p = strstr(p, name)); p += n)
		if ((p == g_xs.done || p[-1] == ',') && (p[n] == ',' || p[n] == '\0'))
			return (1);
	return (0);
}

static void	done_add(const char *name)
{
	size_t	n;

	if (done_has(name))
		return ;
	n = strlen(g_xs.done);
	if (n + strlen(name) + 2 < sizeof(g_xs.done))
		snprintf(g_xs.done + n, sizeof(g_xs.done) - n, "%s%s", n ? "," : "", name);
}

static int	pick(int level, int avoid)
{
	int	cand[XMAXEXO];
	int	fresh[XMAXEXO];
	int	n;
	int	nf;
	int	i;

	n = 0;
	nf = 0;
	for (i = 0; i < g_nbank; i++)
	{
		if (g_bank[i].level != level || i == avoid)
			continue ;
		cand[n++] = i;
		if (!done_has(g_bank[i].name))
			fresh[nf++] = i;
	}
	if (nf && rand() % 4)
		return (fresh[rand() % nf]);
	if (n)
		return (cand[rand() % n]);
	return (avoid);
}

static char	g_xchoix[XMAXEXO];
static int	g_nxchoix;

static void	choix_path(char *b, size_t n)
{
	snprintf(b, n, "%s/exam_choix.txt", g_home);
}

static void	choix_load(void)
{
	FILE	*f;
	char	path[1000];
	char	nom[64];
	int		i;

	memset(g_xchoix, 0, sizeof(g_xchoix));
	g_nxchoix = 0;
	choix_path(path, sizeof(path));
	f = fopen(path, "r");
	if (!f)
		return ;
	while (fscanf(f, "%63s", nom) == 1)
	{
		i = exo_find(nom);
		if (i >= 0 && !g_xchoix[i])
		{
			g_xchoix[i] = 1;
			g_nxchoix++;
		}
	}
	fclose(f);
}

static void	choix_save(void)
{
	FILE	*f;
	char	path[1000];
	int		i;

	choix_path(path, sizeof(path));
	if (!g_nxchoix)
	{
		unlink(path);
		return ;
	}
	f = fopen(path, "w");
	if (!f)
		return ;
	for (i = 0; i < g_nbank; i++)
		if (g_xchoix[i])
			fprintf(f, "%s\n", g_bank[i].name);
	fclose(f);
}

static int	choix_suivant(int cur)
{
	int	i;
	int	k;

	for (k = 1; k <= g_nbank; k++)
	{
		i = ((cur < 0 ? -1 : cur) + k) % g_nbank;
		if (g_xchoix[i])
			return (i);
	}
	return (cur);
}

static int	choix_rang(int cur)
{
	int	i;
	int	r;

	r = 0;
	for (i = 0; i <= cur && i < g_nbank; i++)
		r += g_xchoix[i];
	return (r);
}

static void	install(void)
{
	t_xexo	*x;
	char	ts[40];
	time_t	now;

	x = &g_bank[g_st.exo];
	now = time(NULL);
	strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", localtime(&now));
	sh("mkdir -p %s/archive %s/rendu %s/sujet %s/traces", q(g_work), q(g_work), q(g_work), q(g_work));
	sh("cd %s && for d in rendu/*/; do [ -d \"$d\" ] && mv \"$d\" \"archive/$(basename \"$d\")_%s\"; done; "
		"rm -rf sujet/* 2>/dev/null; true", q(g_work), ts);
	sh("cd %s && mkdir -p rendu/%s sujet/%s", q(g_work), q(x->name), q(x->name));
	sh("cd %s && cp %s/sujet.*.txt %s/sujet/%s/ 2>/dev/null", q(g_bankdir), q(x->name), q(g_work), q(x->name));
}

static int	g_tty;

static void	badge(int r, int g, int b, const char *mot, const char *texte)
{
	if (g_color)
		printf("\033[48;2;%d;%d;%dm\033[38;2;24;26;38m\033[1m %s \033[0m %s%s%s", r, g, b, mot, C_D, texte, C_R);
	else
		printf("%s%s%s %s", C_B, mot, C_R, texte);
}

static void	verdict(int ok)
{
	if (g_color)
		printf("\n  \033[48;2;%s\033[38;2;24;26;38m\033[1m   %s   \033[0m\n\n", ok ? "140;230;170m" : "255;150;160m", ok ? "✔ SUCCESS" : "✘ FAILURE");
	else
	{
		printf("\n  %s╔══════════════════════════════╗%s\n", ok ? C_OK : C_KO, C_R);
		printf("  %s║           %s            ║%s\n", ok ? C_OK : C_KO, ok ? "SUCCESS" : "FAILURE", C_R);
		printf("  %s╚══════════════════════════════╝%s\n\n", ok ? C_OK : C_KO, C_R);
	}
}

static void	logo_exam(void)
{
	int	h;

	h = g_tty && g_color ? entete_examshell(0) : 0;
	if (h)
	{
		fflush(stdout);
		entete_examshell(1);
		printf("%.*s", h + 1, "\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
	}
	else
		printf("\n  %s════════════════════════ EXAMSHELL ════════════════════════%s\n", C_AC, C_R);
}

static FILE	*g_cadre_f;
static FILE	*g_cadre_vrai;
static char	*g_cadre_buf;
static size_t	g_cadre_len;
static char	*g_cadre_prec;
static int	g_cadre_sale = 1;
static int	g_cadre_cols;
static int	g_cadre_rows;
static int	g_entete_a_jour;

static int	cadre_largeur(const char *s, const char *fin)
{
	int	n;

	n = 0;
	while (s < fin)
	{
		if (*s == '\033')
		{
			s++;
			if (s < fin && *s == '[')
				s++;
			while (s < fin && !((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z')))
				s++;
			if (s < fin)
				s++;
			continue ;
		}
		if ((*s & 0xC0) != 0x80)
			n++;
		s++;
	}
	return (n);
}

static void	cadre_debut(void)
{
#ifdef __GLIBC__
	if (!g_tty || g_cadre_f)
		return ;
	fflush(stdout);
	g_cadre_f = open_memstream(&g_cadre_buf, &g_cadre_len);
	if (!g_cadre_f)
		return ;
	g_cadre_vrai = stdout;
	stdout = g_cadre_f;
#endif
}

static int	cadre_lignes(const char *s, const char **deb, const char **fin, int max)
{
	int	n;

	n = 0;
	while (n < max)
	{
		deb[n] = s;
		while (*s && *s != '\n')
			s++;
		fin[n++] = s;
		if (!*s)
			break ;
		s++;
	}
	return (n);
}

static void	cadre_fin(void)
{
	static const char	*ad[400];
	static const char	*af[400];
	static const char	*nd[400];
	static const char	*nf[400];
	struct winsize		ws;
	int					na;
	int					nn;
	int					plein;
	int					i;

	if (!g_cadre_f)
		return ;
	fclose(g_cadre_f);
	g_cadre_f = NULL;
	stdout = g_cadre_vrai;
	if (!g_cadre_buf)
		return ;
	ws.ws_col = 0;
	ws.ws_row = 0;
	ioctl(1, TIOCGWINSZ, &ws);
	nn = cadre_lignes(g_cadre_buf, nd, nf, 400);
	plein = g_cadre_sale || !g_cadre_prec || ws.ws_col != g_cadre_cols || ws.ws_row != g_cadre_rows
		|| nn >= ws.ws_row || nn >= 400;
	for (i = 0; !plein && i < nn; i++)
		if (cadre_largeur(nd[i], nf[i]) >= ws.ws_col)
			plein = 1;
	if (plein)
	{
		printf("\033[H\033[2J\033[3J");
		fwrite(g_cadre_buf, 1, g_cadre_len, stdout);
		g_entete_a_jour = 0;
	}
	else
	{
		na = cadre_lignes(g_cadre_prec, ad, af, 400);
		for (i = 0; i < nn; i++)
			if (i >= na || af[i] - ad[i] != nf[i] - nd[i] || memcmp(ad[i], nd[i], (size_t)(nf[i] - nd[i])))
			{
				printf("\033[%d;1H", i + 1);
				fwrite(nd[i], 1, (size_t)(nf[i] - nd[i]), stdout);
				printf("\033[0m\033[K");
			}
		if (na > nn)
			printf("\033[%d;1H\033[J", nn + 1);
		printf("\033[%d;%dH", nn, cadre_largeur(nd[nn - 1], nf[nn - 1]) + 1);
	}
	free(g_cadre_prec);
	g_cadre_prec = g_cadre_buf;
	g_cadre_buf = NULL;
	g_cadre_cols = ws.ws_col;
	g_cadre_rows = ws.ws_row;
	g_cadre_sale = 0;
	fflush(stdout);
}

static void	ecran(void)
{
	if (g_tty && !g_cadre_f)
	{
		printf("\033[H\033[2J\033[3J");
		g_cadre_sale = 1;
		g_entete_a_jour = 0;
	}
}

static void	pause_x(void)
{
	char	line[200];

	if (!g_tty)
		return ;
	printf(L("\n  %s[ Entrée pour continuer ]%s ", "\n  %s[ Enter to continue ]%s "), C_D, C_R);
	fflush(stdout);
	if (!fgets(line, sizeof(line), stdin))
		return ;
}

static const char	*rel(const char *p)
{
	static char	cwd[1100];
	size_t		n;

	if (!getcwd(cwd, sizeof(cwd)))
		return (p);
	n = strlen(cwd);
	if (!strncmp(p, cwd, n) && p[n] == '/')
		return (p + n + 1);
	return (p);
}

static void	show_subject_text(void)
{
	t_xexo	*x;
	char	path[1300];
	char	*txt;
	char	*p;
	char	*e;

	x = &g_bank[g_st.exo];
	snprintf(path, sizeof(path), "%s/%s", g_bankdir, x->name);
	sujet_chemin(path, sizeof(path), g_st.lang);
	txt = slurp(path, NULL);
	if (!txt)
	{
		printf(L("   (sujet introuvable)\n", "   (subject not found)\n"));
		return ;
	}
	p = txt;
	while (*p)
	{
		e = strchr(p, '\n');
		if (!e)
			e = p + strlen(p);
		printf("   %.*s\n", (int)(e - p), p);
		p = *e ? e + 1 : e;
	}
	free(txt);
}

static long	remaining(void)
{
	if (!g_st.limit)
		return (-1);
	return (g_st.start + g_st.limit - (long)time(NULL));
}

static void	fmt_time(long s, char *b, size_t n)
{
	if (s < 0)
		s = 0;
	snprintf(b, n, "%ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
}

static int	serie_niveau(int k)
{
	if (g_cfg.diff >= 1 && g_cfg.diff <= XLEVELS)
		return (g_cfg.diff);
	if (k >= g_cfg.serie)
		k = g_cfg.serie - 1;
	return (1 + k * XLEVELS / g_cfg.serie);
}

static void	entete(void)
{
	t_xexo	*x;
	char	t[32];
	int		i;

	x = &g_bank[g_st.exo];
	logo_exam();
	if (g_st.mode == 0)
	{
		printf(L("   %sExamen%s  ", "   %sExam%s  "), C_B, C_R);
		for (i = 1; i <= XLEVELS; i++)
			printf("%s%s%s ", level_color(i), i < g_st.level ? "■" : i == g_st.level ? "▣" : "□", C_R);
		printf(" %s%3d/100%s", C_B, g_st.points, C_R);
	}
	else if (g_st.mode == 2)
	{
		printf(L("   %sSérie%s  ", "   %sSeries%s  "), C_B, C_R);
		for (i = 0; i < g_cfg.serie; i++)
			printf("%s%s%s ", level_color(serie_niveau(i)), i < g_st.points ? "■" : i == g_st.points ? "▣" : "□", C_R);
		printf(L(" %s%d/%d%s · %d réussi(s)", " %s%d/%d%s · %d passed"), C_B, g_st.points + 1 > g_cfg.serie ? g_cfg.serie : g_st.points + 1,
			g_cfg.serie, C_R, g_st.solved);
	}
	else
	{
		printf(L("   %sEntraînement%s · niveau %d · %d réussi(s)", "   %sTraining%s · level %d · %d passed"), C_B, C_R, g_st.level, g_st.solved);
		if (g_nxchoix && g_st.exo >= 0 && g_xchoix[g_st.exo])
			printf(L(" · ta liste %d/%d", " · your list %d/%d"), choix_rang(g_st.exo), g_nxchoix);
	}
	if (g_st.limit)
	{
		fmt_time(remaining(), t, sizeof(t));
		printf(L("        %sreste %s%s", "        %s%s left%s"), remaining() < 1800 ? C_WN : C_D, t, C_R);
	}
	printf(L("\n   Exercice  %s%s%s · niveau %s%d%s", "\n   Exercise  %s%s%s · level %s%d%s"), C_AC, x->name, C_R, level_color(x->level), x->level, C_R);
	if (g_st.mode == 0)
		printf(L(" · %d points", " · %d points"), XPOINTS);
	if (g_st.fails)
		printf(L("   %s%d échec(s)%s", "   %s%d failure(s)%s"), C_WN, g_st.fails, C_R);
	printf("\n  %s═══════════════════════════════════════════════════════════%s\n\n", C_AC, C_R);
}

static void	commandes(void)
{
	printf("\n  ");
	badge(140, 230, 170, "grademe", L("corriger", "grade"));
	printf("   ");
	badge(150, 195, 255, "sujet", L("relire", "reread"));
	printf("   ");
	badge(250, 220, 130, "status", L("où j'en suis", "where I am"));
	printf("   ");
	badge(255, 165, 175, "finish", L("terminer", "finish"));
	printf("   ");
	badge(205, 180, 255, "help", L("aide", "help"));
	if (g_st.mode)
	{
		printf("\n\n  ");
		badge(130, 220, 230, "reroll", L("autre exercice", "another exercise"));
	}
	printf("\n\n");
}

static void	show_status(void)
{
	t_xexo	*x;
	char	t[32];
	char	p[1300];
	int		i;

	x = &g_bank[g_st.exo];
	ecran();
	entete();
	snprintf(p, sizeof(p), "%s/sujet/%s/", g_work, x->name);
	printf(L("   Sujet   %s\n", "   Subject %s\n"), rel(p));
	snprintf(p, sizeof(p), "%s/rendu/%s/", g_work, x->name);
	printf(L("   Rendu   %s", "   Work    %s"), rel(p));
	for (i = 0; i < x->nfiles; i++)
		printf("%s%s", i ? ", " : "", x->files[i]);
	printf("\n");
	fmt_time((long)time(NULL) - g_st.start, t, sizeof(t));
	printf(L("   Temps   %s écoulé\n", "   Time    %s elapsed\n"), t);
	commandes();
}

static void	show_subject(void)
{
	ecran();
	entete();
	show_subject_text();
	commandes();
}

static int	parse_tests(const char *path, char *store, char **argv[XMAXTEST], char *args[XMAXTEST][XMAXARG + 2])
{
	char	*p;
	char	*line;
	char	*tok;
	char	*w;
	char	*r;
	int		n;
	int		a;

	n = 0;
	p = store;
	(void)path;
	while (p && *p && n < XMAXTEST)
	{
		line = p;
		p = strchr(p, '\n');
		if (p)
			*p++ = '\0';
		line[strcspn(line, "\r")] = '\0';
		if (!*line)
			continue ;
		a = 1;
		tok = strcmp(line, "-") ? line : NULL;
		while (tok && a <= XMAXARG)
		{
			w = strchr(tok, '\t');
			if (w)
				*w++ = '\0';
			args[n][a] = tok;
			for (r = tok; *r; r++)
			{
				if (*r != '\\')
					*tok++ = *r;
				else if (*++r == 't')
					*tok++ = '\t';
				else if (*r == 'n')
					*tok++ = '\n';
				else if (*r == '\\')
					*tok++ = '\\';
				else if (*r != 'e')
					break ;
			}
			*tok = '\0';
			a++;
			tok = w;
		}
		args[n][a] = NULL;
		argv[n] = args[n];
		n++;
	}
	return (n);
}

static int	run_bin(const char *bin, char **argv, char *out, size_t cap, size_t *len, const char *errlog)
{
	int				fd[2];
	pid_t			pid;
	fd_set			set;
	struct timeval	tv;
	char			buf[4096];
	ssize_t			r;
	time_t			end;
	int				status;
	int				efd;

	*len = 0;
	if (pipe(fd) < 0)
		return (-1);
	pid = fork();
	if (pid < 0)
		return (-1);
	if (pid == 0)
	{
		dup2(fd[1], 1);
		close(fd[0]);
		close(fd[1]);
		efd = open(errlog ? errlog : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0600);
		if (efd >= 0)
			dup2(efd, 2);
		efd = open("/dev/null", O_RDONLY);
		if (efd >= 0)
			dup2(efd, 0);
		argv[0] = (char *)bin;
		execv(bin, argv);
		_exit(127);
	}
	close(fd[1]);
	end = time(NULL) + XTMO;
	while (1)
	{
		FD_ZERO(&set);
		FD_SET(fd[0], &set);
		tv.tv_sec = 0;
		tv.tv_usec = 200000;
		if (select(fd[0] + 1, &set, NULL, NULL, &tv) > 0)
		{
			r = read(fd[0], buf, sizeof(buf));
			if (r <= 0)
				break ;
			if (*len + r <= cap)
				memcpy(out + *len, buf, r);
			*len += r;
		}
		if (time(NULL) > end)
		{
			kill(pid, SIGKILL);
			close(fd[0]);
			waitpid(pid, &status, 0);
			return (-2);
		}
	}
	close(fd[0]);
	while (waitpid(pid, &status, WNOHANG) == 0)
	{
		if (time(NULL) > end)
		{
			kill(pid, SIGKILL);
			waitpid(pid, &status, 0);
			return (-2);
		}
		usleep(10000);
	}
	if (WIFSIGNALED(status))
		return (1000 + WTERMSIG(status));
	return (WEXITSTATUS(status));
}

static void	cat_e(FILE *f, const char *s, size_t n)
{
	size_t			i;
	unsigned char	c;

	for (i = 0; i < n && i < 3000; i++)
	{
		c = s[i];
		if (c == '\n')
			fputs("$\n", f);
		else if (c == '\t')
			fputs("^I", f);
		else if (c < 32)
			fprintf(f, "^%c", c + 64);
		else if (c == 127)
			fputs("^?", f);
		else
			fputc(c, f);
	}
	if (n > 3000)
		fprintf(f, "\n[... coupé : %lu octets en tout]\n", (unsigned long)n);
	else if (n && s[n - 1] != '\n')
		fputc('\n', f);
}

static int	sym_ok(const t_xexo *x, const char *s, const char *defined)
{
	static const char	*sys[] = {"_GLOBAL_OFFSET_TABLE_", "__stack_chk_fail", "__stack_chk_guard",
		"dyld_stub_binder", "__stack_chk_fail_local", "_DYNAMIC", NULL};
	char				pat[80];
	int					i;

	for (i = 0; sys[i]; i++)
		if (!strcmp(s, sys[i]))
			return (1);
	for (i = 0; i < x->nallowed; i++)
	{
		if (!strcmp(s, x->allowed[i]))
			return (1);
		if (!strcmp(x->allowed[i], "printf") && (!strcmp(s, "puts") || !strcmp(s, "putchar")))
			return (1);
	}
	snprintf(pat, sizeof(pat), "\n%s\n", s);
	return (strstr(defined, pat) != NULL);
}

static int	check_symbols(const t_xexo *x, char *bad, size_t nbad)
{
	FILE	*p;
	char	cmd[2600];
	char	line[400];
	char	type;
	char	sym[200];
	char	*defined;
	char	*undef;
	char	*tok;
	size_t	nd;
	size_t	nu;

	defined = calloc(1, 60000);
	undef = calloc(1, 60000);
	if (!defined || !undef)
		return (free(defined), free(undef), 0);
	nd = 1;
	nu = 0;
	defined[0] = '\n';
	snprintf(cmd, sizeof(cmd), "nm %s/u_*.o 2>/dev/null", q(g_build));
	p = popen(cmd, "r");
	while (p && fgets(line, sizeof(line), p))
	{
		if (sscanf(line, " %c %199s", &type, sym) == 2 && type == 'U')
		{
			if (nu + strlen(sym) + 2 < 60000)
				nu += sprintf(undef + nu, "%s\n", sym);
		}
		else if (sscanf(line, "%*x %c %199s", &type, sym) == 2 && nd + strlen(sym) + 2 < 60000)
			nd += sprintf(defined + nd, "%s\n", sym);
	}
	if (p)
		pclose(p);
	bad[0] = '\0';
	for (tok = strtok(undef, "\n"); tok; tok = strtok(NULL, "\n"))
	{
#ifdef __APPLE__
		if (tok[0] == '_')
			tok++;
#endif
		if (!sym_ok(x, tok, defined) && !strstr(bad, tok) && strlen(bad) + strlen(tok) + 2 < nbad)
			sprintf(bad + strlen(bad), "%s ", tok);
	}
	free(defined);
	free(undef);
	return (bad[0] == '\0');
}

static int	build(const t_xexo *x, const char *srcdir, const char *maindir, int san, char *why, size_t nwhy)
{
	char	objs[2000];
	char	errf[1300];
	char	*err;
	int		i;
	int		r;

	why[0] = '\0';
	objs[0] = '\0';
	snprintf(errf, sizeof(errf), "%s/cc.err", g_build);
	sh("rm -f %s/u_*.o %s/bin%s", q(g_build), q(g_build), san ? "_san" : "");
	for (i = 0; i < x->nfiles; i++)
	{
		if (strcmp(x->files[i] + strlen(x->files[i]) - 2, ".c"))
			continue ;
		r = sh("cd %s && cc -std=gnu17 -Wall -Wextra -Werror %s -I . -c ./%s -o %s/u_%d.o 2> %s",
				q(srcdir), san ? "-g -fsanitize=address,undefined -fno-omit-frame-pointer" : "",
				q(x->files[i]), q(g_build), i, q(errf));
		if (r != 0)
		{
			err = slurp(errf, NULL);
			snprintf(why, nwhy, "%s", err ? err : L("la compilation a échoué", "compilation failed"));
			free(err);
			return (1);
		}
		snprintf(objs + strlen(objs), sizeof(objs) - strlen(objs), " %s/u_%d.o", q(g_build), i);
	}
	if (!san && !check_symbols(x, errf, sizeof(errf)))
	{
		snprintf(why, nwhy, L("fonction(s) non autorisée(s) : %s", "forbidden function(s): %s"), errf);
		return (2);
	}
	snprintf(errf, sizeof(errf), "%s/cc.err", g_build);
	if (x->prog)
		r = sh("cc %s %s -o %s/bin%s 2> %s", san ? "-fsanitize=address,undefined" : "", objs, q(g_build),
				san ? "_san" : "", q(errf));
	else
		r = sh("cc -std=gnu17 -w %s -I %s %s/%s/main.c %s -o %s/bin%s 2> %s", san ? "-fsanitize=address,undefined" : "",
				q(srcdir), q(maindir), x->name, objs, q(g_build), san ? "_san" : "", q(errf));
	if (r != 0)
	{
		err = slurp(errf, NULL);
		snprintf(why, nwhy, "%s", err ? err : L("l'édition de liens a échoué", "linking failed"));
		free(err);
		return (1);
	}
	return (0);
}

static void	trace_write(const t_xexo *x, const char *title, char **argv, const char *exp, size_t ne,
		const char *got, size_t ng, const char *note)
{
	FILE	*f;
	char	path[1300];
	int		i;

	if (!g_st.trace)
		return ;
	snprintf(path, sizeof(path), "%s/traces/trace_%s.txt", g_work, x->name);
	f = fopen(path, "w");
	if (!f)
		return ;
	fprintf(f, "= %s · %s\n", x->name, title);
	if (argv)
	{
		fprintf(f, "\n$> ./%s", x->prog ? x->name : "test");
		for (i = 1; argv[i]; i++)
			fprintf(f, " \"%s\"", argv[i]);
		fprintf(f, " | cat -e\n");
	}
	if (note && *note)
		fprintf(f, "\n%s\n", note);
	if (exp)
	{
		for (i = 0; (size_t)i < ne && (size_t)i < ng && exp[i] == got[i]; i++)
			;
		fprintf(f, L("\nattendu : %lu octet(s) · obtenu : %lu octet(s) · première différence à l'octet %d\n", "\nexpected: %lu byte(s) · got: %lu byte(s) · first difference at byte %d\n"),
			(unsigned long)ne, (unsigned long)ng, i + 1);
		fprintf(f, L("\n--- attendu\n", "\n--- expected\n"));
		cat_e(f, exp, ne);
		fprintf(f, "--- obtenu\n");
		cat_e(f, got, ng);
	}
	fclose(f);
}

static void	trace_show(const t_xexo *x)
{
	char	path[1300];
	char	*txt;

	snprintf(path, sizeof(path), "%s/traces/trace_%s.txt", g_work, x->name);
	if (g_st.trace == 2)
	{
		txt = slurp(path, NULL);
		if (txt)
			printf("%s%s%s\n", C_D, txt, C_R);
		free(txt);
		printf(L("  trace : %s\n", "  trace: %s\n"), rel(path));
	}
	else if (g_st.trace == 1)
		printf(L("  %sla trace sera lisible à la fin de l'exam%s\n", "  %sthe trace will be readable at the end of the exam%s\n"), C_D, C_R);
}

static int	expected_next(const char **p, const char *end, const char **data, size_t *len)
{
	char	*e;

	if (*p >= end || **p != '#')
		return (0);
	*len = strtoul(*p + 1, &e, 10);
	if (*e != '\n' || e + 1 + *len > end)
		return (0);
	*data = e + 1;
	*p = *data + *len + 1;
	return (1);
}

static int	g_mem_strict;
static int	g_mem_premier;

static int	memory_bonus(const t_xexo *x, const char *srcdir, char **argv[XMAXTEST], int ntests)
{
	static char	out[XOUT];
	char		why[400];
	char		bin[1300];
	char		log[1300];
	size_t		len;
	int			bad;
	int			i;
	int			r;

	if (build(x, srcdir, g_bankdir, 1, why, sizeof(why)) != 0)
		return (-1);
	snprintf(bin, sizeof(bin), "%s/bin_san", g_build);
	snprintf(log, sizeof(log), "%s/san.log", g_build);
	setenv("ASAN_OPTIONS", "exitcode=77:detect_leaks=1:abort_on_error=0", 1);
	setenv("UBSAN_OPTIONS", "exitcode=77:halt_on_error=1", 1);
	setenv("LSAN_OPTIONS", "exitcode=77", 1);
	bad = 0;
	g_mem_premier = -1;
	for (i = 0; i < ntests; i++)
	{
		r = run_bin(bin, argv[i], out, sizeof(out), &len, log);
		if (r != 77 && r < 1000)
			continue ;
		if (bad++ == 0)
		{
			g_mem_premier = i;
			snprintf(why, sizeof(why), "%s/san_premier.log", g_build);
			rename(log, why);
		}
	}
	return (bad);
}

static int	g_poubelle;

static int	en_trop(const t_xexo *x, const char *srcdir, char *liste, size_t n)
{
	DIR				*d;
	struct dirent	*e;
	size_t			k;
	int				i;
	int				nb;

	liste[0] = '\0';
	k = 0;
	nb = 0;
	d = opendir(srcdir);
	while (d && (e = readdir(d)))
	{
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
			continue ;
		for (i = 0; i < x->nfiles && strcmp(e->d_name, x->files[i]); i++)
			;
		if (i < x->nfiles)
			continue ;
		if (k + strlen(e->d_name) + 4 < n)
			k += snprintf(liste + k, n - k, "%s%s", nb ? ", " : "", e->d_name);
		nb++;
	}
	if (d)
		closedir(d);
	return (nb);
}

static int	g_tests_ok;
static int	g_tests_n;

static int	grade(const t_xexo *x, const char *srcdir, int generate)
{
	static char	out[XOUT];
	static char	*args[XMAXTEST][XMAXARG + 2];
	char		**argv[XMAXTEST];
	char		why[3000];
	char		path[1300];
	char		bin[1300];
	char		*tests;
	char		*expd;
	const char	*p;
	const char	*end;
	const char	*data;
	size_t		len;
	size_t		elen;
	size_t		total;
	FILE		*g;
	int			ntests;
	int			i;
	int			r;

	sh("mkdir -p %s", q(g_build));
	for (i = 0; i < x->nfiles; i++)
	{
		snprintf(path, sizeof(path), "%s/%s", srcdir, x->files[i]);
		if (access(path, R_OK) != 0)
		{
			snprintf(why, sizeof(why), L("fichier attendu introuvable : %s", "expected file not found: %s"), rel(path));
			trace_write(x, L("fichier manquant", "missing file"), NULL, NULL, 0, NULL, 0, why);
			printf("  %s%s%s\n", C_KO, why, C_R);
			return (1);
		}
	}
	if (g_poubelle && en_trop(x, srcdir, path, sizeof(path)) > 0)
	{
		snprintf(why, sizeof(why), L("fichiers en trop dans %s : %s · seuls les fichiers demandés sont acceptés (garbage files)",
				"extra files in %s: %s · only the requested files are accepted (garbage files)"), rel(srcdir), path);
		trace_write(x, L("fichiers en trop", "extra files"), NULL, NULL, 0, NULL, 0, why);
		printf("  %s%s%s\n", C_KO, why, C_R);
		return (1);
	}
	r = build(x, srcdir, g_bankdir, 0, why, sizeof(why));
	if (r != 0)
	{
		trace_write(x, r == 2 ? L("fonction non autorisée", "forbidden function") : L("erreur de compilation", "compilation error"), NULL, NULL, 0, NULL, 0, why);
		if (generate)
			printf("%s\n", why);
		return (1);
	}
	snprintf(path, sizeof(path), "%s/%s/tests", g_bankdir, x->name);
	tests = x->prog ? slurp(path, NULL) : NULL;
	ntests = 1;
	args[0][1] = NULL;
	argv[0] = args[0];
	if (x->prog)
		ntests = parse_tests(path, tests, argv, args);
	if (ntests < 1)
		return (free(tests), printf(L("  tests introuvables pour %s\n", "  tests not found for %s\n"), x->name), 1);
	snprintf(bin, sizeof(bin), "%s/bin", g_build);
	snprintf(path, sizeof(path), "%s/%s/attendu", g_bankdir, x->name);
	if (generate)
	{
		g = fopen(path, "wb");
		if (!g)
			return (free(tests), 1);
		for (i = 0; i < ntests; i++)
		{
			r = run_bin(bin, argv[i], out, sizeof(out), &len, NULL);
			if (r != 0 || len > sizeof(out))
				printf(L("  attention %s test %d : code %d, %lu octets\n", "  warning %s test %d: code %d, %lu bytes\n"), x->name, i + 1, r, (unsigned long)len);
			fprintf(g, "#%lu\n", (unsigned long)len);
			fwrite(out, 1, len, g);
			fputc('\n', g);
		}
		fclose(g);
		free(tests);
		return (0);
	}
	expd = slurp(path, &total);
	if (!expd)
		return (free(tests), printf(L("  sorties attendues introuvables pour %s\n", "  expected outputs not found for %s\n"), x->name), 1);
	p = expd;
	end = expd + total;
	for (i = 0; i < ntests; i++)
	{
		if (!expected_next(&p, end, &data, &elen))
		{
			printf(L("  sorties attendues incomplètes pour %s : préviens splatch_afk\n", "  expected outputs incomplete for %s: tell splatch_afk\n"), x->name);
			break ;
		}
		r = run_bin(bin, argv[i], out, sizeof(out), &len, NULL);
		if (r == -2)
		{
			trace_write(x, L("boucle infinie", "infinite loop"), argv[i], NULL, 0, NULL, 0, L("aucune réponse après 5 secondes", "no answer after 5 seconds"));
			break ;
		}
		if (r >= 1000)
		{
			snprintf(why, sizeof(why), L("le programme s'est arrêté sur le signal %d (%s)", "the program stopped on signal %d (%s)"), r - 1000,
				r - 1000 == SIGSEGV ? "segfault" : r - 1000 == SIGABRT ? "abort" : r - 1000 == SIGBUS ? "bus error" : "signal");
			trace_write(x, "plantage", argv[i], data, elen, out, len > sizeof(out) ? sizeof(out) : len, why);
			break ;
		}
		if (len != elen || memcmp(out, data, elen))
		{
			trace_write(x, L("sortie différente", "different output"), argv[i], data, elen, out, len > sizeof(out) ? sizeof(out) : len, "");
			break ;
		}
	}
	r = i < ntests;
	g_tests_ok = i;
	g_tests_n = ntests;
	if (!r)
	{
		i = memory_bonus(x, srcdir, argv, ntests);
		if (i == 0)
			printf(L("  %smémoire : propre (ASan, UBSan, fuites)%s\n", "  %smemory: clean (ASan, UBSan, leaks)%s\n"), C_D, C_R);
		else if (i > 0 && g_mem_strict)
		{
			r = 1;
			snprintf(path, sizeof(path), "%s/san_premier.log", g_build);
			data = slurp(path, &len);
			snprintf(why, sizeof(why), L("%d test(s) avec une erreur mémoire, une fuite ou un comportement indéfini (ASan, UBSan, fuites) : exercice refusé\n\n%.2400s",
					"%d test(s) with a memory error, a leak or undefined behaviour (ASan, UBSan, leaks): exercise refused\n\n%.2400s"), i, data ? data : "");
			free((char *)data);
			trace_write(x, L("erreur mémoire", "memory error"), g_mem_premier >= 0 && x->prog ? argv[g_mem_premier] : NULL, NULL, 0, NULL, 0, why);
			printf(L("  %smémoire : %d test(s) avec une erreur mémoire, une fuite ou un comportement indéfini : exercice refusé%s\n",
					"  %smemory: %d test(s) with a memory error, a leak or undefined behaviour: exercise refused%s\n"), C_KO, i, C_R);
		}
		else if (i > 0)
		{
			printf(L("  %smémoire : %d test(s) avec une erreur mémoire, une fuite ou un comportement indéfini%s\n",
					"  %smemory: %d test(s) with a memory error, a leak or undefined behaviour%s\n"), C_WN, i, C_R);
			printf(L("  %s(le vrai exam ne le vérifie pas, mais une évaluation, oui)%s\n",
					"  %s(the real exam does not check it, but a peer evaluation does)%s\n"), C_D, C_R);
		}
	}
	free(tests);
	free(expd);
	return (r);
}

static void	reward(long octets, const char *why)
{
	if (octets <= 0)
		return ;
	g_save.octets += octets;
	g_save.xp += octets * 2;
	printf(L("  %s+%ld Octets · +%ld XP%s  %s%s%s\n", "  %s+%ld Octets · +%ld XP%s  %s%s%s\n"), C_OK, octets, octets * 2, C_R, C_D, why, C_R);
}

static void	scene(const char *mode, int n);

static void	finish(int timeout)
{
	char	p[1300];
	char	t[32];
	long	elapsed;
	long	gain;
	int		i;

	elapsed = (long)time(NULL) - g_st.start;
	fmt_time(elapsed, t, sizeof(t));
	if (g_st.mode == 0)
		scene("apres", g_st.points / XPOINTS);
	ecran();
	printf("\n%s══════════════════════════════════════════════════════════════%s\n", C_AC, C_R);
	if (timeout)
		printf(L("  %sTemps écoulé.%s\n", "  %sTime is up.%s\n"), C_KO, C_R);
	if (g_st.mode == 0)
	{
		printf(L("  %sExamen terminé%s · note : %s%d/100%s · temps : %s · échecs : %d\n", "  %sExam finished%s · grade: %s%d/100%s · time: %s · failures: %d\n"), C_B, C_R,
			g_st.points == 100 ? C_OK : C_WN, g_st.points, C_R, t, g_st.tfails);
		printf("  %s\n", g_st.points == 100 ? L("Validé.", "Passed.") : L("Non validé : il faut 100/100.", "Not passed: you need 100/100."));
		g_xs.runs++;
		if (g_st.cheats)
			printf(L("  %scheat utilisé pendant la session : aucun Octet pour cet exam%s\n", "  %scheat used during the session: no Octets for this exam%s\n"), C_WN, C_R);
		else
		{
			gain = (g_st.points / XPOINTS) * 100;
			if (g_st.points == 100)
			{
				gain += 200;
				if (elapsed < 5400)
					gain += 150;
				if (g_st.tfails == 0)
					gain += 100;
				if (!g_xs.passed)
					gain += 1000;
			}
			if ((long)time(NULL) - g_xs.lastreward < 21600 && g_xs.lastreward)
				gain /= 4;
			reward(gain, g_st.points == 100 && !g_xs.passed ? L("premier exam validé", "first exam passed") : "");
			if (gain > 0)
				g_xs.lastreward = (long)time(NULL);
		}
		if (g_st.points > g_xs.best)
			g_xs.best = g_st.points;
		if (g_st.points == 100)
		{
			if (!g_st.cheats && (!g_xs.besttime || elapsed < g_xs.besttime))
				g_xs.besttime = elapsed;
			g_xs.passed += !g_st.cheats;
		}
		tdf_stats_begin("exam");
		for (i = g_st.points / XPOINTS + 1; i <= XLEVELS; i++)
			tdf_stats_fail(i == g_st.level ? g_bank[g_st.exo].name : "niveau", "ECHEC");
		tdf_stats_end(g_st.points / XPOINTS, XLEVELS);
		if (g_st.points == 100 && !g_st.cheats)
			tdf_stats_marquer("examblanc");
	}
	else if (g_st.mode == 2)
	{
		printf(L("  %sSérie terminée%s · %s%d/%d%s réussi(s) · temps : %s · échecs : %d\n", "  %sSeries finished%s · %s%d/%d%s passed · time: %s · failures: %d\n"), C_B, C_R,
			g_st.solved == g_cfg.serie ? C_OK : C_WN, g_st.solved, g_cfg.serie, C_R, t, g_st.tfails);
		tdf_stats_begin("exam");
		tdf_stats_end(g_st.solved, g_cfg.serie);
	}
	else
		printf(L("  %sEntraînement terminé%s · %d exercice(s) réussi(s) · temps : %s\n", "  %sTraining finished%s · %d exercise(s) passed · time: %s\n"), C_B, C_R, g_st.solved, t);
	snprintf(p, sizeof(p), "%s/traces/", g_work);
	if (g_st.trace == 1)
		printf(L("  traces : %s\n", "  traces: %s\n"), rel(p));
	snprintf(p, sizeof(p), "%s/archive/", g_work);
	printf(L("  tes rendus sont gardés dans %s\n", "  your work is kept in %s\n"), rel(p));
	printf("%s══════════════════════════════════════════════════════════════%s\n\n", C_AC, C_R);
	sh("cd %s && mkdir -p archive && for d in rendu/*/; do [ -d \"$d\" ] && mv \"$d\" \"archive/$(basename \"$d\")_fin_%ld\"; done; "
		"rm -rf sujet/* 2>/dev/null; true", q(g_work), (long)time(NULL));
	g_st.active = 0;
	state_save();
	save_write();
}

static void	view_exo(void)
{
	t_xexo	*x;
	char	p[1300];
	int		i;

	x = &g_bank[g_st.exo];
	ecran();
	entete();
	snprintf(p, sizeof(p), "%s/rendu/%s/", g_work, x->name);
	printf(L("   Ton rendu : %s%s", "   Your work: %s%s"), C_B, rel(p));
	for (i = 0; i < x->nfiles; i++)
		printf("%s%s", i ? ", " : "", x->files[i]);
	printf(L("%s\n   %sÉcris ton code dans un autre terminal, puis tape grademe ici.%s\n\n", "%s\n   %sWrite your code in another terminal, then type grademe here.%s\n\n"), C_R, C_D, C_R);
	show_subject_text();
	commandes();
}

static void	next_exo(void)
{
	if (g_st.mode == 1 && g_nxchoix)
	{
		g_st.exo = choix_suivant(g_st.exo);
		g_st.level = g_bank[g_st.exo].level;
	}
	else
		g_st.exo = pick(g_st.level, g_st.exo);
	g_st.fails = 0;
	g_st.lastfail = 0;
	install();
	state_save();
	view_exo();
}

static int	do_grademe(void)
{
	t_xexo	*x;
	char	src[1300];
	long	wait;
	int		first;
	int		r;

	x = &g_bank[g_st.exo];
	if (g_st.wait && g_st.fails)
	{
		wait = g_st.lastfail + 60 * (g_st.fails > 10 ? 10 : g_st.fails) - (long)time(NULL);
		if (wait > 0)
		{
			printf(L("  %sencore %ld s avant de pouvoir relancer grademe (%d échec(s) sur cet exercice)%s\n", "  %s%ld s more before you can run grademe again (%d failure(s) on this exercise)%s\n"),
				C_WN, wait, g_st.fails, C_R);
			return (0);
		}
	}
	snprintf(src, sizeof(src), "%s/rendu/%s", g_work, x->name);
	if (g_tty)
	{
		printf(L("  Rendre %s%s%s maintenant ? (o/n) ", "  Hand in %s%s%s now? (y/n) "), C_AC, x->name, C_R);
		fflush(stdout);
		if (!fgets(src, sizeof(src), stdin) || !(src[0] == 'o' || src[0] == 'O' || src[0] == 'y' || src[0] == 'Y'))
			return (0);
		snprintf(src, sizeof(src), "%s/rendu/%s", g_work, x->name);
	}
	ecran();
	entete();
	printf(L("   Correction de %s%s%s en cours...\n", "   Grading %s%s%s...\n"), C_AC, x->name, C_R);
	fflush(stdout);
	g_poubelle = 1;
	r = grade(x, src, 0);
	g_poubelle = 0;
	if (r != 0)
	{
		g_st.fails++;
		g_st.tfails++;
		g_st.lastfail = (long)time(NULL);
		verdict(0);
		trace_show(x);
		tdf_stats_begin("exam");
		tdf_stats_fail(x->name, "ECHEC");
		tdf_stats_end(0, 1);
		state_save();
		if (g_st.wait)
			printf(L("  %sprochain grademe possible dans %d min%s\n", "  %snext grademe possible in %d min%s\n"), C_D, g_st.fails > 10 ? 10 : g_st.fails, C_R);
		pause_x();
		if (g_tty)
			view_exo();
		return (0);
	}
	verdict(1);
	first = !done_has(x->name);
	done_add(x->name);
	g_st.solved++;
	if (g_st.mode == 1 || g_st.mode == 2)
	{
		if (!g_st.cheats)
			reward(first ? 15 * x->level : 2, first ? L("nouvel exercice réussi", "new exercise passed") : L("exercice déjà réussi", "exercise already passed"));
		if (g_st.mode == 1)
		{
			tdf_stats_begin("exam");
			tdf_stats_end(1, 1);
		}
		save_write();
		if (g_st.mode == 2 && ++g_st.points >= g_cfg.serie)
			return (1);
		if (g_st.mode == 2)
		{
			printf(L("  %sexercice suivant : %d/%d%s\n", "  %snext exercise: %d/%d%s\n"), C_OK, g_st.points + 1, g_cfg.serie, C_R);
			g_st.level = serie_niveau(g_st.points);
		}
		pause_x();
		next_exo();
		return (0);
	}
	g_st.points += XPOINTS;
	save_write();
	if (g_st.level == XLEVELS)
		return (1);
	printf(L("  %s+%d points · niveau suivant%s\n", "  %s+%d points · next level%s\n"), C_OK, XPOINTS, C_R);
	pause_x();
	g_st.level++;
	next_exo();
	return (0);
}

int	tdf_code_ok(const char *login, const char *code);

static int	code_ok(void)
{
	return (g_xs.code[0] && tdf_code_ok(g_save.login, g_xs.code));
}

static void	enter_code(const char *c)
{
	if (!c)
	{
		printf(L("  usage : code TON_CODE (à demander à splatch_afk sur Discord, pour ton login : %s)\n", "  usage: code YOUR_CODE (ask splatch_afk on Discord, for your login: %s)\n"), g_save.login);
		return ;
	}
	if (!tdf_code_ok(g_save.login, c))
	{
		printf(L("  %scode refusé%s : il ne correspond pas au login %s.\n", "  %scode refused%s: it does not match the login %s.\n"), C_KO, C_R, g_save.login);
		return ;
	}
	snprintf(g_xs.code, sizeof(g_xs.code), "%s", c);
	save_write();
	printf(L("  %scode accepté%s : skip, reroll et trace sont débloqués pour %s.\n", "  %scode accepted%s: skip, reroll and trace are unlocked for %s.\n"), C_OK, C_R, g_save.login);
	printf(L("  %sun exam passé avec un cheat ne rapporte aucun Octet.%s\n", "  %san exam passed with a cheat earns no Octets.%s\n"), C_D, C_R);
}

static int	do_cheat(const char *cmd)
{
	if (g_cfg.real)
	{
		printf(L("  conditions réelles : aucun cheat pendant cette session\n", "  real conditions: no cheats during this session\n"));
		return (0);
	}
	if (g_st.mode && !strcmp(cmd, "reroll"))
	{
		next_exo();
		return (0);
	}
	if (!code_ok())
	{
		printf(L("  %scommande verrouillée%s : il faut un code, à demander à splatch_afk sur Discord.\n", "  %slocked command%s: you need a code, ask splatch_afk on Discord.\n"), C_WN, C_R);
		return (0);
	}
	g_st.cheats++;
	g_xs.cheats++;
	if (!strcmp(cmd, "trace"))
	{
		g_st.trace = 2;
		printf(L("  trace affichée à chaque échec\n", "  trace shown on every failure\n"));
	}
	else if (!strcmp(cmd, "reroll"))
		next_exo();
	else if (!strcmp(cmd, "skip"))
	{
		if (g_st.mode == 0 && g_st.level == XLEVELS)
			return (1);
		if (g_st.mode == 0)
			g_st.level++;
		if (g_st.mode == 2 && ++g_st.points >= g_cfg.serie)
			return (1);
		if (g_st.mode == 2)
			g_st.level = serie_niveau(g_st.points);
		next_exo();
	}
	state_save();
	return (0);
}

static void	show_help(void)
{
	ecran();
	entete();
	printf("  ");
	badge(140, 230, 170, "grademe", L("corriger l'exercice en cours", "grade the current exercise"));
	printf("\n\n  ");
	badge(250, 220, 130, "status ", L("où j'en suis, temps restant", "where I am, time left"));
	printf("\n\n  ");
	badge(150, 195, 255, "sujet  ", L("relire le sujet (sujet en, sujet es... pour une autre langue)", "reread the subject (sujet en, sujet es... for another language)"));
	printf("\n\n  ");
	badge(255, 165, 175, "finish ", L("terminer la session maintenant", "end the session now"));
	printf("\n\n  ");
	badge(205, 180, 255, "help   ", L("cette aide", "this help"));
	printf("\n\n");
	if (g_st.mode)
	{
		printf("  ");
		badge(130, 220, 230, "reroll ", L("un autre exercice du même niveau", "another exercise of the same level"));
		printf("\n\n");
		printf(L("  %sskip, trace : avec un code (commande : code TON_CODE)%s\n\n", "  %sskip, trace: with a code (command: code YOUR_CODE)%s\n\n"), C_D, C_R);
	}
	else
		printf(L("  %sskip, reroll, trace : avec un code (commande : code TON_CODE)%s\n\n", "  %sskip, reroll, trace: with a code (command: code YOUR_CODE)%s\n\n"), C_D, C_R);
	printf(L("  Écris ton code dans un autre terminal ou dans ton éditeur, dans le dossier rendu/.\n\n", "  Write your code in another terminal or in your editor, in the rendu/ folder.\n\n"));
}

static char	g_hist[32][256];
static int	g_nhist;

static const char	*const g_cmd_exam[] = {"grademe", "sujet", "status", "reroll", "clear", "help", "aide", "finish", NULL};
static const char	*const g_cmd_banque[] = {"liste", "cherche", "ouvre", "grademe", "sujet", "fait", "aide", "quitter", NULL};

static int	code_langue(const char *c)
{
	int	i;

	for (i = 0; c && i < NLANG; i++)
		if (!strcmp(c, langue_code(i)))
			return (i);
	return (-1);
}

static const char	*const	*args_de(const char *cmd)
{
	static const char	*const	langues[] = {"fr", "en", "es", "de", "it", "pt", "tr", "ru", NULL};
	static const char	*const	sources[] = {"exam", "libft", "printf", NULL};

	if (!strcmp(cmd, "sujet") || !strcmp(cmd, "subject"))
		return (langues);
	if (!strcmp(cmd, "liste") || !strcmp(cmd, "ls"))
		return (sources);
	return (NULL);
}

static void	redessiner(const char *invite, const char *buf, size_t len, size_t cur)
{
	printf("\r\033[K%s%.*s", invite, (int)len, buf);
	if (len > cur)
		printf("\033[%dD", (int)(len - cur));
	fflush(stdout);
}

static void	completer(const char *invite, char *buf, size_t *len, size_t *cur, size_t n,
		const char *const *cmds)
{
	const char *const	*liste;
	const char			*m[16];
	char				mot1[64];
	size_t				deb;
	size_t				k;
	size_t				c;
	int					nm;
	int					i;

	deb = *cur;
	while (deb > 0 && buf[deb - 1] != ' ')
		deb--;
	liste = cmds;
	if (deb > 0)
	{
		k = 0;
		while (k < deb && buf[k] == ' ')
			k++;
		c = 0;
		while (k < deb && buf[k] != ' ' && c + 1 < sizeof(mot1))
			mot1[c++] = buf[k++];
		mot1[c] = '\0';
		liste = args_de(mot1);
	}
	if (!liste)
		return ;
	nm = 0;
	for (i = 0; liste[i] && nm < 16; i++)
		if (!strncmp(liste[i], buf + deb, *cur - deb))
			m[nm++] = liste[i];
	if (nm == 0)
		return ;
	c = strlen(m[0]);
	for (i = 1; i < nm; i++)
	{
		k = 0;
		while (k < c && m[i][k] == m[0][k])
			k++;
		c = k;
	}
	if (c > *cur - deb && *len + (c - (*cur - deb)) + 2 < n)
	{
		k = c - (*cur - deb);
		memmove(buf + *cur + k, buf + *cur, *len - *cur);
		memcpy(buf + *cur, m[0] + (*cur - deb), k);
		*len += k;
		*cur += k;
		if (nm == 1 && *cur == *len)
		{
			buf[(*len)++] = ' ';
			(*cur)++;
		}
	}
	else if (nm > 1)
	{
		printf("\n");
		for (i = 0; i < nm; i++)
			printf("  %s", m[i]);
		printf("\n");
	}
	redessiner(invite, buf, *len, *cur);
}

static int	dispo(int us);

static int	lire_ligne(const char *invite, char *buf, size_t n, const char *const *cmds)
{
	struct termios	old;
	struct termios	t;
	unsigned char	c[4];
	size_t			len;
	size_t			cur;
	int				h;

	printf("%s", invite);
	fflush(stdout);
	if (!g_tty)
		return (fgets(buf, (int)n, stdin) != NULL);
	tcgetattr(0, &old);
	t = old;
	t.c_lflag &= ~(ICANON | ECHO);
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
	tcsetattr(0, TCSANOW, &t);
	len = 0;
	cur = 0;
	h = g_nhist;
	while (1)
	{
		if (read(0, c, 1) != 1)
			break ;
		if (c[0] == '\r' || c[0] == '\n')
		{
			buf[len] = '\0';
			printf("\n");
			if (len && (g_nhist == 0 || strcmp(g_hist[(g_nhist - 1) % 32], buf)))
				snprintf(g_hist[g_nhist++ % 32], sizeof(g_hist[0]), "%s", buf);
			tcsetattr(0, TCSANOW, &old);
			return (1);
		}
		if (c[0] == 4 && len == 0)
			break ;
		if (c[0] == '\t')
			completer(invite, buf, &len, &cur, n, cmds);
		else if ((c[0] == 127 || c[0] == 8) && cur > 0)
		{
			memmove(buf + cur - 1, buf + cur, len - cur);
			len--;
			cur--;
			redessiner(invite, buf, len, cur);
		}
		else if (c[0] == 21)
		{
			len = 0;
			cur = 0;
			redessiner(invite, buf, len, cur);
		}
		else if (c[0] == 27 && dispo(60000) && read(0, c + 1, 1) == 1 && (c[1] == '[' || c[1] == 'O')
			&& read(0, c + 2, 1) == 1)
		{
			if (c[2] == 'D' && cur > 0)
				cur--;
			else if (c[2] == 'C' && cur < len)
				cur++;
			else if ((c[2] == 'A' && h > 0 && g_nhist - h < 31) || (c[2] == 'B' && h < g_nhist))
			{
				h += c[2] == 'A' ? -1 : 1;
				snprintf(buf, n, "%s", h < g_nhist ? g_hist[h % 32] : "");
				len = strlen(buf);
				cur = len;
			}
			redessiner(invite, buf, len, cur);
		}
		else if (c[0] >= 32 && c[0] < 127 && len + 2 < n)
		{
			memmove(buf + cur + 1, buf + cur, len - cur);
			buf[cur++] = c[0];
			len++;
			redessiner(invite, buf, len, cur);
		}
	}
	tcsetattr(0, TCSANOW, &old);
	return (0);
}

static int	touche(int haut, long t0);

static int	distance(const char *a, const char *b)
{
	int	d[24][24];
	int	la;
	int	lb;
	int	i;
	int	j;
	int	c;

	la = strlen(a);
	lb = strlen(b);
	if (la > 22 || lb > 22)
		return (99);
	for (i = 0; i <= la; i++)
		d[i][0] = i;
	for (j = 0; j <= lb; j++)
		d[0][j] = j;
	for (i = 1; i <= la; i++)
		for (j = 1; j <= lb; j++)
		{
			c = d[i - 1][j - 1] + (a[i - 1] != b[j - 1]);
			if (d[i - 1][j] + 1 < c)
				c = d[i - 1][j] + 1;
			if (d[i][j - 1] + 1 < c)
				c = d[i][j - 1] + 1;
			if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && d[i - 2][j - 2] + 1 < c)
				c = d[i - 2][j - 2] + 1;
			d[i][j] = c;
		}
	return (d[la][lb]);
}

static int	connue(const char *cmd, const char *const *noms)
{
	int	i;

	for (i = 0; noms[i]; i++)
		if (!strcmp(cmd, noms[i]))
			return (1);
	return (0);
}

static const char	*suggerer(const char *cmd, const char *const *liste)
{
	const char	*best;
	int			bd;
	int			d;
	int			i;
	int			k;

	best = NULL;
	bd = 99;
	for (i = 0; liste[i]; i++)
	{
		d = distance(cmd, liste[i]);
		if (strlen(cmd) >= 2 && !strncmp(liste[i], cmd, strlen(cmd)))
			d = 1;
		if (d < bd)
		{
			bd = d;
			best = liste[i];
		}
	}
	if (!best || bd > (strlen(cmd) <= 3 ? 1 : 2))
	{
		printf(L("  commande inconnue : %s\n", "  unknown command: %s\n"), cmd);
		return (NULL);
	}
	if (!g_tty)
	{
		printf(L("  commande inconnue : %s. Tu voulais dire %s%s%s ?\n", "  unknown command: %s. Did you mean %s%s%s?\n"), cmd, C_B, best, C_R);
		return (NULL);
	}
	printf(L("  commande inconnue : %s. Tu voulais dire %s%s%s ? %s(Entrée = oui, autre touche = non)%s ",
			"  unknown command: %s. Did you mean %s%s%s? %s(Enter = yes, any other key = no)%s "), cmd, C_B, best, C_R, C_D, C_R);
	k = touche(0, 0);
	printf("\n");
	return (k == '\n' || k == '\r' ? best : NULL);
}

static void	shell(void)
{
	char	line[1000];
	char	t[64];
	char	*cmd;
	int		end;

	end = 0;
	while (!end)
	{
		if (g_st.limit && remaining() <= 0)
			return (finish(1));
		snprintf(t, sizeof(t), "%sexamshell%s> ", C_AC, C_R);
		if (!lire_ligne(t, line, sizeof(line), g_cmd_exam))
		{
			printf(L("\n  session gardée : relance l'exam pour la reprendre.\n", "\n  session kept: run the exam again to resume it.\n"));
			return ;
		}
		cmd = strtok(line, " \t\r\n");
		if (!cmd)
			continue ;
		if (g_st.limit && remaining() <= 0)
			return (finish(1));
		if (!connue(cmd, (const char *const []){"grademe", "status", "sujet", "subject", "help", "aide", "skip",
				"reroll", "trace", "code", "clear", "finish", "exit", "quit", NULL}))
		{
			if (!(cmd = (char *)suggerer(cmd, g_cmd_exam)))
			{
				if (g_tty)
					printf(L("  %shelp%s donne la liste des commandes\n", "  %shelp%s gives the list of commands\n"), C_B, C_R);
				continue ;
			}
		}
		if (!strcmp(cmd, "grademe"))
			end = do_grademe();
		else if (!strcmp(cmd, "status"))
			show_status();
		else if (!strcmp(cmd, "sujet") || !strcmp(cmd, "subject"))
		{
			cmd = strtok(NULL, " \t\r\n");
			if (code_langue(cmd) >= 0)
				g_st.lang = code_langue(cmd);
			show_subject();
		}
		else if (!strcmp(cmd, "help") || !strcmp(cmd, "aide"))
			show_help();
		else if (!strcmp(cmd, "skip") || !strcmp(cmd, "reroll") || !strcmp(cmd, "trace"))
			end = do_cheat(cmd);
		else if (!strcmp(cmd, "code"))
			enter_code(strtok(NULL, " \t\r\n"));
		else if (!strcmp(cmd, "clear"))
			view_exo();
		else if (!strcmp(cmd, "finish") || !strcmp(cmd, "exit") || !strcmp(cmd, "quit"))
		{
			printf(L("  Terminer la session ? (o/n) ", "  End the session? (y/n) "));
			fflush(stdout);
			if (fgets(line, sizeof(line), stdin) && (line[0] == 'o' || line[0] == 'O' || line[0] == 'y'))
				end = 1;
		}
	}
	finish(0);
}

static const char	*trace_nom(int t)
{
	if (t == 1)
		return (L("à la fin de la session", "at the end of the session"));
	if (t == 2)
		return (L("à chaque échec", "on every failure"));
	return (L("jamais", "never"));
}

static const char	*mode_nom(int m)
{
	if (m == 1)
		return (L("entraînement", "training"));
	if (m == 2)
		return (L("série", "series"));
	return (L("examen blanc", "mock exam"));
}

static const char	*onoff(int v, const char *a, const char *b)
{
	return (v ? a : b);
}

static long	ms_now(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000);
}

static int	g_nrep = 1;

static int	dispo(int us)
{
	fd_set			fs;
	struct timeval	tv;

	FD_ZERO(&fs);
	FD_SET(0, &fs);
	tv.tv_sec = 0;
	tv.tv_usec = us;
	return (select(1, &fs, NULL, NULL, &tv) > 0);
}

static int	lire_rafale(unsigned char *b, int max)
{
	int	n;
	int	r;

	n = (int)read(0, b, (size_t)max);
	if (n <= 0)
		return (n);
	if (n == 1 && b[0] == 27 && dispo(60000))
	{
		r = (int)read(0, b + n, (size_t)(max - n));
		n += r > 0 ? r : 0;
	}
	while (n < max && dispo(12000))
	{
		r = (int)read(0, b + n, (size_t)(max - n));
		if (r <= 0)
			break ;
		n += r;
	}
	return (n);
}

static int	touche(int haut, long t0)
{
	struct termios	old;
	struct termios	t;
	unsigned char	b[512];
	int				n;
	int				i;
	int				k;
	int				net;

	fflush(stdout);
	tcgetattr(0, &old);
	t = old;
	t.c_lflag &= ~(ICANON | ECHO);
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
	tcsetattr(0, TCSANOW, &t);
	k = -1;
	(void)t0;
	g_nrep = 1;
	cadre_fin();
	if (haut && !g_entete_a_jour)
	{
		entete_examshell(1);
		g_entete_a_jour = 1;
	}
	fflush(stdout);
	n = lire_rafale(b, (int)sizeof(b));
	if (n > 0)
	{
		k = b[0];
		if (k == 27 && n >= 3 && (b[1] == '[' || b[1] == 'O'))
			k = b[2] == 'A' ? 1000 : b[2] == 'B' ? 1001 : b[2] == 'C' ? 1002 : b[2] == 'D' ? 1003 : 0;
		else if (k == 'z' || k == 'w' || k == 'k')
			k = 1000;
		else if (k == 's' || k == 'j')
			k = 1001;
		else if (k == 'd' || k == 'l')
			k = 1002;
		else if (k == 'a' || k == 'q' || k == 'h')
			k = 1003;
	}
	if (k == 1000 || k == 1001)
	{
		net = 0;
		for (i = 0; i + 2 < n; i++)
			if (b[i] == 27 && (b[i + 1] == '[' || b[i + 1] == 'O') && (b[i + 2] == 'A' || b[i + 2] == 'B'))
			{
				net += b[i + 2] == 'A' ? -1 : 1;
				i += 2;
			}
		k = net < 0 ? 1000 : net > 0 ? 1001 : 0;
		g_nrep = net < 0 ? -net : net > 0 ? net : 1;
	}
	if (k < 1000 || k > 1003)
		g_cadre_sale = 1;
	tcsetattr(0, TCSANOW, &old);
	return (k);
}

static int	largeur(const char *s)
{
	int	n;

	n = 0;
	while (*s)
		if ((*s++ & 0xC0) != 0x80)
			n++;
	return (n);
}

static const char	*g_ligne_new;

static void	badge_new(const char *depuis);

static int	reglage_ligne(int r, int sel, const char *nom, const char *val, const char *desc, const char **d)
{
	int	pad;

	pad = 24 - largeur(nom);
	if (pad < 1)
		pad = 1;
	if (r == sel)
	{
		printf("  %s❯ %s%*s%s %s◀ %s ▶%s", C_AC, nom, pad, "", C_R, C_B, val, C_R);
		*d = desc;
	}
	else
		printf("    %s%*s %s", nom, pad, "", val);
	if (g_ligne_new)
		badge_new(g_ligne_new);
	g_ligne_new = NULL;
	printf("\n");
	return (r + 1);
}

static void	badge_new(const char *depuis)
{
	char	cle[24];

	snprintf(cle, sizeof(cle), " %s ", depuis);
	if (g_color && strstr(TDF_NEW_ACTIFS, cle))
		printf(" \033[1;48;2;255;55;110;38;2;255;255;255m NEW \033[0m");
}

static int	choix_niveau_plein(int niv)
{
	int	i;
	int	n;

	n = 0;
	for (i = 0; i < g_nbank; i++)
		if (g_bank[i].level == niv && !g_xchoix[i])
			return (0);
		else if (g_bank[i].level == niv)
			n++;
	return (n > 0);
}

static void	choix_ecran(void)
{
	struct winsize	w;
	int				rang[XMAXEXO + XLEVELS + 2];
	int				nr;
	int				sel;
	int				top;
	int				h;
	int				k;
	int				i;
	int				niv;
	int				r;

	sel = 0;
	top = 0;
	while (1)
	{
		nr = 0;
		rang[nr++] = -100;
		rang[nr++] = -99;
		for (niv = 1; niv <= XLEVELS; niv++)
		{
			rang[nr++] = -niv;
			for (i = 0; i < g_nbank; i++)
				if (g_bank[i].level == niv)
					rang[nr++] = i;
		}
		h = 24;
		if (ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_row > 10)
			h = w.ws_row;
		h -= 11;
		if (h < 5)
			h = 5;
		if (sel < top)
			top = sel;
		if (sel >= top + h)
			top = sel - h + 1;
		cadre_debut();
		ecran();
		printf("\n  %s════════════════════════ EXAMSHELL ════════════════════════%s\n", C_AC, C_R);
		printf(L("   %sEntraînement · choisis tes exercices%s", "   %sTraining · pick your exercises%s"), C_B, C_R);
		badge_new("3.9");
		printf(L("\n   %s%d coché(s) sur %d · ils passent dans l'ordre de la liste, puis on recommence%s\n\n",
				"\n   %s%d checked out of %d · they come in the order of the list, then it starts again%s\n\n"),
			C_D, g_nxchoix, g_nbank, C_R);
		for (i = top; i < nr && i < top + h; i++)
		{
			r = rang[i];
			printf("  %s%s%s ", C_AC, i == sel ? "❯" : " ", C_R);
			if (r == -100)
				printf(L("%s%sValider%s\n", "%s%sConfirm%s\n"), i == sel ? C_B : "", C_OK, C_R);
			else if (r == -99)
				printf(L("%sTout décocher%s\n", "%sUncheck everything%s\n"), i == sel ? C_B : C_D, C_R);
			else if (r < 0)
				printf(L("%s%s Niveau %d%s %s· tout le niveau%s\n", "%s%s Level %d%s %s· the whole level%s\n"),
					level_color(-r), choix_niveau_plein(-r) ? "[x]" : "[ ]", -r, C_R, C_D, C_R);
			else
				printf("    %s%s%s %s%-24s%s %s%s%s\n", g_xchoix[r] ? C_OK : C_D, g_xchoix[r] ? "[x]" : "[ ]", C_R,
					i == sel ? C_B : "", g_bank[r].name, C_R, C_OK, done_has(g_bank[r].name) ? L("✓ déjà réussi", "✓ already passed") : "", C_R);
		}
		if (nr > h)
			printf(L("  %s%d-%d sur %d%s\n", "  %s%d-%d of %d%s\n"), C_D, top + 1, i, nr, C_R);
		printf(L("\n  %s↑ ↓ choisir   Entrée ou Espace cocher   ◀ ▶ niveau précédent, suivant   Échap valider%s\n",
				"\n  %s↑ ↓ pick   Enter or Space check   ◀ ▶ previous, next level   Esc confirm%s\n"), C_D, C_R);
		k = touche(0, 0);
		if (k < 0 || k == 27)
			break ;
		if (k == 1000)
			sel = ((sel - g_nrep) % nr + nr) % nr;
		else if (k == 1001)
			sel = (sel + g_nrep) % nr;
		else if (k == 1002 || k == 1003)
		{
			i = sel;
			do
				i = (i + (k == 1002 ? 1 : nr - 1)) % nr;
			while (rang[i] >= 0 || rang[i] <= -99);
			sel = i;
		}
		else if (k == '\n' || k == '\r' || k == ' ')
		{
			r = rang[sel];
			if (r == -100)
				break ;
			if (r == -99)
				memset(g_xchoix, 0, sizeof(g_xchoix));
			else if (r < 0)
			{
				niv = choix_niveau_plein(-r);
				for (i = 0; i < g_nbank; i++)
					if (g_bank[i].level == -r)
						g_xchoix[i] = !niv;
			}
			else
				g_xchoix[r] = !g_xchoix[r];
			g_nxchoix = 0;
			for (i = 0; i < g_nbank; i++)
				g_nxchoix += g_xchoix[i];
		}
	}
	choix_save();
}

static int	reglages_fleches(void)
{
	char				v[80];
	const char			*desc;
	int					sel;
	int					n;
	int					k;
	int					id[10];
	int					haut;
	long				t0;

	sel = 0;
	t0 = ms_now();
	choix_load();
	while (1)
	{
		if (g_cfg.real)
		{
			g_cfg.mode = 0;
			g_cfg.chrono = 1;
			g_cfg.wait = 1;
			g_cfg.trace = 1;
		}
		cadre_debut();
		ecran();
		haut = g_color ? entete_examshell(0) : 0;
		if (haut)
			printf("%.*s", haut + 2, "\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n");
		else
			printf("\n  %s════════════════════════ EXAMSHELL ════════════════════════%s\n", C_AC, C_R);
		printf(L("   %sLe testeur des fous · Exam en C · %d exercices · 4 niveaux%s\n", "   %sThe testeur des fous · C exam · %d exercises · 4 levels%s\n"), C_B, g_nbank, C_R);
		if (!haut)
			printf("  %s═══════════════════════════════════════════════════════════%s\n", C_AC, C_R);
		printf("\n");
		desc = "";
		n = 0;
		id[n] = 0;
		n = reglage_ligne(n, sel, "Mode", mode_nom(g_cfg.mode),
				g_cfg.mode == 0 ? L("Comme le vrai : 4 niveaux, un exercice par niveau, 25 points chacun, 100 pour valider.", "Like the real one: 4 levels, one exercise per level, 25 points each, 100 to pass.")
				: g_cfg.mode == 1 ? L("Des exercices d'un seul niveau, à la suite, sans note.", "Exercises of a single level, one after another, no grade.")
				: L("Tu choisis combien d'exercices (1 à 5) et leur difficulté.", "You choose how many exercises (1 to 5) and their difficulty."), &desc);
		if (g_cfg.mode == 2)
		{
			snprintf(v, sizeof(v), "%d", g_cfg.serie);
			id[n] = 1;
			n = reglage_ligne(n, sel, L("Exercices", "Exercises"), v, L("Combien d'exercices dans la série, de 1 à 5.", "How many exercises in the series, from 1 to 5."), &desc);
			if (g_cfg.diff)
				snprintf(v, sizeof(v), L("niveau %d", "level %d"), g_cfg.diff);
			else
				snprintf(v, sizeof(v), "croissante");
			id[n] = 2;
			n = reglage_ligne(n, sel, "Difficulté", v,
					L("Croissante : du niveau 1 vers le niveau 4. Sinon, tous les exercices au même niveau.", "Croissante: from level 1 up to level 4. Otherwise, every exercise at the same level."), &desc);
		}
		else if (g_cfg.mode == 1)
		{
			if (g_nxchoix)
				snprintf(v, sizeof(v), L("%d choisi(s)", "%d chosen"), g_nxchoix);
			else
				snprintf(v, sizeof(v), "%s", L("au hasard", "at random"));
			id[n] = 9;
			g_ligne_new = "3.9";
			n = reglage_ligne(n, sel, L("Exercices", "Exercises"), v,
					L("Entrée : la liste de tous les exercices, coche ceux que tu veux travailler. Rien de coché : au hasard dans le niveau.",
						"Enter: the list of every exercise, check the ones you want to work on. Nothing checked: at random in the level."), &desc);
			if (!g_nxchoix)
			{
				snprintf(v, sizeof(v), "%d", g_cfg.level);
				id[n] = 3;
				n = reglage_ligne(n, sel, L("Niveau", "Level"), v, L("Le niveau des exercices proposés, de 1 à 4.", "The level of the exercises, from 1 to 4."), &desc);
			}
		}
		else
		{
			id[n] = 4;
			n = reglage_ligne(n, sel, L("Chronomètre", "Timer"), g_cfg.chrono ? L("3 heures", "3 hours") : L("libre", "free"),
					L("3 heures comme le vrai examen, ou sans limite.", "3 hours like the real exam, or no limit."), &desc);
		}
		id[n] = 5;
		n = reglage_ligne(n, sel, L("Attente après un échec", "Wait after a failure"), g_cfg.wait ? L("progressive", "progressive") : L("aucune", "none"),
				L("Progressive : 1 minute de plus à chaque échec, 10 au plus, comme le vrai.", "Progressive: 1 more minute on each failure, 10 at most, like the real one."), &desc);
		id[n] = 6;
		n = reglage_ligne(n, sel, "Trace", trace_nom(g_cfg.trace), L("Quand afficher le détail des tests ratés.", "When to show the details of failed tests."), &desc);
		id[n] = 7;
		n = reglage_ligne(n, sel, L("Langue du sujet", "Subject language"), langue_nom(g_cfg.lang), L("La langue des sujets.", "The language of the subjects."), &desc);
		id[n] = 8;
		n = reglage_ligne(n, sel, L("Conditions réelles", "Real conditions"), g_cfg.real ? L("oui", "yes") : L("non", "no"),
				L("Oui : examen blanc, 3 heures, attente, trace à la fin, aucun cheat. Verrouille les autres réglages.", "Yes: mock exam, 3 hours, wait, trace at the end, no cheats. Locks the other settings."), &desc);
		printf("\n");
		if (sel == n)
		{
			printf(L("  %s❯ Commencer%s\n", "  %s❯ Start%s\n"), C_OK, C_R);
			desc = L("Lance la session avec ces réglages.", "Starts the session with these settings.");
		}
		else
			printf("    Commencer\n");
		if (sel == n + 1)
		{
			printf(L("  %s❯ Quitter%s\n", "  %s❯ Quit%s\n"), C_AC, C_R);
			desc = L("Revenir sans lancer d'exam.", "Go back without starting an exam.");
		}
		else
			printf("    Quitter\n");
		printf("\n  %s%s%s\n", C_D, desc, C_R);
		if (g_cfg.real && sel < n && id[sel] != 8)
			printf(L("  %sconditions réelles : ce réglage est verrouillé%s\n", "  %sreal conditions: this setting is locked%s\n"), C_WN, C_R);
		printf(L("\n  %s↑ ↓ choisir   ◀ ▶ changer   Entrée valider   Échap quitter%s\n", "\n  %s↑ ↓ pick   ◀ ▶ change   Enter confirm   Esc quit%s\n"), C_D, C_R);
		k = touche(haut, t0);
		if (k < 0 || k == 27)
			return (0);
		if (k == 1000)
			sel = ((sel - g_nrep) % (n + 2) + (n + 2)) % (n + 2);
		else if (k == 1001)
			sel = (sel + g_nrep) % (n + 2);
		else if ((k == '\n' || k == '\r' || k == ' ') && sel == n)
			break ;
		else if ((k == '\n' || k == '\r' || k == ' ') && sel == n + 1)
			return (0);
		else if ((k == '\n' || k == '\r' || k == ' ' || k == 1002 || k == 1003) && sel < n)
		{
			if (id[sel] == 8)
				g_cfg.real = !g_cfg.real;
			else if (g_cfg.real)
				continue ;
			else if (id[sel] == 0)
				g_cfg.mode = (g_cfg.mode + (k == 1003 ? 2 : 1)) % 3;
			else if (id[sel] == 1)
				g_cfg.serie = k == 1003 ? (g_cfg.serie + 3) % 5 + 1 : g_cfg.serie % 5 + 1;
			else if (id[sel] == 2)
				g_cfg.diff = (g_cfg.diff + (k == 1003 ? XLEVELS : 1)) % (XLEVELS + 1);
			else if (id[sel] == 9)
				choix_ecran();
			else if (id[sel] == 3)
				g_cfg.level = k == 1003 ? (g_cfg.level + XLEVELS - 2) % XLEVELS + 1 : g_cfg.level % XLEVELS + 1;
			else if (id[sel] == 4)
				g_cfg.chrono = !g_cfg.chrono;
			else if (id[sel] == 5)
				g_cfg.wait = !g_cfg.wait;
			else if (id[sel] == 6)
				g_cfg.trace = (g_cfg.trace + (k == 1003 ? 2 : 1)) % 3;
			else if (id[sel] == 7)
				g_cfg.lang = (g_cfg.lang + (k == 1003 ? NLANG - 1 : 1)) % NLANG;
			if (sel >= n)
				sel = 0;
		}
	}
	cfg_save();
	return (1);
}

static int	settings(void)
{
	char				line[80];
	int					c;

	if (g_tty)
		return (reglages_fleches());
	while (1)
	{
		if (g_cfg.real)
		{
			g_cfg.mode = 0;
			g_cfg.chrono = 1;
			g_cfg.wait = 1;
			g_cfg.trace = 1;
		}
		ecran();
		printf("\n  %s════════════════════════ EXAMSHELL ════════════════════════%s\n", C_AC, C_R);
		printf(L("   %sLe testeur des fous · Exam en C%s\n", "   %sThe testeur des fous · C exam%s\n"), C_B, C_R);
		printf(L("   %s%d exercices · 4 niveaux · 25 points par niveau · 100 pour valider%s\n", "   %s%d exercises · 4 levels · 25 points per level · 100 to pass%s\n"), C_D, g_nbank, C_R);
		printf("  %s═══════════════════════════════════════════════════════════%s\n\n", C_AC, C_R);
		printf("  %s1%s  Mode                    %s\n", C_AC, C_R, g_cfg.mode == 2 ? L("série (nombre d'exercices et difficulté au choix)", "series (number of exercises and difficulty of your choice)")
			: onoff(g_cfg.mode, L("entraînement sur un niveau", "training on one level"), L("examen (4 niveaux, un exercice par niveau)", "exam (4 levels, one exercise per level)")));
		if (g_cfg.mode == 2)
		{
			printf("  %s2%s  Exercices               %d\n", C_AC, C_R, g_cfg.serie);
			printf("  %s7%s  Difficulté              ", C_AC, C_R);
			if (g_cfg.diff)
				printf(L("%sniveau %d%s, fixe\n", "%slevel %d%s, fixed\n"), level_color(g_cfg.diff), g_cfg.diff, C_R);
			else
				printf(L("croissante (du facile au difficile)\n", "croissante (from easy to hard)\n"));
		}
		else if (g_cfg.mode)
			printf("  %s2%s  Niveau                  %s%d%s\n", C_AC, C_R, level_color(g_cfg.level), g_cfg.level, C_R);
		else
			printf("  %s2%s  Chronomètre             %s\n", C_AC, C_R, onoff(g_cfg.chrono, L("3 heures", "3 hours"), L("libre", "free")));
		printf("  %s3%s  Attente après un échec  %s\n", C_AC, C_R,
			onoff(g_cfg.wait, L("progressive (1 min de plus à chaque échec, 10 au plus)", "progressive (1 more min on each failure, 10 at most)"), L("aucune", "none")));
		printf("  %s4%s  Trace                   %s\n", C_AC, C_R, trace_nom(g_cfg.trace));
		printf("  %s5%s  Langue du sujet         %s\n", C_AC, C_R, langue_nom(g_cfg.lang));
		printf("  %s6%s  Conditions réelles      %s\n\n", C_AC, C_R,
			onoff(g_cfg.real, L("oui : examen, 3 heures, attente, trace à la fin, aucun cheat", "yes: exam, 3 hours, wait, trace at the end, no cheats"), L("non", "no")));
		printf(L("  %sEntrée%s commencer   %s1 à %d%s changer un réglage   %sq%s quitter\n\n  > ", "  %sEnter%s start   %s1 to %d%s change a setting   %sq%s quit\n\n  > "), C_B, C_R, C_B,
			g_cfg.mode == 2 ? 7 : 6, C_R, C_B, C_R);
		fflush(stdout);
		if (!fgets(line, sizeof(line), stdin))
			return (0);
		c = line[0];
		if (c == 'q' || c == 'Q')
			return (0);
		if (c == '\n' || c == '\r')
			break ;
		if (c == '6')
			g_cfg.real = !g_cfg.real;
		else if (g_cfg.real)
			printf(L("  %sconditions réelles : ce réglage est verrouillé (6 pour les quitter)%s\n", "  %sreal conditions: this setting is locked (6 to leave them)%s\n"), C_WN, C_R);
		else if (c == '1')
			g_cfg.mode = (g_cfg.mode + 1) % 3;
		else if (c == '2' && g_cfg.mode == 2)
			g_cfg.serie = g_cfg.serie % 5 + 1;
		else if (c == '7' && g_cfg.mode == 2)
			g_cfg.diff = (g_cfg.diff + 1) % (XLEVELS + 1);
		else if (c == '2' && g_cfg.mode)
			g_cfg.level = g_cfg.level % XLEVELS + 1;
		else if (c == '2')
			g_cfg.chrono = !g_cfg.chrono;
		else if (c == '3')
			g_cfg.wait = !g_cfg.wait;
		else if (c == '4')
			g_cfg.trace = (g_cfg.trace + 1) % 3;
		else if (c == '5')
			g_cfg.lang = (g_cfg.lang + 1) % NLANG;
	}
	cfg_save();
	return (1);
}

static void	scene(const char *mode, int n)
{
	char	arg[16];

	if (!g_tty || !getenv("TDF_SCENE") || !getenv("TDF_SCENE_DIR") || !*getenv("TDF_SCENE"))
		return ;
	snprintf(arg, sizeof(arg), "%d", n);
	sh("%s %s %s %s", q(getenv("TDF_SCENE")), q(getenv("TDF_SCENE_DIR")), q(mode), q(arg));
}

static void	start(void)
{
	memset(&g_st, 0, sizeof(g_st));
	g_st.active = 1;
	g_st.mode = g_cfg.mode;
	if (g_cfg.serie < 1 || g_cfg.serie > 5)
		g_cfg.serie = 4;
	g_st.level = g_cfg.mode == 2 ? serie_niveau(0) : (g_cfg.mode ? g_cfg.level : 1);
	g_st.start = (long)time(NULL);
	g_st.limit = (!g_cfg.mode && g_cfg.chrono) ? 3 * 3600 : 0;
	g_st.wait = g_cfg.wait;
	g_st.trace = g_cfg.trace;
	g_st.lang = g_cfg.lang;
	g_st.exo = -1;
	sh("rm -rf %s/traces/* 2>/dev/null; true", q(g_work));
	if (g_st.mode == 0)
		scene("avant", 0);
	next_exo();
}

static int	generate(const char *soldir, int ac, char **av)
{
	char	src[1300];
	int		i;
	int		k;
	int		bad;

	bad = 0;
	g_st.trace = 0;
	for (i = 0; i < g_nbank; i++)
	{
		for (k = 0; k < ac; k++)
			if (!strcmp(av[k], g_bank[i].name))
				break ;
		if (ac && k == ac)
			continue ;
		snprintf(src, sizeof(src), "%s/%s", soldir, g_bank[i].name);
		if (grade(&g_bank[i], src, 1) != 0)
		{
			printf("ECHEC %s\n", g_bank[i].name);
			bad++;
		}
		else
			printf("ok    %s\n", g_bank[i].name);
	}
	return (bad != 0);
}

static int	check(const char *soldir, int ac, char **av)
{
	char	src[1300];
	int		i;
	int		k;
	int		bad;

	bad = 0;
	g_st.trace = 2;
	g_mem_strict = 1;
	for (i = 0; i < g_nbank; i++)
	{
		for (k = 0; k < ac; k++)
			if (!strcmp(av[k], g_bank[i].name))
				break ;
		if (ac && k == ac)
			continue ;
		snprintf(src, sizeof(src), "%s/%s", soldir, g_bank[i].name);
		k = grade(&g_bank[i], src, 0);
		printf("%s %s\n", k ? "ECHEC" : "ok   ", g_bank[i].name);
		bad += k != 0;
	}
	return (bad != 0);
}

typedef struct s_bexo
{
	char	src[8];
	char	name[48];
	int		niv;
	int		ex;
	int		jour;
	char	notion[120];
}	t_bexo;

static t_bexo	g_b[260];
static int		g_nb;
static int		g_vue[260];
static int		g_nvue;
static int		g_bcur = -1;
static int		g_blang;

static int	b_done(const t_bexo *b)
{
	char		key[64];
	const char	*p;
	size_t		n;

	snprintf(key, sizeof(key), "%s:%s", b->src, b->name);
	n = strlen(key);
	for (p = g_xs.bdone; (p = strstr(p, key)); p += n)
		if ((p == g_xs.bdone || p[-1] == ',') && (p[n] == ',' || p[n] == '\0'))
			return (1);
	return (!strcmp(b->src, "exam") && done_has(b->name));
}

static void	b_mark(const t_bexo *b)
{
	size_t	n;

	if (b_done(b) && strcmp(b->src, "exam"))
		return ;
	if (!strcmp(b->src, "exam"))
	{
		done_add(b->name);
		return ;
	}
	n = strlen(g_xs.bdone);
	if (n + strlen(b->name) + 12 < sizeof(g_xs.bdone))
		snprintf(g_xs.bdone + n, sizeof(g_xs.bdone) - n, "%s%s:%s", n ? "," : "", b->src, b->name);
}

static void	b_notion_langue(const char *src, t_bexo *b)
{
	static const char	*pre[] = {"Notion : ", "Concept: ", "Concepto: ", "Konzept: ", "Concetto: ",
		"Conceito: ", "Kavram: ", "Тема: ", NULL};
	char				path[1300];
	char				line[400];
	FILE				*f;
	int					i;

	if (g_cfg.lang == 0)
		return ;
	snprintf(path, sizeof(path), "%s/banque/%s/%s", g_root, src, b->name);
	sujet_chemin(path, sizeof(path), g_cfg.lang);
	f = fopen(path, "r");
	while (f && fgets(line, sizeof(line), f))
	{
		line[strcspn(line, "\n")] = '\0';
		for (i = 0; pre[i]; i++)
			if (!strncmp(line, pre[i], strlen(pre[i])))
				snprintf(b->notion, sizeof(b->notion), "%s", line + strlen(pre[i]));
	}
	if (f)
		fclose(f);
}

static void	b_load_ext(const char *src)
{
	DIR				*d;
	struct dirent	*e;
	FILE			*f;
	char			path[1300];
	char			line[400];
	t_bexo			*b;

	snprintf(path, sizeof(path), "%s/banque/%s", g_root, src);
	d = opendir(path);
	while (d && (e = readdir(d)) && g_nb < 260)
	{
		if (e->d_name[0] == '.')
			continue ;
		snprintf(path, sizeof(path), "%s/banque/%s/%s/meta", g_root, src, e->d_name);
		f = fopen(path, "r");
		if (!f)
			continue ;
		b = &g_b[g_nb];
		memset(b, 0, sizeof(*b));
		snprintf(b->src, sizeof(b->src), "%s", src);
		snprintf(b->name, sizeof(b->name), "%s", e->d_name);
		b->ex = -1;
		while (fgets(line, sizeof(line), f))
		{
			line[strcspn(line, "\n")] = '\0';
			if (!strncmp(line, "niveau=", 7))
				b->niv = atoi(line + 7);
			else if (!strncmp(line, "notion=", 7))
				snprintf(b->notion, sizeof(b->notion), "%s", line + 7);
			else if (!strncmp(line, "jour=", 5))
				b->jour = atoi(line + 5);
		}
		fclose(f);
		if (!strcmp(src, "noel") && !tdf_noel_visible(b->jour))
			continue ;
		b_notion_langue(src, b);
		g_nb++;
	}
	if (d)
		closedir(d);
}

static int	b_cmp(const void *a, const void *b)
{
	const t_bexo	*x = a;
	const t_bexo	*y = b;
	int				r;

	r = strcmp(x->src, y->src);
	if (r)
		return (r);
	if (x->niv != y->niv)
		return (x->niv - y->niv);
	return (strcmp(x->name, y->name));
}

static void	b_load(void)
{
	int	i;

	for (i = 0; i < g_nbank && g_nb < 260; i++)
	{
		memset(&g_b[g_nb], 0, sizeof(t_bexo));
		snprintf(g_b[g_nb].src, sizeof(g_b[g_nb].src), "exam");
		snprintf(g_b[g_nb].name, sizeof(g_b[g_nb].name), "%s", g_bank[i].name);
		g_b[g_nb].niv = g_bank[i].level;
		g_b[g_nb].ex = i;
		snprintf(g_b[g_nb].notion, sizeof(g_b[g_nb].notion), "%s", g_bank[i].prog ? L("programme", "program") : L("fonction", "function"));
		g_nb++;
	}
	b_load_ext("libft");
	b_load_ext("printf");
	b_load_ext("noel");
	qsort(g_b, g_nb, sizeof(t_bexo), b_cmp);
	for (i = 0; i < g_nb; i++)
		if (!strcmp(g_b[i].src, "exam"))
			g_b[i].ex = exo_find(g_b[i].name);
}

static const char	*b_srcname(const char *src)
{
	if (!strcmp(src, "exam"))
		return ("Exam");
	if (!strcmp(src, "libft"))
		return ("Libft");
	if (!strcmp(src, "noel"))
		return (L("Noël", "Christmas"));
	return ("printf");
}

static void	b_entete(const char *titre)
{
	int	tot;
	int	ok;
	int	i;

	for (tot = 0, ok = 0, i = 0; i < g_nb; i++)
	{
		tot++;
		ok += b_done(&g_b[i]);
	}
	ecran();
	printf(L("\n  %s═════════════════════ BANQUE D'EXERCICES ══════════════════════%s\n",
			"\n  %s═══════════════════════ EXERCISE BANK ════════════════════════%s\n"), C_AC, C_R);
	printf("   %s%s%s", C_B, titre, C_R);
	printf(L("   %s%d/%d réussis%s\n", "   %s%d/%d passed%s\n"), C_D, ok, tot, C_R);
	printf("  %s════════════════════════════════════════════════════════════════%s\n\n", C_AC, C_R);
}

static void	b_commandes(void)
{
	printf(L("\n  %sliste%s [exam|libft|printf] [niveau]   %scherche%s MOT   %souvre%s N   %sgrademe%s   %ssujet%s   %sfait%s   %saide%s   %squitter%s\n\n",
			"\n  %sliste%s [exam|libft|printf] [level]   %scherche%s WORD   %souvre%s N   %sgrademe%s   %ssujet%s   %sfait%s   %saide%s   %squitter%s\n\n"),
		C_B, C_R, C_B, C_R, C_B, C_R, C_B, C_R, C_B, C_R, C_B, C_R, C_B, C_R, C_B, C_R);
}

static void	b_accueil(void)
{
	static const char	*src[3] = {"exam", "libft", "printf"};
	int					s;
	int					lv;
	int					t;
	int					o;
	int					i;

	b_entete(L("Tous les exercices du testeur, à faire dans l'ordre que tu veux", "Every exercise of the tester, in any order you like"));
	for (s = 0; s < 3; s++)
	{
		for (t = 0, o = 0, i = 0; i < g_nb; i++)
			if (!strcmp(g_b[i].src, src[s]))
			{
				t++;
				o += b_done(&g_b[i]);
			}
		printf(L("   %s%-8s%s %3d exercices   %s%d réussis%s", "   %s%-8s%s %3d exercises   %s%d passed%s"), C_B, b_srcname(src[s]), C_R, t, o == t && t ? C_OK : C_D, o, C_R);
		if (s == 0)
		{
			printf("   ");
			for (lv = 1; lv <= XLEVELS; lv++)
			{
				for (t = 0, o = 0, i = 0; i < g_nb; i++)
					if (!strcmp(g_b[i].src, "exam") && g_b[i].niv == lv)
					{
						t++;
						o += b_done(&g_b[i]);
					}
				printf(" %sniv.%d%s %d/%d", level_color(lv), lv, C_R, o, t);
			}
		}
		printf("\n");
	}
	printf(L("\n   %sExemples : « liste exam 2 », « cherche split », « ouvre 3 », puis « grademe ».%s\n", "\n   %sExamples: 'liste exam 2', 'cherche split', 'ouvre 3', then 'grademe'.%s\n"), C_D, C_R);
	if (g_bcur >= 0)
		printf(L("   Exercice ouvert : %s%s%s (%s)\n", "   Open exercise: %s%s%s (%s)\n"), C_AC, g_b[g_bcur].name, C_R, b_srcname(g_b[g_bcur].src));
	b_commandes();
}

static void	b_liste(const char *src, int niv, const char *mot)
{
	char	titre[200];
	int		i;

	g_nvue = 0;
	for (i = 0; i < g_nb; i++)
	{
		if (src && strcmp(g_b[i].src, src))
			continue ;
		if (niv > 0 && g_b[i].niv != niv)
			continue ;
		if (mot && !strstr(g_b[i].name, mot) && !strstr(g_b[i].notion, mot))
			continue ;
		g_vue[g_nvue++] = i;
	}
	if (mot)
		snprintf(titre, sizeof(titre), L("Recherche « %s » : %d résultat(s)", "Search '%s': %d result(s)"), mot, g_nvue);
	else
		snprintf(titre, sizeof(titre), "%s%s%s", src ? b_srcname(src) : "Tout", niv > 0 ? " · niveau " : "",
			niv > 0 ? (const char *[]){"", "1", "2", "3", "4", "5", "6", "7", "8", "9"}[niv < 10 ? niv : 0] : "");
	b_entete(titre);
	for (i = 0; i < g_nvue; i++)
	{
		t_bexo	*b;

		b = &g_b[g_vue[i]];
		printf(L("   %s%3d%s  %s%-22s%s %-7s niv. %-2d  %s%s%s\n", "   %s%3d%s  %s%-22s%s %-7s lvl %-2d  %s%s%s\n"), C_AC, i + 1, C_R, b_done(b) ? C_OK : "", b->name,
			C_R, b_srcname(b->src), b->niv, C_D, b->notion, C_R);
	}
	if (!g_nvue)
		printf(L("   rien ne correspond\n", "   nothing matches\n"));
	b_commandes();
}

static void	b_workdir(const t_bexo *b, char *p, size_t n)
{
	snprintf(p, n, "%s/banque_travail/%s/%s", g_root, b->src, b->name);
}

static void	b_sujet(void)
{
	t_bexo	*b;
	char	path[1300];
	char	*txt;
	char	*s;
	char	*e;

	if (g_bcur < 0)
	{
		printf(L("  aucun exercice ouvert : « ouvre N » après une liste\n", "  no open exercise: 'ouvre N' after a list\n"));
		return ;
	}
	b = &g_b[g_bcur];
	b_entete(b->name);
	b_workdir(b, path, sizeof(path));
	printf(L("   Ton rendu : %s%s/", "   Your work: %s%s/"), C_B, rel(path));
	if (!strcmp(b->src, "exam") && b->ex >= 0)
	{
		int	i;

		for (i = 0; i < g_bank[b->ex].nfiles; i++)
			printf("%s%s", i ? ", " : "", g_bank[b->ex].files[i]);
	}
	else
		printf("%s.c", b->name);
	printf("%s\n", C_R);
	printf(L("   %sÉcris ton code dans un autre terminal, puis lance la correction ici.%s\n\n", "   %sWrite your code in another terminal, then run the grading here.%s\n\n"), C_D, C_R);
	snprintf(path, sizeof(path), "%s/banque/%s/%s", g_root, b->src, b->name);
	sujet_chemin(path, sizeof(path), g_blang);
	txt = slurp(path, NULL);
	for (s = txt; s && *s; s = *e ? e + 1 : e)
	{
		e = strchr(s, '\n');
		if (!e)
			e = s + strlen(s);
		printf("   %.*s\n", (int)(e - s), s);
	}
	free(txt);
	printf("\n");
}

static void	b_ouvre(const char *arg)
{
	char	path[1300];
	int		i;
	int		k;

	k = -1;
	if (arg && arg[0] >= '0' && arg[0] <= '9')
	{
		i = atoi(arg) - 1;
		if (i >= 0 && i < g_nvue)
			k = g_vue[i];
	}
	for (i = 0; arg && k < 0 && i < g_nb; i++)
		if (!strcmp(g_b[i].name, arg))
			k = i;
	if (k < 0)
	{
		printf(L("  exercice introuvable : %s (fais d'abord « liste » ou « cherche »)\n", "  exercise not found: %s (run 'liste' or 'cherche' first)\n"), arg ? arg : "");
		return ;
	}
	g_bcur = k;
	b_workdir(&g_b[k], path, sizeof(path));
	sh("mkdir -p %s && cp %s/banque/%s/%s/sujet.*.txt %s/ 2>/dev/null; true", q(path), q(g_root), g_b[k].src, g_b[k].name, q(path));
	b_sujet();
	b_commandes();
}

static int	b_ext_grade(const t_bexo *b)
{
	char	work[1300];
	char	dest[1300];
	char	res[1300];
	char	line[600];
	FILE	*f;
	int		ok;

	b_workdir(b, work, sizeof(work));
	snprintf(dest, sizeof(dest), "%s/modules/%s/entrainement/niveau_%02d", g_root, b->src, b->niv);
	snprintf(res, sizeof(res), "%s/banque_res.txt", g_build);
	snprintf(line, sizeof(line), "%s/%s.c", work, b->name);
	if (access(line, R_OK) != 0)
	{
		printf(L("  fichier attendu introuvable : %s\n", "  expected file not found: %s\n"), rel(line));
		return (0);
	}
	sh("mkdir -p %s && cp %s %s/", q(dest), q(line), q(dest));
	if (!strcmp(b->src, "libft") && !getenv("TDF_LIBFT"))
		printf(L("  %s(pas de libft trouvée à côté du testeur : seules tes fonctions de ce fichier sont utilisables)%s\n", "  %s(no libft found next to the tester: only the functions in this file can be used)%s\n"), C_D, C_R);
	sh("rm -f %s; TDF_PROJET=%s bash %s/modules/%s/run.sh --exo %02d --out %s >/dev/null 2>&1", q(res),
		q(getenv("TDF_LIBFT") ? getenv("TDF_LIBFT") : g_root), q(g_root), q(b->src), b->niv, q(res));
	f = fopen(res, "r");
	ok = 0;
	while (f && fgets(line, sizeof(line), f))
	{
		line[strcspn(line, "\n")] = '\0';
		if (!strncmp(line, "X\t", 2))
		{
			const char	*k[][2] = {{"ko", L("résultat faux", "wrong result")},
				{"norme", L("Norme non respectée", "Norm not respected")}, {"build", L("ne compile pas", "does not compile")},
				{"crash", L("plantage ou erreur mémoire", "crash or memory error")}, {"leak", L("fuite mémoire", "memory leak")},
				{"fuite", L("fuite mémoire", "memory leak")}, {"time", L("aucune réponse : boucle infinie ?", "no answer: infinite loop?")},
				{"ub", L("comportement indéfini", "undefined behaviour")}, {"interdit", L("fonction interdite", "forbidden function")},
				{"absent", L("fichier absent", "missing file")}};
			size_t				j;
			size_t				l;

			ok = !strncmp(line + 2, "ok", 2);
			l = strcspn(line + 2, "\t");
			for (j = 0; !ok && j < sizeof(k) / sizeof(k[0]); j++)
				if (strlen(k[j][0]) == l && !strncmp(line + 2, k[j][0], l))
					break ;
			if (!ok)
				printf("   %s%s%s\n", C_KO, j < sizeof(k) / sizeof(k[0]) ? k[j][1] : line + 2, C_R);
		}
		else if (!strncmp(line, "D\t", 2))
			printf("   %s\n", line + 2);
	}
	if (f)
		fclose(f);
	else
		printf(L("  le testeur %s n'a rien renvoyé\n", "  the %s tester returned nothing\n"), b->src);
	return (ok);
}

static void	boss_pv(int ok)
{
	int	crans;
	int	i;

	crans = g_tests_n > 0 ? g_tests_ok * 3 / g_tests_n : 0;
	if (ok)
		crans = 3;
	else if (crans > 2)
		crans = 2;
	printf(L("\n   %sft_noel, le boss de Noël%s   ", "\n   %sft_noel, the Christmas boss%s   "), C_AC, C_R);
	for (i = 0; i < 3; i++)
		printf("%s%s%s", i < 3 - crans ? C_KO : C_D, i < 3 - crans ? "♥ " : "♡ ", C_R);
	if (crans == 3)
		printf(L("  %svaincu !%s\n\n", "  %sdefeated!%s\n\n"), C_OK, C_R);
	else
		printf(L("  %s%d cran(s) sur 3 enlevé(s) · %d/%d tests passés%s\n\n", "  %s%d of 3 notches taken · %d/%d tests passed%s\n\n"),
			C_D, crans, g_tests_ok, g_tests_n, C_R);
}

static int	b_noel_grade(const t_bexo *b)
{
	t_xexo	x;
	char	src[1300];
	char	sauve[1000];
	int		ok;

	b_workdir(b, src, sizeof(src));
	snprintf(sauve, sizeof(sauve), "%s", g_bankdir);
	snprintf(g_bankdir, sizeof(g_bankdir), "%s/banque/noel", g_root);
	ok = exo_lire(g_bankdir, b->name, &x);
	g_st.trace = 2;
	g_mem_strict = 1;
	g_tests_ok = 0;
	g_tests_n = 0;
	ok = ok && grade(&x, src, 0) == 0;
	g_mem_strict = 0;
	if (b->jour == 25)
		boss_pv(ok);
	if (!ok)
		trace_show(&x);
	snprintf(g_bankdir, sizeof(g_bankdir), "%s", sauve);
	return (ok);
}

static void	b_grademe(void)
{
	t_bexo	*b;
	char	src[1300];
	int		ok;
	int		first;

	if (g_bcur < 0)
	{
		printf(L("  aucun exercice ouvert : « ouvre N » après une liste\n", "  no open exercise: 'ouvre N' after a list\n"));
		return ;
	}
	b = &g_b[g_bcur];
	b_entete(b->name);
	printf(L("   Correction de %s%s%s en cours...\n", "   Grading %s%s%s...\n"), C_AC, b->name, C_R);
	fflush(stdout);
	if (!strcmp(b->src, "exam"))
	{
		b_workdir(b, src, sizeof(src));
		g_st.trace = 2;
		g_st.exo = b->ex;
		g_mem_strict = 1;
		ok = b->ex >= 0 && grade(&g_bank[b->ex], src, 0) == 0;
		g_mem_strict = 0;
		if (!ok)
			trace_show(&g_bank[b->ex]);
	}
	else if (!strcmp(b->src, "noel"))
		ok = b_noel_grade(b);
	else
		ok = b_ext_grade(b);
	if (ok)
	{
		verdict(1);
		first = !b_done(b);
		b_mark(b);
		if (first)
			reward(10 + 5 * b->niv, L("nouvel exercice de la banque", "new bank exercise"));
		if (first && !strcmp(b->src, "noel") && b->jour == tdf_noel_jour() && !tdf_date_forcee())
			reward(10 + 5 * b->niv, L("défi de Noël réussi le jour même", "Christmas challenge passed on its own day"));
		save_write();
	}
	else
	{
		verdict(0);
	}
}

static void	b_aide(void)
{
	b_entete(L("Aide", "Help"));
	printf(L("   %sliste%s                 tous les exercices\n", "   %sliste%s                 every exercise\n"), C_B, C_R);
	printf(L("   %sliste exam 2%s          l'exam, niveau 2 (aussi : liste libft, liste printf)\n", "   %sliste exam 2%s          the exam, level 2 (also: liste libft, liste printf)\n"), C_B, C_R);
	printf(L("   %scherche MOT%s           par nom ou par notion (ex. : cherche lst, cherche bits)\n", "   %scherche WORD%s          by name or topic (e.g. cherche lst, cherche bits)\n"), C_B, C_R);
	printf(L("   %souvre N%s               ouvre l'exercice n°N de la dernière liste (ou son nom)\n", "   %souvre N%s               opens exercise #N of the last list (or its name)\n"), C_B, C_R);
	printf(L("   %sgrademe%s               corrige l'exercice ouvert\n", "   %sgrademe%s               grades the open exercise\n"), C_B, C_R);
	printf(L("   %ssujet%s                 relire le sujet (sujet en : en anglais)\n", "   %ssujet%s                 reread the subject (sujet en: in English)\n"), C_B, C_R);
	printf(L("   %sfait%s                  ce que tu as déjà réussi\n", "   %sfait%s                  what you already passed\n"), C_B, C_R);
	printf(L("   %squitter%s               revenir\n\n", "   %squitter%s               go back\n\n"), C_B, C_R);
	printf(L("   Les exercices Libft et printf sont corrigés par leur propre testeur :\n", "   Libft and printf exercises are graded by their own tester:\n"));
	printf(L("   Norme obligatoire, sanitizers, échecs de malloc.\n", "   Norm required, sanitizers, malloc failures.\n"));
	b_commandes();
}

static const char	*coupe(const char *s, int n)
{
	static char	b[400];
	int			i;
	int			c;

	for (i = 0, c = 0; s[i] && i < (int)sizeof(b) - 1; i++)
	{
		if (((unsigned char)s[i] & 0xC0) != 0x80 && c++ == n)
			break ;
		b[i] = s[i];
	}
	b[i] = '\0';
	return (b);
}

static int	b_lignes(void)
{
	struct winsize	w;

	if (ioctl(1, TIOCGWINSZ, &w) == 0 && w.ws_row > 10)
		return (w.ws_row);
	return (24);
}

static void	b_filtre(int onglet)
{
	static const char	*src[3] = {"exam", "libft", "printf"};
	int					i;

	g_nvue = 0;
	for (i = 0; i < g_nb; i++)
		if (onglet == 0 || !strcmp(g_b[i].src, src[onglet - 1]))
			g_vue[g_nvue++] = i;
}

static int	b_choisir(int *onglet, int *sel, int *top)
{
	static const char	*src[3] = {"exam", "libft", "printf"};
	t_bexo				*b;
	int					k;
	int					i;
	int					h;

	while (1)
	{
		b_filtre(*onglet);
		if (*sel >= g_nvue)
			*sel = g_nvue ? g_nvue - 1 : 0;
		h = b_lignes() - 12;
		if (h < 5)
			h = 5;
		if (*sel < *top)
			*top = *sel;
		if (*sel >= *top + h)
			*top = *sel - h + 1;
		cadre_debut();
		b_entete(L("Choisis un exercice", "Pick an exercise"));
		printf("  ");
		for (i = 0; i < 4; i++)
		{
			if (i == *onglet)
				printf(" %s[ %s ]%s", C_AC, i ? b_srcname(src[i - 1]) : L("Tout", "All"), C_R);
			else
				printf("   %s%s%s  ", C_D, i ? b_srcname(src[i - 1]) : L("Tout", "All"), C_R);
		}
		printf("\n\n");
		for (i = *top; i < g_nvue && i < *top + h; i++)
		{
			b = &g_b[g_vue[i]];
			printf(L("  %s%s%s %s%s%s %s%-22s%s %-7s %sniv. %-2d%s %s%s%s\n", "  %s%s%s %s%s%s %s%-22s%s %-7s %slvl %-2d%s %s%s%s\n"),
				C_AC, i == *sel ? "❯" : " ", C_R,
				b_done(b) ? C_OK : C_D, b_done(b) ? "✓" : "·", C_R,
				i == *sel ? C_B : "", b->name, C_R, b_srcname(b->src),
				level_color(b->niv < 1 ? 1 : b->niv > XLEVELS ? XLEVELS : b->niv), b->niv, C_R, C_D, coupe(b->notion, 38), C_R);
		}
		if (g_nvue > h)
			printf(L("  %s%d-%d sur %d%s\n", "  %s%d-%d of %d%s\n"), C_D, *top + 1, i, g_nvue, C_R);
		printf(L("\n  %s↑ ↓ choisir   ◀ ▶ Tout, Exam, Libft, printf   Entrée ouvrir   Échap quitter%s\n",
				"\n  %s↑ ↓ pick   ◀ ▶ All, Exam, Libft, printf   Enter open   Esc quit%s\n"), C_D, C_R);
		k = touche(0, 0);
		if (k < 0 || k == 27)
			return (-1);
		if (k == 1000 && g_nvue)
			*sel = ((*sel - g_nrep) % g_nvue + g_nvue) % g_nvue;
		else if (k == 1001 && g_nvue)
			*sel = (*sel + g_nrep) % g_nvue;
		else if (k == 1002 || k == 1003)
		{
			*onglet = (*onglet + (k == 1002 ? 1 : 3)) % 4;
			*sel = 0;
			*top = 0;
		}
		else if ((k == '\n' || k == '\r' || k == ' ') && g_nvue)
			return (g_vue[*sel]);
	}
}

static void	b_preparer(int k)
{
	char	path[1300];

	g_bcur = k;
	b_workdir(&g_b[k], path, sizeof(path));
	sh("mkdir -p %s && cp %s/banque/%s/%s/sujet.*.txt %s/ 2>/dev/null; true", q(path), q(g_root), g_b[k].src, g_b[k].name, q(path));
}

static void	b_exercice(int k)
{
	const char	*it[3];
	int			sel;
	int			key;
	int			i;

	b_preparer(k);
	sel = 0;
	while (1)
	{
		cadre_debut();
		b_sujet();
		it[0] = L("Corriger mon code", "Grade my code");
		it[1] = L("Langue du sujet", "Subject language");
		it[2] = L("Retour à la liste", "Back to the list");
		for (i = 0; i < 3; i++)
		{
			printf("  %s%s %s%s", i == sel ? C_AC : "", i == sel ? "❯" : " ", it[i], C_R);
			if (i == 1)
				printf("   %s◀ %s ▶%s", C_B, langue_nom(g_blang), C_R);
			printf("\n");
		}
		printf(L("\n  %s↑ ↓ choisir   ◀ ▶ changer la langue   Entrée valider   Échap retour%s\n",
				"\n  %s↑ ↓ pick   ◀ ▶ change the language   Enter confirm   Esc back%s\n"), C_D, C_R);
		key = touche(0, 0);
		if (key < 0 || key == 27)
			return ;
		if (key == 1000)
			sel = ((sel - g_nrep) % 3 + 3) % 3;
		else if (key == 1001)
			sel = (sel + g_nrep) % 3;
		else if ((key == 1002 || key == 1003) && sel == 1)
			g_blang = (g_blang + (key == 1002 ? 1 : NLANG - 1)) % NLANG;
		else if (key == '\n' || key == '\r' || key == ' ')
		{
			if (sel == 0)
			{
				b_grademe();
				pause_x();
			}
			else if (sel == 1)
				g_blang = (g_blang + 1) % NLANG;
			else
				return ;
		}
	}
}

static int	banque(void)
{
	char	invite[64];
	char	line[400];
	char	*cmd;
	char	*a1;
	char	*a2;

	b_load();
	sh("mkdir -p %s/banque_travail %s/traces", q(g_root), q(g_work));
	g_blang = g_cfg.lang;
	if (g_tty)
	{
		int	onglet;
		int	sel;
		int	top;
		int	k;

		onglet = 0;
		sel = 0;
		top = 0;
		while ((k = b_choisir(&onglet, &sel, &top)) >= 0)
			b_exercice(k);
		save_write();
		return (0);
	}
	b_accueil();
	while (1)
	{
		snprintf(invite, sizeof(invite), "%sbanque%s> ", C_AC, C_R);
		if (!lire_ligne(invite, line, sizeof(line), g_cmd_banque))
			break ;
		cmd = strtok(line, " \t\r\n");
		if (!cmd)
			continue ;
		a1 = strtok(NULL, " \t\r\n");
		a2 = strtok(NULL, " \t\r\n");
		if (!connue(cmd, (const char *const []){"liste", "ls", "cherche", "ouvre", "ouvrir", "grademe", "sujet", "subject",
				"fait", "aide", "help", "accueil", "clear", "quitter", "exit", "quit", "q", NULL})
			&& !(cmd = (char *)suggerer(cmd, g_cmd_banque)))
		{
			printf(L("  %saide%s donne la liste des commandes\n", "  %saide%s gives the list of commands\n"), C_B, C_R);
			continue ;
		}
		if (!strcmp(cmd, "liste") || !strcmp(cmd, "ls"))
		{
			if (a1 && a1[0] >= '0' && a1[0] <= '9')
				b_liste(NULL, atoi(a1), NULL);
			else
				b_liste(a1, a2 ? atoi(a2) : 0, NULL);
		}
		else if (!strcmp(cmd, "cherche"))
			b_liste(NULL, 0, a1 ? a1 : "");
		else if (!strcmp(cmd, "ouvre") || !strcmp(cmd, "ouvrir"))
			b_ouvre(a1);
		else if (!strcmp(cmd, "grademe"))
		{
			b_grademe();
			b_commandes();
		}
		else if (!strcmp(cmd, "sujet") || !strcmp(cmd, "subject"))
		{
			if (code_langue(a1) >= 0)
				g_blang = code_langue(a1);
			b_sujet();
			b_commandes();
		}
		else if (!strcmp(cmd, "fait"))
		{
			int	i;

			g_nvue = 0;
			for (i = 0; i < g_nb; i++)
				if (b_done(&g_b[i]))
					g_vue[g_nvue++] = i;
			b_entete(L("Déjà réussis", "Already passed"));
			for (i = 0; i < g_nvue; i++)
				printf("   %s%3d%s  %s%-22s%s %s\n", C_AC, i + 1, C_R, C_OK, g_b[g_vue[i]].name, C_R, b_srcname(g_b[g_vue[i]].src));
			if (!g_nvue)
				printf(L("   rien pour l'instant\n", "   nothing yet\n"));
			b_commandes();
		}
		else if (!strcmp(cmd, "aide") || !strcmp(cmd, "help"))
			b_aide();
		else if (!strcmp(cmd, "accueil") || !strcmp(cmd, "clear"))
			b_accueil();
		else if (!strcmp(cmd, "quitter") || !strcmp(cmd, "exit") || !strcmp(cmd, "quit") || !strcmp(cmd, "q"))
			break ;
		else
			printf(L("  commande inconnue : %s (aide pour la liste)\n", "  unknown command: %s (aide for the list)\n"), cmd);
	}
	save_write();
	return (0);
}

static int	banque_cli(const char *quoi, const char *src, const char *nom)
{
	char	p[1300];
	int		k;
	int		i;

	b_load();
	sh("mkdir -p %s/banque_travail %s/traces", q(g_root), q(g_work));
	if (!strcmp(quoi, "liste"))
	{
		for (i = 0; i < g_nb; i++)
			printf("B\t%s\t%s\t%d\t%d\t%s\t%d\n", g_b[i].src, g_b[i].name, g_b[i].niv, b_done(&g_b[i]), g_b[i].notion, g_b[i].jour);
		return (0);
	}
	for (k = -1, i = 0; i < g_nb && k < 0; i++)
		if (!strcmp(g_b[i].src, src) && !strcmp(g_b[i].name, nom))
			k = i;
	if (k < 0)
		return (2);
	b_preparer(k);
	if (!strcmp(quoi, "ouvrir"))
	{
		b_workdir(&g_b[k], p, sizeof(p));
		printf("%s\n", p);
		return (0);
	}
	if (!strcmp(quoi, "corriger"))
	{
		b_grademe();
		save_write();
		return (b_done(&g_b[k]) ? 0 : 1);
	}
	return (2);
}

int	main(int ac, char **av)
{
	static char	savedir[1000];
	char		line[40];
	char		*abs;
	int			i;

	srand((unsigned int)(time(NULL) ^ getpid()));
	for (i = 1; i + 1 < ac; i += 2)
	{
		if (!strcmp(av[i], "--racine"))
			snprintf(g_root, sizeof(g_root), "%s", av[i + 1]);
		else if (!strcmp(av[i], "--home"))
			snprintf(g_home, sizeof(g_home), "%s", av[i + 1]);
		else
			break ;
	}
	if (!g_root[0] || !g_home[0])
		die("usage : exam --racine DOSSIER --home DOSSIER");
	abs = realpath(g_root, NULL);
	if (abs && strlen(abs) < sizeof(g_root))
		snprintf(g_root, sizeof(g_root), "%s", abs);
	free(abs);
	snprintf(g_bankdir, sizeof(g_bankdir), "%s/banque/%s", g_root, getenv("TDF_EXAM_BANQUE") && !strcmp(getenv("TDF_EXAM_BANQUE"), "noel") ? "noel" : "exam");
	snprintf(g_work, sizeof(g_work), "%s/exam", g_root);
	snprintf(g_build, sizeof(g_build), "%s/.build", g_work);
	g_color = isatty(1) && !getenv("NO_COLOR");
	g_tty = isatty(0) && isatty(1);
	bank_load();
	choix_load();
	sh("mkdir -p %s %s", q(g_work), q(g_build));
	if (i < ac && !strcmp(av[i], "--generer") && i + 1 < ac)
		return (generate(av[i + 1], ac - i - 2, av + i + 2));
	if (i < ac && !strcmp(av[i], "--verifier") && i + 1 < ac)
		return (check(av[i + 1], ac - i - 2, av + i + 2));
	if (i < ac && !strcmp(av[i], "--liste"))
	{
		for (i = 0; i < g_nbank; i++)
			printf("%d %s %s\n", g_bank[i].level, g_bank[i].prog ? "programme" : "fonction ", g_bank[i].name);
		return (0);
	}
	snprintf(savedir, sizeof(savedir), "%s", g_home);
	g_savedir = savedir;
	save_load();
	if (getenv("TDF_LANGUE_N") && *getenv("TDF_LANGUE_N") >= '0' && *getenv("TDF_LANGUE_N") <= '7')
		g_save.cfg.lang = *getenv("TDF_LANGUE_N") - '0';
	if (g_save.valid == -1)
		printf(L("  %ssauvegarde modifiée à la main : remise à zéro (ancienne copie : save.txt.triche)%s\n", "  %ssave edited by hand: reset (old copy: save.txt.triche)%s\n"), C_KO, C_R);
	g_cfg.lang = g_save.cfg.lang;
	cfg_load();
	if (i < ac && !strcmp(av[i], "--banque"))
		return (banque());
	if (i < ac && !strncmp(av[i], "--banque-", 9))
		return (banque_cli(av[i] + 9, i + 1 < ac ? av[i + 1] : "", i + 2 < ac ? av[i + 2] : ""));
	if (i < ac)
		die(L("La série et la difficulté se règlent maintenant dans le menu : Exam en C › Mode.", "The series and the difficulty are now set in the menu: C exam › Mode."));
	if (state_load())
	{
		printf(L("\n  Une session est en cours (%s, niveau %d). La reprendre ? (o/n) ", "\n  A session is in progress (%s, level %d). Resume it? (y/n) "), g_bank[g_st.exo].name, g_st.level);
		fflush(stdout);
		if (fgets(line, sizeof(line), stdin) && (line[0] == 'n' || line[0] == 'N'))
			g_st.active = 0;
		else
			view_exo();
	}
	if (!g_st.active)
	{
		if (!settings())
			return (0);
		start();
	}
	shell();
	return (0);
}
