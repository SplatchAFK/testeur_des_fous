#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/utsname.h>
#include <sys/stat.h>
#include "fous.h"

const t_badge	g_badges[NBADGE] = {
	{"Libft validée", "Libft validated", "43/43 en local et les 3 boss battus",
		"43/43 locally and the 3 bosses beaten", {80, 230, 140}},
	{"Printf validé", "Printf validated", "ft_printf battu dans le testeur printf",
		"ft_printf beaten in the printf tester", {255, 120, 220}},
	{"Zéro fuite", "Zero leak", "un run complet sans aucune fuite",
		"a full run without a single leak", {120, 200, 255}},
	{"Premier essai", "First try", "tout propre dès le tout premier run",
		"everything clean on the very first run", {255, 215, 0}},
	{"Norme impeccable", "Spotless Norm", "norminette sans aucune erreur",
		"norminette without a single error", {170, 255, 120}},
	{"Marathonien", "Marathoner", "50 runs", "50 runs", {255, 160, 80}},
	{"Noctambule", "Night owl", "un run entre minuit et 5 h", "a run between midnight and 5 am",
		{150, 140, 255}},
	{"Vétéran de la Libft", "Libft veteran", "libft validée, puis printf lancé",
		"libft validated, then printf launched", {255, 200, 120}},
	{"Collectionneur", "Collector", "20 objets possédés", "20 items owned", {200, 160, 255}},
	{"Maître du DLC", "DLC master", "les 21 niveaux du DLC", "all 21 DLC levels", {255, 90, 160}},
	{"Connecté", "Connected", "une sauvegarde rechargée", "a save reloaded", {90, 220, 220}},
	{"Aidant", "Helper", "une trace créée pour « Nous aider »", "a trace made for \"Help us\"",
		{255, 240, 160}},
	{"Calendrier de Noël 2026", "Christmas calendar 2026", "les 25 défis de Noël réussis",
		"all 25 Christmas challenges passed", {230, 70, 80}},
};

int	badge_has(int i)
{
	return (i >= 0 && i < NBADGE && g_save.badges[i] == '1');
}

int	badge_give(int i)
{
	char	tmp[160];

	if (i < 0 || i >= NBADGE || badge_has(i))
		return (0);
	g_save.badges[i] = '1';
	snprintf(tmp, sizeof(tmp), "%s · %s", L(g_badges[i].fr, g_badges[i].en),
		L(g_badges[i].dfr, g_badges[i].den));
	toast(L("NOUVEAU BADGE", "NEW BADGE"), tmp, g_badges[i].c);
	return (1);
}

#ifndef TDF_PRINTF
static int	norm_ok(void)
{
	int	i;

	for (i = 0; i < g_run.naudit; i++)
		if (strstr(g_run.audit[i].label, "norminette"))
			return (g_run.audit[i].st == ST_OK);
	return (0);
}

void	badges_update(int quiet)
{
	int		i;
	int		ok;
	int		leak;
	int		n;
	time_t	t;
	struct tm	*lt;
	char	keep[NBADGE + 1];

	memcpy(keep, g_save.badges, NBADGE);
	keep[NBADGE] = '\0';
	ok = 0;
	leak = 0;
	for (i = 0; i < NFN; i++)
	{
		ok += st_pass(g_run.fn[i].st);
		leak += g_run.fn[i].st == ST_LEAK;
	}
	if (g_run.loaded && ok == NFN && g_save.boss[0] && g_save.boss[1] && g_save.boss[2])
		g_save.badges[0] = '1';
	if (g_run.loaded && ok == NFN && !leak)
		g_save.badges[2] = '1';
	if (g_run.loaded && ok == NFN && g_save.runs == 1)
		g_save.badges[3] = '1';
	if (g_run.loaded && norm_ok())
		g_save.badges[4] = '1';
	if (g_save.runs >= 50)
		g_save.badges[5] = '1';
	t = time(NULL);
	lt = localtime(&t);
	if (g_run.loaded && lt && lt->tm_hour < 5)
		g_save.badges[6] = '1';
	for (n = 0, i = 0; i < g_nitems; i++)
		n += item_owned(i);
	if (n >= 20)
		g_save.badges[8] = '1';
	if (exo_done_count() >= NEXO)
		g_save.badges[9] = '1';
	for (i = 0; i < NBADGE && !quiet; i++)
		if (keep[i] != '1' && g_save.badges[i] == '1')
		{
			g_save.badges[i] = '0';
			badge_give(i);
		}
}
#endif

void	tdf_ouvrir_lien(const char *url)
{
	char	cmd[900];

	if (strchr(url, '\'') || strchr(url, '"'))
		return ;
	snprintf(cmd, sizeof(cmd), "sh -c 'u=\"$1\"; if command -v wslview >/dev/null 2>&1; then wslview \"$u\"; "
		"elif grep -qi microsoft /proc/version 2>/dev/null && command -v cmd.exe >/dev/null 2>&1; then cmd.exe /c start \"\" \"$u\"; "
		"elif [ \"$(uname)\" = Darwin ]; then open \"$u\"; elif command -v xdg-open >/dev/null 2>&1; then xdg-open \"$u\"; fi' sh '%s' "
		"</dev/null >/dev/null 2>&1 &", url);
	if (system(cmd) == -1)
		return ;
}

void	discord_card(int x, int y)
{
	t_rgb	b;
	t_rgb	in;

	b = rgb(88, 101, 242);
	in = mix(theme()->bg, b, 0.2);
	fill(x, y, DISCORD_W, 5, in);
	bgc(in);
	box(x, y, DISCORD_W, 5, b);
	text_at(x + 2, y, rgb(190, 198, 255), L(" DISCORD · 42 NEXT GLOBAL - SERVEUR NON OFFICIEL ", " DISCORD · 42 NEXT GLOBAL - UNOFFICIAL SERVER "));
	text_at(x + 3, y + 1, theme()->text, L("Entraide, bugs, idées : rejoins-nous", "Help, bugs, ideas: join us"));
	text_at(x + 3, y + 2, rgb(255, 255, 255), "◆ " TDF_DISCORD);
	text_at(x + 3, y + 3, rgb(190, 198, 255), L("Lien mort ? Contacte @splatch_afk sur Discord", "Dead link? Contact @splatch_afk on Discord"));
	bgc(theme()->bg);
}

void	discord_line(int y)
{
	int	x;

	x = (term_cols() - 13 - ulen(TDF_DISCORD) - ulen(L("Lien mort ? Contacte @splatch_afk sur Discord", "Dead link? Contact @splatch_afk on Discord"))) / 2;
	at(x < 0 ? 0 : x, y);
	bgc(rgb(88, 101, 242));
	fg(rgb(255, 255, 255));
	out(" DISCORD ");
	bgc(theme()->bg);
	fg(rgb(150, 162, 255));
	out(" " TDF_DISCORD);
	fg(theme()->dim);
	out(" · ");
	out(L("Lien mort ? Contacte @splatch_afk sur Discord", "Dead link? Contact @splatch_afk on Discord"));
}

static void	choisir_langue(void)
{
	int	k;
	int	sel;
	int	i;
	int	x;

	if (getenv("TDF_LANGUE_N") && *getenv("TDF_LANGUE_N") >= '0' && *getenv("TDF_LANGUE_N") <= '7')
	{
		g_save.cfg.lang = *getenv("TDF_LANGUE_N") - '0';
		return ;
	}
	sel = langue_auto();
	cls();
	while (1)
	{
		x = (term_cols() - 30) / 2;
		if (x < 0)
			x = 0;
		center(3, theme()->accent2, "L E   T E S T E U R   D E S   F O U S");
		center(5, theme()->text, "Langue · Language · Idioma · Sprache · Lingua · Dil · Язык");
		for (i = 0; i < NLANG; i++)
		{
			at(x, 8 + i * 2);
			bgc(i == sel ? mix(theme()->bg, theme()->accent, 0.25) : theme()->bg);
			fg(i == sel ? theme()->accent2 : theme()->text);
			outf(" %s %-24s ", i == sel ? "▶" : " ", langue_nom(i));
		}
		bgc(theme()->bg);
		foot_line(x, "▲ ▼   Enter");
		flush();
		k = key_dir(key_read(80));
		if (k == 1000 || k == 1003)
			sel = (sel + NLANG - 1) % NLANG;
		else if (k == 1001 || k == 1002)
			sel = (sel + 1) % NLANG;
		else if (k == '\r' || k == '\n' || k == ' ')
			break ;
	}
	g_save.cfg.lang = sel;
	cls();
}

void	lore_setup(void)
{
	int	k;
	int	sel;
	int	x;

	if (g_save.cfg.lore == 1 || g_save.cfg.lore == 2)
		return ;
	choisir_langue();
	if (getenv("TDF_INTERFACE") && (!strcmp(getenv("TDF_INTERFACE"), "graphique")
			|| !strcmp(getenv("TDF_INTERFACE"), "texte")))
	{
		g_save.cfg.lore = strcmp(getenv("TDF_INTERFACE"), "texte") ? 1 : 2;
		save_write();
		return ;
	}
	sel = 0;
	cls();
	while (1)
	{
		x = (term_cols() - 70) / 2;
		if (x < 0)
			x = 0;
		center(3, theme()->accent2, "L E   T E S T E U R   D E S   F O U S");
		center(5, theme()->text, L("Première fois ici. Une seule question avant de commencer :",
				"First time here. Just one question before we start:"));
		center(7, rgb(255, 215, 120), L("Veux-tu l'histoire (cinématiques et lore) ?",
				"Do you want the story (cutscenes and lore)?"));
		at(x + 6, 10);
		bgc(sel == 0 ? mix(theme()->bg, theme()->accent, 0.25) : theme()->bg);
		fg(sel == 0 ? theme()->accent2 : theme()->text);
		outf(" %s %-56s ", sel == 0 ? "▶" : " ", L("Oui : l'histoire, les cinématiques et les combats",
				"Yes: the story, the cutscenes and the fights"));
		at(x + 6, 12);
		bgc(sel == 1 ? mix(theme()->bg, theme()->accent, 0.25) : theme()->bg);
		fg(sel == 1 ? theme()->accent2 : theme()->text);
		outf(" %s %-56s ", sel == 1 ? "▶" : " ", L("Non : droit au but, sans cinématiques",
				"No: straight to the point, no cutscenes"));
		bgc(theme()->bg);
		text_wrap(x, 15, 19, 70, theme()->dim, L("Ce choix vaut pour toutes les versions du testeur des fous. "
				"Tu peux le changer quand tu veux dans Paramètres › Réglages › Histoire et cinématiques.",
				"This choice applies to every version of the tester. You can change "
				"it anytime in Settings › Settings › Story and cutscenes."));
		foot_line(x, L("▲ ▼ choisir   Entrée : valider", "▲ ▼ pick   Enter: confirm"));
		flush();
		k = key_dir(key_read(80));
		if (k == 1000 || k == 1001)
			sel = !sel;
		else if (k == 'o' || k == 'O' || k == 'y' || k == 'Y')
			sel = 0;
		else if (k == 'n' || k == 'N')
			sel = 1;
		else if (k == '\r' || k == '\n' || k == ' ')
			break ;
	}
	g_save.cfg.lore = sel ? 2 : 1;
	save_write();
	cls();
}

#ifndef TDF_PRINTF
int	game_holy(const char *p, char *why, size_t n)
{
	int	ok;
	int	b;
	int	i;
	int	k;

	if (!strcmp(p, "Libft"))
	{
		for (ok = 0, i = 0; i < NFN; i++)
			ok += st_pass(g_run.fn[i].st);
		b = g_save.boss[0] + g_save.boss[1] + g_save.boss[2];
		if (g_run.loaded && ok == NFN && b == 3)
			return (snprintf(why, n, "%s", L("Validé : 43/43 en local et les 3 boss battus.",
						"Validated: 43/43 locally and the 3 bosses beaten.")), 2);
		k = snprintf(why, n, "%s", L("Ce qui te manque :", "What you still need:"));
		if (!g_run.loaded)
			k += snprintf(why + k, n - k, L(" lance « Relancer les tests » (touche r) (la preuve se fait en local) ;",
					" run \"Run the tests again\" (key r) (proof is made locally);"));
		else if (ok < NFN)
			k += snprintf(why + k, n - k, L(" 43 fonctions propres en local (%d/43 à ce run) ;",
					" 43 clean functions locally (%d/43 this run);"), ok);
		if (b < 3)
			snprintf(why + k, n - k, L(" battre les 3 boss (%d/3).", " beat the 3 bosses (%d/3)."), b);
		return (ok > 0 || b > 0 ? 1 : 0);
	}
	if (!strcmp(p, "Printf"))
	{
		if (badge_has(1))
			return (snprintf(why, n, "%s", L("Validé dans le testeur des fous printf.",
						"Validated in the printf tester.")), 2);
		snprintf(why, n, "%s", L("Ce qui te manque : un passage sans aucun échec avec « Tester mon projet » sur ton ft_printf.",
				"What you still need: a run with no failure with 'Test my project' on your ft_printf."));
		return (0);
	}
	return (-1);
}
#endif

int	tdf_stats_valide(const char *mod)
{
	char	path[700];
	char	l[200];
	char	m[16];
	long	t;
	int		ok;
	int		tot;
	FILE	*f;
	int		v;

	snprintf(path, sizeof(path), "%s/stats.txt", g_savedir);
	f = fopen(path, "r");
	v = 0;
	while (f && fgets(l, sizeof(l), f))
		if ((sscanf(l, "R %ld %15s %d %d", &t, m, &ok, &tot) == 4 && tot > 0 && ok == tot && !strcmp(m, mod))
			|| (sscanf(l, "V %ld %15s", &t, m) == 2 && !strcmp(m, mod)))
			v = 1;
	if (f)
		fclose(f);
	return (v);
}

void	tdf_veteran(void)
{
	static const char	*ids[3] = {"cape_veteran", "casque_veteran", "fam_moulinette"};
	int					i;
	int					neuf;

	if (!tdf_stats_valide("libft") && !badge_has(0))
		return ;
	neuf = 0;
	for (i = 0; i < 3; i++)
		if (item_find(ids[i]) >= 0 && !item_owned(item_find(ids[i])))
		{
			item_own(item_find(ids[i]));
			neuf = 1;
		}
	if (!neuf)
		return ;
	for (i = 0; i < g_ntheme; i++)
		if (!strcmp(g_themes[i].id, "veteran"))
			g_save.themes[i] = '1';
	g_save.titles[NTITLE - 1] = '1';
	toast(L("PRIVILÈGES DU VÉTÉRAN", "VETERAN PERKS"), L("ta Libft est validée : cape, casque, familier Moulinette, thème doré et titre",
			"your Libft is validated: cape, helmet, Moulinette pet, golden theme and title"), rgb(255, 200, 80));
	save_write();
}

static void	badge_wall(void)
{
	char	tmp[200];
	int		i;
	int		x;

	cls();
	while (1)
	{
		x = (term_cols() - 78) / 2;
		if (x < 0)
			x = 0;
		center(1, theme()->accent2, L("B A D G E S", "B A D G E S"));
		for (i = 0; i < NBADGE; i++)
		{
			snprintf(tmp, sizeof(tmp), "%s %s", badge_has(i) ? "★" : "☆", L(g_badges[i].fr, g_badges[i].en));
			text_clip(x + (i % 2) * 40, 3 + (i / 2) * 3, badge_has(i) ? g_badges[i].c : theme()->dim, tmp, 38);
			text_clip(x + 2 + (i % 2) * 40, 4 + (i / 2) * 3, badge_has(i) ? theme()->text : theme()->dim,
				L(g_badges[i].dfr, g_badges[i].den), 36);
		}
		foot_line(x, L("Échap : retour   (vitrine : Profil, touche e)",
				"Esc: back   (showcase: Profile, key e)"));
		flush();
		if (key_read(80) >= 0)
			break ;
	}
	cls();
}

typedef struct s_jalon
{
	const char	*proj[3];
	const char	*mod[3];
	int			exam;
	int			attente;
	int			choix;
}	t_jalon;

typedef struct s_preuve
{
	int		ok;
	int		legacy;
	long	t;
	long	emp;
	int		tests;
	int		rendu;
	int		norme;
	int		git;
	int		meme;
	int		intra;
	char	commit[16];
	char	dir[512];
}	t_preuve;

static const t_jalon	g_jal[8] = {
	{{"Libft", NULL, NULL}, {"libft", NULL, NULL}, 0, 0, 0},
	{{"ft_printf", "get_next_line", "Exam"}, {"printf", "gnl", "exam"}, 1, 0, 0},
	{{"push_swap", NULL, NULL}, {"push_swap", NULL, NULL}, 0, 1, 0},
	{{"Python", NULL, NULL}, {NULL, NULL, NULL}, 2, 1, 0},
	{{NULL, NULL, NULL}, {NULL, NULL, NULL}, 2, 1, 0},
	{{"Rag against the machine", NULL, NULL}, {NULL, NULL, NULL}, 1, 1, 0},
	{{"Treenity", "Agent Smith", NULL}, {NULL, NULL, NULL}, 2, 0, 1},
	{{"ft_resume", "ft_transcendence", NULL}, {NULL, NULL, NULL}, 2, 0, 0},
};

const char	*g_jdef[9] = {"2026-12-12", "2027-01-21", "2027-02-28", "2027-06-14", "2027-10-18",
	"2028-02-07", "2028-07-10", "2028-10-02", "2028-11-01"};

static t_preuve		g_pv[5];

static t_rgb	holy_vert(void)
{
	return (tdf_daltonien() ? rgb(90, 170, 255) : rgb(80, 230, 140));
}

static t_rgb	holy_orange(void)
{
	return (rgb(255, 165, 70));
}

static int	mod_idx(const char *m)
{
	if (!m)
		return (-1);
	if (!strcmp(m, "libft"))
		return (0);
	if (!strcmp(m, "printf"))
		return (1);
	if (!strcmp(m, "gnl"))
		return (2);
	if (!strcmp(m, "exam"))
		return (3);
	if (!strcmp(m, "push_swap"))
		return (4);
	return (-1);
}

static long	holy_empreinte(const char *dir)
{
	char		cmd[1400];
	char		buf[64];
	const char	*r;
	FILE		*o;
	long		v;

	r = getenv("TDF_RACINE");
	if (!r || strchr(dir, '\'') || strchr(r, '\''))
		return (-1);
	snprintf(cmd, sizeof(cmd), "bash -c '. \"$0\"; tdf_empreinte \"$1\"' '%s/moteur/preuves.sh' '%s' 2>/dev/null", r, dir);
	o = popen(cmd, "r");
	if (!o)
		return (-1);
	v = -1;
	if (fgets(buf, sizeof(buf), o) && buf[0] >= '0' && buf[0] <= '9')
		v = atol(buf);
	pclose(o);
	return (v);
}

static void	holy_charger(void)
{
	static const char	*noms[5] = {"libft", "printf", "gnl", "examblanc", "push_swap"};
	char				p[700];
	char				l[1400];
	char				*f[12];
	char				*c;
	FILE				*fp;
	long				t;
	int					n;
	int					k;

	memset(g_pv, 0, sizeof(g_pv));
	snprintf(p, sizeof(p), "%s/preuves.txt", g_savedir);
	fp = fopen(p, "r");
	while (fp && fgets(l, sizeof(l), fp))
	{
		l[strcspn(l, "\r\n")] = '\0';
		n = 0;
		f[n++] = l;
		while (n < 12 && (c = strchr(f[n - 1], '\t')))
		{
			*c = '\0';
			f[n++] = c + 1;
		}
		k = n >= 9 ? mod_idx(f[0]) : -1;
		if (k < 0 || k == 3)
			continue ;
		t = atol(f[2]);
		if (g_pv[k].ok && t < g_pv[k].t)
			continue ;
		g_pv[k].ok = 1;
		g_pv[k].t = t;
		snprintf(g_pv[k].dir, sizeof(g_pv[k].dir), "%s", f[1]);
		g_pv[k].emp = atol(f[3]);
		g_pv[k].tests = atoi(f[4]);
		g_pv[k].rendu = atoi(f[5]);
		g_pv[k].norme = atoi(f[6]);
		g_pv[k].git = atoi(f[7]);
		snprintf(g_pv[k].commit, sizeof(g_pv[k].commit), "%s", f[8]);
	}
	if (fp)
		fclose(fp);
	snprintf(p, sizeof(p), "%s/intra.txt", g_savedir);
	fp = fopen(p, "r");
	while (fp && fgets(l, sizeof(l), fp))
	{
		l[strcspn(l, "\t\r\n")] = '\0';
		if ((k = mod_idx(l)) >= 0)
			g_pv[k].intra = 1;
	}
	if (fp)
		fclose(fp);
	for (k = 0; k < 5; k++)
	{
		if (g_pv[k].ok)
		{
			t = holy_empreinte(g_pv[k].dir);
			g_pv[k].meme = t < 0 ? 2 : t == g_pv[k].emp;
		}
		else
			g_pv[k].legacy = tdf_stats_valide(noms[k]);
	}
}

static void	holy_intra(int k, int oui)
{
	static const char	*noms[5] = {"libft", "printf", "gnl", "exam", "push_swap"};
	char				p[700];
	char				l[200];
	char				out[2000];
	size_t				n;
	FILE				*f;

	snprintf(p, sizeof(p), "%s/intra.txt", g_savedir);
	n = 0;
	out[0] = '\0';
	f = fopen(p, "r");
	while (f && fgets(l, sizeof(l), f))
		if (strncmp(l, noms[k], strlen(noms[k])) || l[strlen(noms[k])] != '\t')
			if (n + strlen(l) < sizeof(out) - 1)
				n += snprintf(out + n, sizeof(out) - n, "%s", l);
	if (f)
		fclose(f);
	if (oui)
		snprintf(out + n, sizeof(out) - n, "%s\t%ld\n", noms[k], (long)time(NULL));
	f = fopen(p, "w");
	if (!f)
		return ;
	fputs(out, f);
	fclose(f);
}

static int	holy_etat(int k)
{
	t_preuve	*v;

	if (k < 0)
		return (-1);
	v = &g_pv[k];
	if (k == 3 && v->legacy)
		return (3);
	if (k != 3 && v->ok && v->tests && v->rendu == 1 && v->norme == 1 && v->git == 3 && v->meme == 1)
		return (3);
	if (v->intra)
		return (4);
	if (k == 3)
		return (0);
	if (!v->ok)
		return (v->legacy ? 2 : 0);
	return (2);
}

static int	holy_teste(int k)
{
	if (k < 0)
		return (-1);
	if (k == 3)
		return (g_pv[3].legacy);
	return (g_pv[k].ok && g_pv[k].tests && g_pv[k].meme == 1);
}

static void	holy_pastille(int k)
{
	int	t;

	t = holy_teste(k);
	if (t < 0)
	{
		outf("  ");
		return ;
	}
	fg(t ? holy_vert() : rgb(255, 85, 85));
	outf("● ");
}

static const char	*holy_libelle(int k)
{
	int	s;

	s = holy_etat(k);
	if (s < 0)
		return (L("sans testeur", "no tester yet"));
	if (s == 3 && g_pv[k].intra)
		return (L("prêt · intra ✓", "ready · intra ✓"));
	if (k == 3 && s < 4)
		return (s == 3 ? L("blanc réussi", "mock passed") : L("à préparer", "to prepare"));
	if (s == 4)
		return (L("validé (intra)", "validated (intra)"));
	if (s == 3)
		return (L("prêt à rendre", "ready to submit"));
	if (s == 0)
		return (L("pas encore testé", "not tested yet"));
	if (!g_pv[k].ok)
		return (L("ancien test OK", "old test OK"));
	if (g_pv[k].meme == 0)
		return (L("à revérifier", "to check again"));
	return (g_pv[k].tests ? L("tests OK", "tests OK") : L("en cours", "in progress"));
}

static int	jalon_etat(int j)
{
	int	i;
	int	s;
	int	r;

	r = g_jal[j].choix ? -1 : 99;
	for (i = 0; i < 3 && g_jal[j].proj[i]; i++)
	{
		s = holy_etat(mod_idx(g_jal[j].mod[i]));
		if (s < 0)
			s = 0;
		if (g_jal[j].choix ? s > r : s < r)
			r = s;
	}
	return (r < 0 || r == 99 ? 0 : r);
}

static t_rgb	holy_col(int st)
{
	if (st == 4)
		return (tdf_daltonien() ? rgb(200, 140, 255) : rgb(90, 170, 255));
	if (st == 3)
		return (holy_vert());
	if (st == 2)
		return (holy_orange());
	return (rgb(110, 116, 140));
}

static void	holy_dates(char d[9][12], long *jr)
{
	t_ech	e[12];
	char	pre[24];
	int		n;
	int		i;
	int		k;

	n = tdf_echeances(e, 12);
	for (k = 0; k < 9; k++)
	{
		snprintf(d[k], 12, "%s", g_jdef[k]);
		jr[k] = -100000;
		snprintf(pre, sizeof(pre), "Milestone %d", k + 1);
		for (i = 0; i < n; i++)
			if (k < 8 ? (!strncmp(e[i].nom, pre, strlen(pre)) && !isdigit((unsigned char)e[i].nom[strlen(pre)]))
				: (!strncmp(e[i].nom, "Fin", 3) || !strncmp(e[i].nom, "End", 3)))
			{
				snprintf(d[k], 12, "%s", e[i].date);
				jr[k] = e[i].jours;
				break ;
			}
	}
}

static int	holy_np(int j)
{
	int	n;

	n = 0;
	while (n < 3 && g_jal[j].proj[n])
		n++;
	return (n);
}

static int	holy_preuve(int x, int y, int ok, const char *txt)
{
	t_rgb	c;

	c = ok == 1 ? holy_vert() : (ok == 0 ? holy_orange() : theme()->dim);
	at(x, y);
	fg(c);
	outf("%s ", ok == 1 ? "✓" : (ok == 0 ? "✗" : "·"));
	text_clip(x + 2, y, ok == 1 ? theme()->text : c, txt, 36);
	return (y + 1);
}

static const char	*holy_manque(t_preuve *v)
{
	if (!v->tests)
		return (L("Relance « Tester mon projet » jusqu'à zéro échec.", "Run 'Test my project' again until zero failures."));
	if (v->meme == 0)
		return (L("Ton code a changé depuis le test : relance « Tester mon projet ».", "Your code changed since the test: run 'Test my project' again."));
	if (v->rendu == 0)
		return (L("Corrige le rendu : « Revoir la dernière tentative » montre ce qui cloche.", "Fix the submission: 'Review the last attempt' shows what is wrong."));
	if (v->rendu == 2)
		return (L("Rendu pas vérifié : coche l'audit dans les options du test, puis relance.", "Submission not checked: tick the audit in the test options, then run again."));
	if (v->norme == 0)
		return (L("Corrige les erreurs de norminette, puis relance.", "Fix the norminette errors, then run again."));
	if (v->norme == 2)
		return (L("Norminette introuvable : Paramètres › Installer la norminette.", "Norminette not found: Settings › Install the norminette."));
	if (v->git == 0)
		return (L("Ce dossier n'est pas un dépôt git : la moulinette ne verra rien.", "This folder is not a git repository: the moulinette will see nothing."));
	if (v->git == 1)
		return (L("Des fichiers ne sont pas commités : git add, git commit, puis git push.", "Some files are not committed: git add, git commit, then git push."));
	if (v->git == 2)
		return (L("Ton dernier commit n'est pas poussé : git push.", "Your last commit is not pushed: git push."));
	if (v->meme == 2)
		return (L("Impossible de comparer ton code avec celui du test.", "Cannot compare your code with the tested one."));
	return (L("Tout est prêt. Après la moulinette, Entrée : « validé sur l'intra ».", "All ready. After the moulinette, Enter: 'validated on the intra'."));
}

static void	holy_panneau(int x, int y, int j, int p)
{
	char		tmp[400];
	t_preuve	*v;
	struct tm	*tm;
	time_t		tt;
	int			k;

	if (p >= holy_np(j))
		return ;
	k = mod_idx(g_jal[j].mod[p]);
	snprintf(tmp, sizeof(tmp), L("PREUVES · %s", "PROOFS · %s"), g_jal[j].proj[p]);
	text_clip(x, y++, theme()->accent2, tmp, 38);
	if (k >= 0)
	{
		at(x, y);
		holy_pastille(k);
		text_clip(x + 2, y++, holy_teste(k) ? holy_vert() : rgb(255, 85, 85), holy_teste(k)
			? L("Validé par le testeur des fous", "Validated by the testeur des fous")
			: L("À retester avec le testeur des fous", "To test again with the testeur des fous"), 36);
	}
	if (k < 0)
	{
		text_wrap(x, y, y + 5, 38, theme()->dim, L("Pas encore de testeur des fous pour ce projet. Il arrivera avec l'avancée des créateurs du testeur.",
				"No testeur des fous for this project yet. It will come as the tester's creators move forward."));
		return ;
	}
	v = &g_pv[k];
	if (k == 3)
	{
		y = holy_preuve(x, y, v->legacy ? 1 : 2, L("Examen blanc réussi (100/100, sans aide)", "Mock exam passed (100/100, no help)"));
		y = holy_preuve(x, y, v->intra ? 1 : 2, L("Validé sur l'intra (Entrée)", "Validated on the intra (Enter)"));
		text_wrap(x, y + 1, y + 9, 38, theme()->accent, L("Dans le testeur : menu › Exam en C › examen blanc de 3 h. Réussis les 4 niveaux sans aide : même format que l'exam de la milestone 2. Ensuite, inscris-toi au vrai exam sur l'intra (le vendredi) et déclare-le ici avec Entrée.",
				"In the tester: menu › C exam › 3-hour mock exam. Pass the 4 levels with no help: same format as the milestone 2 exam. Then sign up for the real exam on the intra (on Friday) and declare it here with Enter."));
		return ;
	}
	if (!v->ok)
	{
		text_wrap(x, y, y + 5, 38, theme()->text, v->legacy
			? L("Tests OK avant la 3.6. Relance « Tester mon projet » pour enregistrer les preuves (rendu, norminette, git, empreinte).",
				"Tests OK before 3.6. Run 'Test my project' again to record the proofs (submission, norminette, git, fingerprint).")
			: L("Pas encore testé : lance « Tester mon projet » sur ton dossier.", "Not tested yet: run 'Test my project' on your folder."));
		y += 4;
	}
	else
	{
		y = holy_preuve(x, y, v->tests, L("Tests complets, zéro échec", "Full tests, zero failure"));
		y = holy_preuve(x, y, v->rendu == 2 ? 2 : v->rendu, v->rendu == 2 ? L("Rendu pas vérifié", "Submission not checked")
				: L("Rendu conforme au sujet", "Submission matches the subject"));
		y = holy_preuve(x, y, v->norme == 2 ? 2 : v->norme, v->norme == 2 ? L("Norminette absente", "Norminette missing")
				: L("Norminette", "Norminette"));
		if (v->git == 3)
			snprintf(tmp, sizeof(tmp), L("Commité et poussé (%s)", "Committed and pushed (%s)"), v->commit);
		else
			snprintf(tmp, sizeof(tmp), "%s", v->git == 2 ? L("Commité, pas poussé", "Committed, not pushed")
				: (v->git == 1 ? L("Fichiers pas commités", "Files not committed") : L("Pas un dépôt git", "Not a git repository")));
		y = holy_preuve(x, y, v->git == 3, tmp);
		y = holy_preuve(x, y, v->meme == 2 ? 2 : v->meme, v->meme == 0 ? L("Code modifié depuis le test", "Code changed since the test")
				: L("Code identique à celui testé", "Same code as the tested one"));
		tt = (time_t)v->t;
		tm = localtime(&tt);
		if (tm)
		{
			snprintf(tmp, sizeof(tmp), L("Testé le %02d/%02d à %02dh%02d", "Tested on %02d/%02d at %02d:%02d"),
				tm->tm_mday, tm->tm_mon + 1, tm->tm_hour, tm->tm_min);
			text_clip(x, y++, theme()->dim, tmp, 38);
		}
		text_clip(x, y++, theme()->dim, v->dir, 38);
	}
	y = holy_preuve(x, y, v->intra ? 1 : 2, L("Validé sur l'intra (Entrée)", "Validated on the intra (Enter)"));
	if (!v->intra)
		text_wrap(x, y + 1, y + 4, 38, theme()->accent, v->ok ? holy_manque(v)
			: L("Ensuite, la liste des preuves s'affiche ici.", "Then the list of proofs shows here."));
}

static void	holy_legende(int x, int y)
{
	static const int	st[4] = {0, 2, 3, 4};
	const char			*lb[4];
	int					i;

	lb[0] = L("pas testé", "not tested");
	lb[1] = L("en cours ou à revérifier", "in progress or to check");
	lb[2] = L("prêt à rendre", "ready to submit");
	lb[3] = L("intra seulement", "intra only");
	at(x, y);
	for (i = 0; i < 4; i++)
	{
		fg(holy_col(st[i]));
		outf("◆ ");
		fg(theme()->dim);
		outf("%s   ", lb[i]);
	}
	at(x, y + 1);
	fg(holy_vert());
	outf("● ");
	fg(theme()->dim);
	outf("%s   ", L("validé par le testeur des fous", "validated by the testeur des fous"));
	fg(rgb(255, 85, 85));
	outf("● ");
	fg(theme()->dim);
	outf("%s", L("à retester", "to test again"));
}

static void	holy_declarer(int k, const char *nom)
{
	const char	*it[2];
	char		titre[120];
	int			sel;
	int			r;

	snprintf(titre, sizeof(titre), "%s", nom);
	it[0] = g_pv[k].intra ? L("Retirer|Il n'est plus marqué validé sur l'intra.", "Remove|It is no longer marked validated on the intra.")
		: L("Oui, validé sur l'intra|La moulinette et les corrections l'ont validé.", "Yes, validated on the intra|The moulinette and the gradings validated it.");
	it[1] = L("Annuler|", "Cancel|");
	sel = 1;
	r = tdf_list_menu(titre, it, 2, &sel, L("Seul l'intra fait foi : le testeur ne peut pas le vérifier, c'est toi qui le déclares.",
			"Only the intra counts: the tester cannot check it, you declare it."));
	if (r == 0)
		holy_intra(k, !g_pv[k].intra);
	holy_charger();
	cls();
}

void	screen_holy(void)
{
	static int	j;
	static int	p;
	char		d[9][12];
	long		jr[9];
	char		tmp[300];
	int			i;
	int			k;
	int			x;
	int			y;
	int			np;
	int			prets;

	holy_charger();
	holy_dates(d, jr);
	cls();
	while (1)
	{
		x = (term_cols() - 78) / 2;
		if (x < 0)
			x = 0;
		np = holy_np(j);
		if (p >= np)
			p = 0;
		bgc(theme()->bg);
		frame();
		center(1, theme()->accent2, L("H O L Y G R A P H   ·   4 2   N E X T", "H O L Y G R A P H   ·   4 2   N E X T"));
		for (prets = 0, k = 0; k < 5; k++)
			prets += k != 3 && holy_etat(k) == 3;
		snprintf(tmp, sizeof(tmp), L("Common Core · 8 milestones · fin le %.2s/%.2s/%.4s · %d/%d projets prêts",
				"Common Core · 8 milestones · ends %.2s/%.2s/%.4s · %d/%d projects ready"), d[8] + 8, d[8] + 5, d[8], prets, 4);
		center(2, theme()->dim, tmp);
		for (k = 0; k < 8; k++)
		{
			at(x + 2 + k * 10, 4);
			if (k == j)
			{
				bgc(mix(theme()->bg, holy_col(jalon_etat(k)), 0.55));
				fg(rgb(255, 255, 255));
			}
			else
				fg(holy_col(jalon_etat(k)));
			outf(" M%d ", k + 1);
			bgc(theme()->bg);
			if (k < 7)
			{
				fg(theme()->dim);
				outf("──────");
			}
			at(x + 2 + k * 10, 5);
			fg(k == j ? theme()->text : theme()->dim);
			outf("%.2s/%.2s", d[k] + 8, d[k] + 5);
		}
		k = snprintf(tmp, sizeof(tmp), L("MILESTONE %d · %.2s/%.2s/%.4s", "MILESTONE %d · %.2s/%.2s/%.4s"), j + 1, d[j] + 8, d[j] + 5, d[j]);
		if (jr[j] > -100000)
			k += snprintf(tmp + k, sizeof(tmp) - k, jr[j] >= 0 ? L(" · J-%ld", " · D-%ld") : L(" · passée", " · past"), jr[j]);
		text_clip(x, 7, theme()->accent2, tmp, 78);
		if (g_jal[j].attente)
			text_clip(x + ulen(tmp) + 2, 7, holy_orange(), L("projets en attente du nouveau LMS (7/12)", "projects pending the new LMS (12/7)"), 76 - ulen(tmp));
		y = 9;
		for (i = 0; i < np; i++)
		{
			k = mod_idx(g_jal[j].mod[i]);
			at(x, y);
			if (i == p)
				bgc(mix(theme()->bg, holy_col(holy_etat(k)), 0.25));
			fg(holy_col(holy_etat(k)));
			outf(" %s %s %-14.14s ", i == p ? "▶" : " ", holy_etat(k) >= 3 ? "◆" : "◇", g_jal[j].proj[i]);
			holy_pastille(k);
			bgc(theme()->bg);
			text_clip(x + 22, y++, holy_col(holy_etat(k)), holy_libelle(k), 16);
		}
		if (!np)
			text_clip(x + 1, y++, theme()->dim, L("Projets en attente du nouveau LMS.", "Projects pending the new LMS."), 36);
		y++;
		if (g_jal[j].choix)
		{
			text_wrap(x + 1, y, y + 2, 36, theme()->dim, L("Au moins l'un des deux, les deux sont possibles.", "At least one of the two, both are possible."));
			y += 2;
		}
		text_wrap(x + 1, y, y + 3, 36, theme()->dim, g_jal[j].exam == 1 && j == 1
			? L("L'exam fait partie de la milestone : choisis « Exam » pour t'y préparer dans le testeur.", "The exam is part of the milestone: pick 'Exam' to prepare for it in the tester.")
			: g_jal[j].exam == 1
			? L("Exam : à réussir sur l'intra. Le testeur n'a pas encore d'examen blanc pour celui-ci.", "Exam: to pass on the intra. The tester has no mock exam for it yet.")
			: (g_jal[j].exam == 0 ? L("Pas d'exam dans cette milestone.", "No exam in this milestone.")
				: L("Exam : en attente du nouveau LMS.", "Exam: pending the new LMS.")));
		holy_panneau(x + 40, 9, j, p);
		holy_legende(x, term_rows() - 4);
		foot_line(x, L("◀ ▶ milestone   ▲ ▼ projet   Entrée : validé sur l'intra   b : badges   Échap : retour",
				"◀ ▶ milestone   ▲ ▼ project   Enter: validated on the intra   b: badges   Esc: back"));
		flush();
		k = key_dir(key_read(60));
		if (key_quit(k) || k == 127 || k == 8)
			break ;
		if (k == 1003 || k == 1002)
		{
			j = (j + (k == 1002 ? 1 : 7)) % 8;
			p = 0;
			cls();
		}
		else if ((k == 1000 || k == 1001) && np)
			p = (p + (k == 1001 ? 1 : np - 1)) % np;
		else if ((k == '\r' || k == '\n') && np && mod_idx(g_jal[j].mod[p]) >= 0)
			holy_declarer(mod_idx(g_jal[j].mod[p]), g_jal[j].proj[p]);
		else if (k == 'b')
			badge_wall();
	}
	cls();
}

#ifndef TDF_PRINTF
void	game_trace(void *fp)
{
	FILE	*f;
	int		i;
	int		j;

	f = fp;
	if (!g_run.loaded)
		fprintf(f, "aucun test lancé pendant cette session\n");
	for (i = 0; g_run.loaded && i < NFN; i++)
	{
		fprintf(f, "ft_%-14s %s\n", g_fn_name[i], st_label(g_run.fn[i].st));
		for (j = 0; j < g_run.fn[i].nd; j++)
			fprintf(f, "    %s\n", g_run.fn[i].detail[j]);
	}
	for (i = 0; i < g_run.naudit; i++)
		fprintf(f, "audit : %s · %s · %s\n", st_label(g_run.audit[i].st), g_run.audit[i].label,
			g_run.audit[i].detail);
}
#endif

static int	trace_write(char *path, size_t n)
{
	FILE			*f;
	struct utsname	u;
	time_t			t;
	char			dir[600];


	snprintf(dir, sizeof(dir), "%s/trace", getenv("TDF_RACINE") ? getenv("TDF_RACINE") : (g_tester_dir ? g_tester_dir : "."));
	mkdir(dir, 0755);
	snprintf(path, n, "%s/trace_%s.txt", dir, TDF_GAME);
	f = fopen(path, "w");
	if (!f)
		return (-1);
	t = time(NULL);
	uname(&u);
	fprintf(f, "Le testeur des fous · trace · version %s v%s\n", TDF_GAME, TDF_VERSION);
	fprintf(f, "date : %s", ctime(&t));
	fprintf(f, "système : %s %s %s\n", u.sysname, u.release, u.machine);
	fprintf(f, "aide : %d/2 · anim : %d · langue : %s\n", g_save.cfg.help, g_save.cfg.anim,
		langue_code(g_save.cfg.lang));
	fprintf(f, "(aucun code, aucun login : seulement les résultats des tests)\n\n");
	game_trace(f);
	fclose(f);
	return (0);
}

void	screen_help_us(void)
{
	char	path[600];
	char	faite[700];
	int		x;
	int		k;
	int		y;

	faite[0] = '\0';
	cls();
	while (1)
	{
		x = (term_cols() - 76) / 2;
		if (x < 0)
			x = 0;
		center(1, theme()->accent2, L("N O U S   A I D E R", "H E L P   U S"));
		y = 3;
		y = text_wrap(x, y, y + 3, 76, theme()->text, L("Le testeur des fous s'améliore grâce à vous. Que tes tests passent ou non, "
				"ta trace aide à trouver les faux positifs, les cas oubliés et les bugs du testeur.",
				"The testeur des fous gets better thanks to you. Whether your tests pass or not, your trace "
				"helps find false positives, missing cases and tester bugs.")) + 1;
		text_at(x, y++, theme()->accent, L("Comment faire", "How"));
		text_at(x, y++, theme()->text, L("1. Appuie sur t : le testeur crée ta trace dans ton dossier personnel.",
				"1. Press t: the tester writes your trace in your home folder."));
		text_at(x, y++, theme()->text, L("2. Envoie-la en message privé à @splatch_afk (serveur 42 Next).",
				"2. Send it as a direct message to @splatch_afk (42 Next server)."));
		text_at(x, y++, theme()->text, L("   Ou dépose-la sur le Discord des fous : " TDF_DISCORD,
				"   Or drop it on the fous Discord: " TDF_DISCORD));
		text_at(x, y++, theme()->dim, L("Lien mort ? Contacte @splatch_afk sur Discord", "Dead link? Contact @splatch_afk on Discord"));
		text_at(x, y++, theme()->text, L("3. Ajoute ce que tu veux : conseils, suggestions, idées, tout est pris.",
				"3. Add anything: advice, suggestions, ideas, everything is welcome."));
		y++;
		y = text_wrap(x, y, y + 4, 76, theme()->dim, L("La trace ne contient ni ton code, ni ton login : seulement les "
				"résultats des tests, la version du testeur et ton système. Le testeur n'envoie rien sur internet : "
				"c'est toi qui choisis de l'envoyer.", "The trace holds neither your code nor your login: only test results, "
				"the tester version and your system. The tester sends nothing over the internet: you choose to send it."));
		if (faite[0])
		{
			y++;
			text_at(x, y++, rgb(80, 230, 140), L("✓ TRACE CRÉÉE", "✓ TRACE CREATED"));
			y = text_wrap(x, y, y + 3, 76, theme()->text, faite);
			text_at(x, y, theme()->dim, L("Envoie ce fichier à @splatch_afk sur Discord.", "Send this file to @splatch_afk on Discord."));
		}
		foot_line(x, L("t : créer ma trace   Échap : retour",
				"t: create my trace   Esc: back"));
		flush();
		k = key_read(80);
		if (key_quit(k))
			break ;
		if (k == 't' || k == 'T')
		{
			if (trace_write(path, sizeof(path)) == 0)
			{
				snprintf(faite, sizeof(faite), "%s", path);
				toast(L("TRACE CRÉÉE", "TRACE CREATED"), path, rgb(80, 230, 140));
				badge_give(11);
				save_write();
			}
			else
				toast(L("ÉCHEC", "FAILED"), L("impossible d'écrire la trace", "could not write the trace"),
					rgb(255, 90, 100));
			cls();
		}
	}
	cls();
}

t_rgb	pseudo_color(void)
{
	if (g_save.pcol > 0 && g_save.pcol < 10)
		return (g_swatch[g_save.pcol]);
	return (theme()->accent2);
}

static void	vitrine_next(int slot, int d)
{
	int	v;
	int	n;

	v = g_save.vitrine[slot];
	for (n = 0; n <= NBADGE + 1; n++)
	{
		v += d;
		if (v < -1)
			v = NBADGE - 1;
		if (v >= NBADGE)
			v = -1;
		if (v == -1 || badge_has(v))
			break ;
	}
	g_save.vitrine[slot] = v;
}

void	screen_profile_edit(void)
{
	static int	row;
	const char	*lab[6];
	char		buf[120];
	int			k;
	int			i;
	int			x;

	cls();
	while (1)
	{
		lab[0] = L("Bio", "Bio");
		lab[1] = L("Couleur du pseudo", "Name color");
		lab[2] = L("Vitrine 1", "Showcase 1");
		lab[3] = L("Vitrine 2", "Showcase 2");
		lab[4] = L("Vitrine 3", "Showcase 3");
		lab[5] = L("Bannière et photo", "Banner and picture");
		x = (term_cols() - 76) / 2;
		if (x < 0)
			x = 0;
		bgc(theme()->bg);
		frame();
		center(1, theme()->accent2, L("M O N   P R O F I L", "M Y   P R O F I L E"));
		text_at(x, 3, pseudo_color(), g_save.login);
		text_clip(x, 4, theme()->dim, g_save.bio[0] ? g_save.bio : L("(pas de bio)", "(no bio)"), 76);
		for (i = 0; i < 6; i++)
		{
			at(x, 6 + i * 2);
			if (i == row)
				bgc(mix(theme()->bg, theme()->accent, 0.2));
			fg(theme()->text);
			outf(" %s %-22s", i == row ? "▶" : " ", lab[i]);
			fg(theme()->accent);
			if (i == 0)
				outf("%.40s%s  (Entrée)", g_save.bio, strlen(g_save.bio) > 40 ? "…" : "");
			else if (i == 1)
			{
				fg(pseudo_color());
				outf("◀ %s ▶", g_save.pcol ? "■■■" : L("thème", "theme"));
			}
			else if (i <= 4)
				outf("◀ %s ▶", g_save.vitrine[i - 2] < 0 ? L("(vide)", "(empty)")
					: L(g_badges[g_save.vitrine[i - 2]].fr, g_badges[g_save.vitrine[i - 2]].en));
			else
				outf("%s", L("(Entrée : choisir une image)", "(Enter: pick an image)"));
			outf("   ");
			bgc(theme()->bg);
		}
		foot_line(x, L("▲ ▼ choisir   ◀ ▶ changer   Entrée : modifier   Échap : retour",
				"▲ ▼ pick   ◀ ▶ change   Enter: edit   Esc: back"));
		flush();
		k = key_dir(key_read(60));
		if (key_quit(k) || k == 127 || k == 8)
			break ;
		if (k == 1000)
			row = (row + 5) % 6;
		else if (k == 1001)
			row = (row + 1) % 6;
		else if ((k == 1002 || k == 1003) && row == 1)
			g_save.pcol = (g_save.pcol + 10 + (k == 1002 ? 1 : -1)) % 10;
		else if ((k == 1002 || k == 1003) && row >= 2 && row <= 4)
			vitrine_next(row - 2, k == 1002 ? 1 : -1);
		else if ((k == '\r' || k == '\n' || k == ' ') && row == 0)
		{
			snprintf(buf, sizeof(buf), "%s", g_save.bio);
			if (ask_text(L("Ta bio (80 caractères)", "Your bio (80 characters)"),
					L("Une phrase qui te ressemble.", "A sentence that sounds like you."), buf, 81))
				save_set_bio(buf);
		}
		else if ((k == '\r' || k == '\n' || k == ' ') && row == 5)
			screen_images();
		else
			continue ;
		save_write();
		cls();
	}
	cls();
}
