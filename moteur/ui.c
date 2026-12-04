#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "fous.h"

void	foot_line(int x, const char *s)
{
	text_clip(x, term_rows() - 1, theme()->dim, s, term_cols() - x - 1);
}

void	avatar_panel(int x, int y, const t_look *lk, int title, long t)
{
	t_canvas	cv;
	char		tmp[120];
	char		tn[80];
	int			lv;

	t_rgb		cc;

	cv_init(&cv, 28, 32);
	avatar_draw(&cv, 0, 0, lk, t);
	cv_print(&cv, x, y, theme()->bg);
	cv_free(&cv);
	if (perso_couleur_cadre(PC_CADRE, &cc))
		box(x - 2, y - 1, 32, 22, cc);
	snprintf(tmp, sizeof(tmp), "%s%s", perso_embleme(), g_save.login);
	text_at(x, y + 16, pseudo_color(), tmp);
	title_name(title, tn, sizeof(tn));
	snprintf(tmp, sizeof(tmp), "« %.24s »", tn);
	text_at(x, y + 17, theme()->dim, tmp);
	lv = level_of(g_save.xp);
	snprintf(tmp, sizeof(tmp), L("Niveau %d", "Level %d"), lv);
	text_at(x, y + 18, theme()->text, tmp);
	bar(x + 10, y + 18, 18, (g_save.xp - xp_for(lv)) / (double)(xp_for(lv + 1) - xp_for(lv)),
		theme()->accent, theme()->accent2);
	snprintf(tmp, sizeof(tmp), "%ld ◈", g_save.octets);
	text_at(x + 28 - ulen(tmp), y + 16, rgb(255, 215, 0), tmp);
	text_clip(x, y + 19, theme()->accent2, tdf_rang(lv, tn, sizeof(tn)), 30);
}

#ifndef TDF_PRINTF
int	screen_menu(void)
{
	static int	sel;
	const char	*items[14];
	int			n;
	int			k;
	int			i;
	int			x;
	int			y;
	long		t;
	char		tmp[200];

	n = 0;
	items[n++] = L("Tester                  (r)", "Test                    (r)");
	items[n++] = L("Chevalier", "Knight");
	items[n++] = L("Lore", "Lore");
	items[n++] = L("Stats", "Stats");
	items[n++] = L("Paramètres", "Settings");
	items[n++] = L("Quitter", "Quit");
	cls();
	while (1)
	{
		t = now_ms();
		x = (term_cols() - 78) / 2;
		if (x < 0)
			x = 0;
		y = (term_rows() - 22) / 2;
		if (y < 0)
			y = 0;
		bgc(theme()->bg);
		frame();
		avatar_panel(x, y + 1, &g_save.look, g_save.title, t);
		at(x + 34, y + 1);
		for (i = 0; "LE TESTEUR DES FOUS"[i]; i++)
		{
			fg(hue(i / 30.0));
			outf("%c", "LE TESTEUR DES FOUS"[i]);
		}
		text_at(x + 34 + 20, y + 1, theme()->dim, "v" TDF_VERSION);
		text_at(x + 34, y + 2, theme()->dim, L("Libft · créé et vibe-codé par Splatch",
				"Libft · created and vibe-coded by Splatch"));
		for (i = 0; i < n; i++)
		{
			at(x + 34, y + 4 + i * 2);
			if (i == sel)
			{
				bgc(mix(theme()->bg, theme()->accent, 0.22));
				fg(theme()->accent2);
				outf(" %s %-34s ", tdf_curseur(), items[i]);
				bgc(theme()->bg);
			}
			else
			{
				fg(i == 0 ? theme()->accent : theme()->text);
				outf("   %-34s ", items[i]);
			}
		}
		for (k = 0, i = 0; i < NFN; i++)
			k += st_pass(g_run.fn[i].st);
		snprintf(tmp, sizeof(tmp), L("test : %d/43 · boss %d/3 · entr. %d/21",
				"test: %d/43 · boss %d/3 · train %d/21"), k,
			g_save.boss[0] + g_save.boss[1] + g_save.boss[2],
			exo_done_count());
		text_at(x + 34, y + 5 + n * 2, theme()->dim, tmp);
		tdf_menu_aide(x + 34, y + 7 + n * 2, sel);
		flush();
		k = key_dir(key_read(40));
		if (k == 1000)
			sel = (sel + n - 1) % n;
		else if (k == 1001)
			sel = (sel + 1) % n;
		else if (k == '\r' || k == '\n' || k == ' ')
		{
			cls();
			return (sel);
		}
		else if (k == 'r' || k == 'R')
		{
			cls();
			return (100);
		}
		else if (key_quit(k))
			sel = n - 1;
	}
}

extern const int			g_fou_petit_w;
extern const int			g_fou_petit_h;
extern const char *const	g_fou_petit_txt[];
extern const unsigned char	g_fou_petit_rgb[][30][3];

static double	g_phase = -1000.0;

static t_rgb	lumiere(int x, int y, int r, int g, int b)
{
	double	p;
	double	k;

	p = (x + y * 0.6) - g_phase;
	k = 0.85 * exp(-(p * p) / 40.0) * 0.75;
	if (k < 0.02)
		return (rgb(r, g, b));
	return (rgb((int)(r + (perso_vague(x).r - r) * k), (int)(g + (perso_vague(x).g - g) * k), (int)(b + (perso_vague(x).b - b) * k)));
}

static void	fou_petit(int x, int y)
{
	const unsigned char	*h;
	const unsigned char	*b;
	t_rgb				ch;
	t_rgb				cb;
	int					r;
	int					c;
	const unsigned char	(*fb)[30][2][4];

	fb = anim_off() || tdf_correction(NULL, 0) ? tdf_fou_bloc() : tdf_fou_bloc_anim(now_ms());
	for (r = 0; r < g_fou_bloc_h; r++)
	{
		at(x, y + r);
		for (c = 0; c < g_fou_bloc_w; c++)
		{
			h = fb[r][c][0];
			b = fb[r][c][1];
			ch = perso_fou(rgb(h[0], h[1], h[2]));
			cb = perso_fou(rgb(b[0], b[1], b[2]));
			bgc(b[3] && h[3] ? lumiere(x + c, y + r, cb.r, cb.g, cb.b) : theme()->bg);
			if (h[3])
			{
				fg(lumiere(x + c, y + r, ch.r, ch.g, ch.b));
				out("▀");
			}
			else if (b[3])
			{
				fg(lumiere(x + c, y + r, cb.r, cb.g, cb.b));
				out("▄");
			}
			else
				out(" ");
		}
		bgc(theme()->bg);
	}
}

static void	titre_passe(int x, int y, const char *mot, int ombre)
{
	const char	*l;
	const char	*s;
	int			st;
	int			r;
	int			i;
	int			dx;

	st = perso_val(PC_TITRE);
	for (r = 0; r < 5; r++)
	{
		dx = 0;
		for (s = mot; *s; s++)
		{
			l = entete_police(*s, r);
			for (i = 0; l[i]; i++, dx++)
			{
				if (l[i] != '#')
					continue ;
				at(x + dx + (st == 1 ? (4 - r) / 2 : 0) + ombre, y + r + ombre);
				fg(ombre ? mix(theme()->bg, rgb(0, 0, 0), 0.6)
					: lumiere(x + dx, y + r, 100 + 60 * dx / 44, 200, 238 - 40 * dx / 44));
				out(st == 3 && !ombre ? "▓" : "█");
			}
			dx++;
		}
	}
}

static void	titre_bloc(int x, int y, const char *mot, long t)
{
	(void)t;
	if (perso_val(PC_TITRE) == 2)
		titre_passe(x, y, mot, 1);
	titre_passe(x, y, mot, 0);
}

static void	label_of_item(const char *item, char *b, size_t n)
{
	size_t	l;

	if (item[0] == '!')
		item++;
	l = strcspn(item, "|");
	if (l >= n)
		l = n - 1;
	memcpy(b, item, l);
	b[l] = '\0';
}

typedef struct s_mu
{
	const char	*items[24];
	char		lab[24][200];
	const char	*act[24];
	char		chemin[24][600];
	int			n;
}	t_mu;

static void	mu_ajouter(t_mu *m, const char *act, const char *lab, const char *chemin)
{
	if (m->n >= 24)
		return ;
	snprintf(m->lab[m->n], sizeof(m->lab[0]), "%s", lab);
	m->items[m->n] = m->lab[m->n];
	m->act[m->n] = act;
	snprintf(m->chemin[m->n], sizeof(m->chemin[0]), "%s", chemin ? chemin : "");
	m->n++;
}

static void	parch_manuels(const char **lb)
{
	int	t;

	t = tdf_correction_type();
	if (t == 1)
	{
		lb[0] = L("memmove et chevauchement", "memmove and overlap");
		lb[1] = L("Libérations dans split", "Frees in split");
		lb[2] = L("lstclear sans fuite", "lstclear without leaks");
	}
	else if (t == 2)
	{
		lb[0] = L("va_start, va_arg, va_end", "va_start, va_arg, va_end");
		lb[1] = L("%p et le cas NULL", "%p and the NULL case");
		lb[2] = L("Valeur de retour", "Return value");
	}
	else if (t == 3)
	{
		lb[0] = L("Rôle de la statique", "Role of the static");
		lb[1] = L("BUFFER_SIZE 1 et géant", "BUFFER_SIZE 1 and huge");
		lb[2] = L("Lecture de l'entrée std", "Reading standard input");
	}
	else
	{
		lb[0] = L("Explications du corrigé", "The student's explanations");
		lb[1] = L("Cas limites discutés", "Edge cases discussed");
		lb[2] = L("Choix justifiés", "Choices justified");
	}
	lb[3] = L("Retour écrit sur l'intra", "Written feedback on the intra");
}

static t_rgb	parch_papier(void)
{
	return (rgb(196, 168, 118));
}

static void	parch_rouleau(int x, int y, int w)
{
	int	k;

	at(x - 1, y);
	for (k = -1; k <= w; k++)
	{
		if (k == -1 || k == w)
		{
			bgc(rgb(60, 38, 20));
			fg(rgb(105, 70, 38));
		}
		else
		{
			bgc(mix(rgb(112, 76, 40), rgb(80, 52, 28), (double)k / w));
			fg(mix(rgb(176, 132, 78), rgb(140, 100, 58), (double)k / w));
		}
		out("▀");
	}
	bgc(theme()->bg);
}

static void	parch_fond(int x, int y, int w)
{
	int		k;
	t_rgb	c;

	at(x, y);
	for (k = 0; k < w; k++)
	{
		if ((k == 0 && (y * 5) % 7 == 0) || (k == w - 1 && (y * 3) % 5 == 0))
			c = theme()->bg;
		else if (k == 0 || k == w - 1)
			c = rgb(128, 96, 56);
		else if (k == 1 || k == w - 2)
			c = rgb(166, 136, 88);
		else if ((k * 7 + y * 13) % 19 == 0 || (k * 11 + y * 5) % 23 == 0)
			c = mix(parch_papier(), rgb(140, 105, 62), 0.45);
		else
			c = parch_papier();
		bgc(c);
		out(" ");
	}
	bgc(theme()->bg);
}

static void	parch_ligne(int x, int y, int w, int etat, const char *txt)
{
	parch_fond(x, y, w);
	if (!txt)
		return ;
	at(x + 2, y);
	bgc(parch_papier());
	if (etat >= 0)
	{
		fg(etat ? rgb(20, 90, 35) : rgb(98, 72, 42));
		outf("%s ", etat ? "✓" : "·");
	}
	bgc(parch_papier());
	text_clip(x + (etat >= 0 ? 4 : 2), y, etat < 0 ? rgb(115, 20, 20) : (etat ? rgb(28, 20, 10) : rgb(88, 64, 38)), txt, w - 6);
	bgc(theme()->bg);
}

static void	suivi_panneau(int x, int y)
{
	static const char	*auto_cle[5] = {"dossier", "rendu", "tout", "test", "voir"};
	static const char	*man_cle[4] = {"m1", "m2", "m3", "m4"};
	static const char	*proj[4] = {"", "Libft", "ft_printf", "get_next_line"};
	const char			*lb[5];
	const char			*man[4];
	char				tmp[120];
	long				mn;
	int					w;
	int					i;
	int					yy;
	int					t;

	w = 30;
	lb[0] = L("Dossier choisi", "Folder picked");
	lb[1] = L("Vérifs de rendu", "Submission checks");
	lb[2] = L("Tous les tests du projet", "All the project tests");
	lb[3] = L("Au moins un test précis", "At least one single test");
	lb[4] = L("Tout voir consulté", "See everything opened");
	parch_manuels(man);
	t = tdf_correction_type();
	parch_rouleau(x, y, w);
	yy = y + 1;
	parch_ligne(x, yy, w, -2, NULL);
	snprintf(tmp, sizeof(tmp), L("PARCHEMIN %s", "SCROLL %s"), t > 0 ? proj[t] : "");
	bgc(parch_papier());
	text_clip(x + (w - ulen(tmp)) / 2, yy++, rgb(115, 20, 20), tmp, w - 2);
	mn = tdf_suivi_minutes();
	parch_ligne(x, yy, w, -2, NULL);
	if (mn >= 0)
	{
		snprintf(tmp, sizeof(tmp), L("correction · %ld min", "grading · %ld min"), mn);
		bgc(parch_papier());
		text_clip(x + (w - ulen(tmp)) / 2, yy, rgb(88, 64, 38), tmp, w - 2);
	}
	bgc(theme()->bg);
	yy++;
	parch_ligne(x, yy, w, -2, NULL);
	bgc(parch_papier());
	text_clip(x + (w - 9) / 2, yy++, rgb(115, 80, 40), "~ · ✦ · ~", w - 2);
	bgc(theme()->bg);
	for (i = 0; i < 5; i++)
		parch_ligne(x, yy++, w, tdf_suivi_a(auto_cle[i]), lb[i]);
	parch_ligne(x, yy++, w, -2, NULL);
	parch_ligne(x, yy++, w, -1, L("À cocher à la main :", "To tick by hand:"));
	for (i = 0; i < 4; i++)
		parch_ligne(x, yy++, w, tdf_suivi_a(man_cle[i]), man[i]);
	parch_ligne(x, yy, w, -2, NULL);
	at(x + w - 5, yy);
	bgc(parch_papier());
	fg(rgb(150, 22, 30));
	out("▄");
	bgc(rgb(150, 22, 30));
	fg(rgb(205, 60, 60));
	out("✦");
	bgc(parch_papier());
	fg(rgb(150, 22, 30));
	out("▄");
	bgc(theme()->bg);
	yy++;
	parch_rouleau(x, yy, w);
}

static void	liste_corr(void)
{
	static const char	*cles[4] = {"m1", "m2", "m3", "m4"};
	static char			lab[4][200];
	const char			*it[4];
	const char			*nom[4];
	int					sel;
	int					r;
	int					i;

	parch_manuels(nom);
	sel = 0;
	while (1)
	{
		for (i = 0; i < 4; i++)
		{
			snprintf(lab[i], sizeof(lab[i]), "%s %s|%s", tdf_suivi_a(cles[i]) ? "✓" : "·", nom[i],
				L("Entrée : cocher ou décocher.", "Enter: tick or untick."));
			it[i] = lab[i];
		}
		r = tdf_list_menu(L("PARCHEMIN DE CORRECTION", "GRADING SCROLL"), it, 4, &sel,
				L("Le testeur ne peut pas voir ces points : c'est toi qui les coches. La liste est celle du testeur, pas la grille de 42.",
					"The tester cannot see these points: you tick them. The list is the tester's, not 42's grading sheet."));
		if (r < 0)
			break ;
		tdf_suivi_basculer(cles[r], !tdf_suivi_a(cles[r]));
	}
	cls();
}

static void	mu_charger(t_mu *m)
{
	char	ch[600];
	char	lab[800];
	char	*b;

	m->n = 0;
	tdf_bulles_lire();
	if (tdf_correction(ch, sizeof(ch)))
	{
		b = strrchr(ch, '/');
		snprintf(lab, sizeof(lab), L("Dossier du corrigé : %s|Le dossier du projet que tu corriges : %s", "Graded folder: %s|The folder of the project you grade: %s"),
			ch[0] ? (b && b[1] ? b + 1 : ch) : L("à choisir", "to pick"), ch[0] ? ch : L("pas encore choisi", "not picked yet"));
		mu_ajouter(m, "corr_dossier", lab, NULL);
		mu_ajouter(m, "corr_tout", L("Tester tout le projet|Tous les tests du projet du corrigé, sans cinématiques ni animations.", "Test the whole project|Every test of the graded project, with no cutscenes or animations."), NULL);
		mu_ajouter(m, "corr_rendu", L("Vérifs de rendu|Fichiers en trop, norminette, Makefile, fonctions interdites : tout en un écran.", "Submission checks|Extra files, norminette, Makefile, forbidden functions: all on one screen."), NULL);
		mu_ajouter(m, "corr_test", L("Lancer un test précis|Choisis une fonction, une conversion ou un BUFFER_SIZE : il se relance seul, avec tout le détail.", "Run one test|Pick a function, a conversion or a BUFFER_SIZE: it runs alone, with every detail."), NULL);
		mu_ajouter(m, "liste_corr", L("Parchemin de correction|Coche à la main ce que le testeur ne peut pas voir : les points du projet et ton retour écrit.", "Grading scroll|Tick by hand what the tester cannot see: the project points and your written feedback."), NULL);
		if (tdf_derniere_existe())
			mu_ajouter(m, "tout", L("Tout voir|Chaque test du corrigé en détail, la norminette, la compilation, et ce qui a échoué à recopier dans ton retour de correction.", "See everything|Every test of the graded student in detail, the norminette, the build, and what failed to copy into your grading feedback."), NULL);
		mu_ajouter(m, "corr_fin", L("Quitter le mode correction|Revenir au testeur normal.", "Leave grading mode|Go back to the normal tester."), NULL);
		mu_ajouter(m, "quitter", L("Quitter|Fermer le testeur.", "Quit|Close the tester."), NULL);
		return ;
	}
	mu_ajouter(m, "projet", L("Tester mon projet|Choisis le dossier de ta Libft, de ton ft_printf ou de ton get_next_line. « . » : le dossier où tu es.", "Test my project|Pick the folder of your Libft, ft_printf or get_next_line. '.': the folder you are in."), NULL);
	mu_ajouter(m, "correction", tdf_nouveau("3.3") ? L("!Mode correction|Pour corriger un autre étudiant : le testeur ne regarde que son dossier, avec des vérifs de rendu et des tests précis. Sans cinématiques ni animations.", "!Grading mode|To grade another student: the tester only looks at their folder, with submission checks and single tests. No cutscenes or animations.") : L("Mode correction|Pour corriger un autre étudiant : le testeur ne regarde que son dossier, avec des vérifs de rendu et des tests précis. Sans cinématiques ni animations.", "Grading mode|To grade another student: the tester only looks at their folder, with submission checks and single tests. No cutscenes or animations."), NULL);
	mu_ajouter(m, "exam", L("Exam en C|Examen blanc de 3 h, série d'exercices ou entraînement : tout se règle aux flèches", "C exam|3-hour mock exam, exercise series or training: all set with the arrows"), NULL);
	mu_ajouter(m, "banque", L("Banque d'exercices|Les exercices du testeur au choix : exam, Libft, printf", "Exercise bank|The tester's exercises, your pick: exam, Libft, printf"), NULL);
	if (tdf_noel())
		mu_ajouter(m, "noel", L("Défis de Noël|Un défi par jour jusqu'au 25 décembre : des Octets, une tenue de Noël et un badge à gagner.", "Christmas challenges|One challenge a day until December 25: Octets, a Christmas outfit and a badge to earn."), NULL);
	if (tdf_derniere_existe())
	{
		mu_ajouter(m, "revoir", L("Revoir la dernière tentative|Tous les tests de ton dernier passage, avec pourquoi ça passe ou non", "Review the last attempt|Every test of your last run, with why it passes or not"), NULL);
		mu_ajouter(m, "tout", L("Tout voir|Le détail complet de ta dernière tentative : chaque test ligne par ligne, la norminette, la compilation, ton environnement et le journal.", "See everything|The full detail of your last attempt: every test line by line, the norminette, the build, your environment and the log."), NULL);
	}
	mu_ajouter(m, "chevalier", L("Chevalier|Ton avatar, la boutique, ton profil et tes succès", "Knight|Your avatar, the shop, your profile and achievements"), NULL);
	mu_ajouter(m, "lore", L("Lore|Les boss, les cinématiques et la carte de la Cité", "Lore|The bosses, the cutscenes and the map of the City"), NULL);
	mu_ajouter(m, "stats", L("Stats|Ta progression, tes badges et le holygraph 42 Next", "Stats|Your progress, your badges and the 42 Next holygraph"), NULL);
	mu_ajouter(m, "params", L("Paramètres|Réglages, langue, interface, commande tdf", "Settings|Settings, language, interface, tdf command"), NULL);
	mu_ajouter(m, "quitter", L("Quitter|Fermer le testeur. Ta progression est déjà enregistrée.", "Quit|Close the tester. Your progress is already saved."), NULL);
}

#define NB_ASTUCES 66
#define NB_ROSES 57
#define NB_BLAGUES 7

static const char	*astuce(int i)
{
	switch (i)
	{
		case 0:
			return (L("↑ ↓ pour choisir, Entrée pour valider, Échap pour revenir : tout le testeur marche comme ça.", "↑ ↓ to pick, Enter to confirm, Esc to go back: the whole tester works like this."));
		case 1:
			return (L("« Tester ce dossier » teste le dossier d'où tu as lancé le testeur.", "'Test this folder' tests the folder you started the tester from."));
		case 2:
			return (L("Tes 10 derniers tests sont dans « Tester mon projet » : Entrée les relance.", "Your last 10 tests are in 'Test my project': Enter runs them again."));
		case 3:
			return (L("Tout en haut de « Tester mon projet », ↑ pour écrire un chemin : Tab complète comme zsh.", "At the top of 'Test my project', ↑ to type a path: Tab completes like zsh."));
		case 4:
			return (L("Range le testeur à côté de tes projets, pas dedans : un git add . l'enverrait à la moulinette.", "Keep the tester next to your projects, not inside: a git add . would send it to the moulinette."));
		case 5:
			return (L("Installe la commande tdf dans Paramètres : ensuite « tdf » suffit, dans n'importe quel dossier.", "Install the tdf command in Settings: then 'tdf' is enough, in any folder."));
		case 6:
			return (L("Mets le testeur sur un côté de l'écran et ton éditeur en grand à côté.", "Put the tester on one side of the screen and your editor large next to it."));
		case 7:
			return (L("Dans les résultats Libft, f ouvre la fiche d'une fonction : chaque test et ce qui cloche.", "In the Libft results, f opens a function's card: every test and what is wrong."));
		case 8:
			return (L("Dans les résultats Libft, m ouvre l'audit moulinette : Makefile, relink, fichiers en trop.", "In the Libft results, m opens the moulinette audit: Makefile, relink, extra files."));
		case 9:
			return (L("Tu as corrigé ? r dans les résultats relance les tests tout de suite.", "Fixed it? r in the results runs the tests again right away."));
		case 10:
			return (L("« Revoir la dernière tentative » rouvre tes derniers résultats sans rien relancer.", "'Review the last attempt' reopens your last results without running anything."));
		case 11:
			return (L("Un .gitignore ou un README en trop dans ton rendu : la moulinette compte un fichier parasite.", "An extra .gitignore or README in your repo: the moulinette counts a garbage file."));
		case 12:
			return (L("La Norme compte : installe norminette (python3 -m pip install --user norminette).", "The Norm counts: install norminette (python3 -m pip install --user norminette)."));
		case 13:
			return (L("Le testeur compile avec -Wall -Wextra -Werror, comme la moulinette : zéro warning.", "The tester compiles with -Wall -Wextra -Werror, like the moulinette: zero warnings."));
		case 14:
			return (L("Tes fonctions d'aide doivent être static : le testeur te le signale.", "Your helper functions must be static: the tester tells you."));
		case 15:
			return (L("Une fuite mémoire fait échouer la fonction, même si le résultat est juste.", "A memory leak fails the function, even if the result is right."));
		case 16:
			return (L("Le testeur fait échouer malloc exprès : ta fonction doit renvoyer NULL proprement.", "The tester makes malloc fail on purpose: your function must return NULL cleanly."));
		case 17:
			return (L("ft_printf : la trace au format moulinette est dans ~/.testeur_des_fous/traces/.", "ft_printf: the moulinette-style trace is in ~/.testeur_des_fous/traces/."));
		case 18:
			return (L("ft_printf : chaque conversion est comparée au vrai printf, valeur de retour comprise.", "ft_printf: every conversion is compared to the real printf, return value included."));
		case 19:
			return (L("get_next_line : le testeur essaie 7 BUFFER_SIZE, de 1 à 10 000 000.", "get_next_line: the tester tries 7 BUFFER_SIZE values, from 1 to 10,000,000."));
		case 20:
			return (L("get_next_line doit compiler avec et sans -D BUFFER_SIZE.", "get_next_line must compile with and without -D BUFFER_SIZE."));
		case 21:
			return (L("Examshell des fous : écris ton code dans un autre terminal, puis tape grademe.", "Examshell des fous: write your code in another terminal, then type grademe."));
		case 22:
			return (L("Une commande mal tapée dans l'examshell ? Il te propose la bonne : Entrée pour accepter.", "Mistyped a command in the examshell? It suggests the right one: Enter to accept."));
		case 23:
			return (L("« sujet es », « sujet en »… : relis le sujet dans une autre langue.", "'sujet es', 'sujet en'…: reread the subject in another language."));
		case 24:
			return (L("En examen, l'attente après un échec grandit : relis ton code avant grademe.", "In the exam, the wait after a failure grows: reread your code before grademe."));
		case 25:
			return (L("« Conditions réelles » : 3 h, attente après échec, aucun cheat, comme le vrai exam.", "'Real conditions': 3 h, wait after failure, no cheats, like the real exam."));
		case 26:
			return (L("La banque : 95 exercices, à faire dans l'ordre que tu veux.", "The bank: 95 exercises, in any order you like."));
		case 27:
			return (L("Dans la banque, ◀ ▶ change de catégorie : Exam, Libft, printf.", "In the bank, ◀ ▶ switches category: Exam, Libft, printf."));
		case 28:
			return (L("Chaque exercice réussi de la banque rapporte des Octets et de l'XP.", "Every bank exercise you pass earns Octets and XP."));
		case 29:
			return (L("Les Octets se dépensent dans la Boutique : objets, thèmes, titres.", "Octets are spent in the Shop: items, themes, titles."));
		case 30:
			return (L("Chevalier : équipe tes objets dans la garde-robe et choisis leurs couleurs.", "Knight: equip your items in the wardrobe and pick their colours."));
		case 31:
			return (L("Les succès se débloquent en avançant : regarde-les dans ton Profil.", "Achievements unlock as you progress: see them in your Profile."));
		case 32:
			return (L("Le holygraph montre tes projets validés : une fois validé, c'est pour toujours.", "The holygraph shows your validated projects: once validated, it is for good."));
		case 33:
			return (L("Lore : revois les cinématiques que tu as débloquées.", "Lore: replay the cutscenes you unlocked."));
		case 34:
			return (L("La carte de la Cité s'allume au fil de ta progression.", "The map of the City lights up as you progress."));
		case 35:
			return (L("Stats : ton historique et ce qui échoue le plus souvent.", "Stats: your history and what fails most often."));
		case 36:
			return (L("Le testeur ne contient aucune solution : il casse ton code et te dit où regarder.", "The tester holds no solution: it breaks your code and tells you where to look."));
		case 37:
			return (L("Un bug ? Paramètres, Nous aider : crée une trace et envoie-la sur le Discord.", "A bug? Settings, Help us: create a trace and send it on the Discord."));
		case 38:
			return (L("Tester mon projet › Options du test › Mode debug : tous les rapports détaillés.", "Test my project › Test options › Debug mode: every detailed report."));
		case 39:
			return (L("Ta progression est dans ~/.testeur_des_fous : tu peux recloner le testeur sans rien perdre.", "Your progress is in ~/.testeur_des_fous: you can clone the tester again without losing anything."));
		case 40:
			return (L("git pull dans le dossier du testeur pour le mettre à jour.", "git pull in the tester folder to update it."));
		case 41:
			return (L("Le testeur parle 8 langues : change-la dans Paramètres, Réglages.", "The tester speaks 8 languages: change it in Settings, Options."));
		case 42:
			return (L("Pendant les tests, Échap arrête l'analyse.", "During the tests, Esc stops the analysis."));
		case 43:
			return (L("Un test bloqué est coupé au bout de 30 s : boucle infinie ?", "A stuck test is cut after 30 s: infinite loop?"));
		case 44:
			return (L("AddressSanitizer donne la ligne exacte d'une erreur mémoire : lis-la en entier.", "AddressSanitizer gives the exact line of a memory error: read it all."));
		case 45:
			return (L("Valgrind peut repasser sur tes tests : active-le dans Réglages.", "Valgrind can rerun your tests: turn it on in Options."));
		case 46:
			return (L("Le niveau d'aide, dans Réglages, choisit combien de détails tu vois.", "The help level, in Options, sets how much detail you see."));
		case 47:
			return (L("Le testeur compare tes fonctions à la vraie libc sur des centaines de cas.", "The tester compares your functions to the real libc on hundreds of cases."));
		case 48:
			return (L("Prédis le résultat avant de lancer le test : tu apprends deux fois plus.", "Predict the result before running the test: you learn twice as much."));
		case 49:
			return (L("Le Discord 42 Next Global : entraide, bugs, idées.", "The 42 Next Global Discord: help, bugs, ideas."));
		case 50:
			return (L("Le nom « testeur des fous » vient d'un printf(\"Test de fou\"); qu'un des créateurs glissait partout pour déboguer.", "The name 'testeur des fous' comes from a printf(\"Test de fou\"); one of the creators put everywhere to debug."));
		case 51:
			return (L("Si tu lis ces mots, tu as réussi la piscine. Cette place, tu l'as méritée. Bravo.", "If you are reading these words, you passed the piscine. You earned this place. Well done."));
		case 52:
			return (L("Ne pars pas trop vite : à vouloir voler trop haut, on se brûle les ailes.", "Do not rush: fly too high too soon and you burn your wings."));
		case 53:
			return (L("Un segfault n'est pas un échec : c'est ton code qui te montre où regarder.", "A segfault is not a failure: it is your code showing you where to look."));
		case 54:
			return (L("Chaque bug corrigé est une leçon que personne ne pourra te reprendre.", "Every bug you fix is a lesson no one can take from you."));
		case 55:
			return (L("Les tours se construisent pierre par pierre. Ton code aussi.", "Towers are built stone by stone. So is your code."));
		case 56:
			return (L("Tout le monde a bloqué sur ft_split un jour. Tout le monde.", "Everyone got stuck on ft_split one day. Everyone."));
		case 57:
			return (L("Comprendre prend plus de temps que copier, mais ça reste toute une vie.", "Understanding takes longer than copying, but it stays for a lifetime."));
		case 58:
			return (L("Explique ton code à un canard en plastique : souvent, il trouve le bug avant toi.", "Explain your code to a rubber duck: it often finds the bug before you."));
		case 59:
			return (L("Une pause n'est pas du temps perdu : ton cerveau continue de chercher sans toi.", "A break is not wasted time: your brain keeps searching without you."));
		case 60:
			return (L("Lis l'erreur en entier avant de la corriger. Elle dit presque toujours la vérité.", "Read the whole error before fixing it. It almost always tells the truth."));
		case 61:
			return (L("Expliquer à quelqu'un, c'est comprendre deux fois.", "Explaining to someone is understanding twice."));
		case 62:
			return (L("Ton code d'aujourd'hui te semblera maladroit dans un mois. C'est la preuve que tu avances.", "Today's code will look clumsy to you in a month. That is proof you are moving forward."));
		case 63:
			return (L("Pas besoin d'aller vite. Il suffit de ne pas s'arrêter.", "No need to go fast. Just do not stop."));
		case 64:
			return (L("La moulinette juge le code, jamais la personne. Respire, et recommence.", "The moulinette judges the code, never the person. Breathe, and try again."));
		case 65:
			return (L("Tu corriges quelqu'un ? Menu › Mode correction, ou « tdf correction » : son dossier seulement, vérifs de rendu et tests précis.", "Grading someone? Menu › Grading mode, or 'tdf correction': only their folder, submission checks and single tests."));
		case 66:
			return (L("Patrick est en secret un dinosaure.", "Patrick is secretly a dinosaur."));
		case 67:
			return (L("Paul est en secret Pacman.", "Paul is secretly Pacman."));
		case 68:
			return (L("Roman est en secret FuzeIII.", "Roman is secretly FuzeIII."));
		case 69:
			return (L("Moulinette est la meilleure chatte du monde.", "Moulinette is the best cat in the world."));
		case 70:
			return (L("L'étage f6, c'est pour les sportifs olympiques LOLL.", "The f6 floor is for Olympic athletes LOLL."));
		case 71:
			return (L("Le Garde Fou ne marche pas >:)", "Le Garde Fou ne marche pas >:)"));
		case 72:
			return (L("Tripouille et Francinette sont de vieux copains.", "Tripouille and Francinette are old pals."));
		case 73:
			return (L("Le doute n'est pas un ennemi. C'est le signe que tu regardes de plus près.", "Doubt is not an enemy. It is the sign that you are looking closer."));
		case 74:
			return (L("Personne ne commence en sachant. Tout le monde commence en essayant.", "Nobody starts out knowing. Everybody starts out trying."));
		case 75:
			return (L("Une montagne se gravit un pas à la fois, même quand on ne voit pas le sommet.", "A mountain is climbed one step at a time, even when you cannot see the top."));
		case 76:
			return (L("Ce qui te semble difficile aujourd'hui sera ta base de demain.", "What feels hard today will be your foundation tomorrow."));
		case 77:
			return (L("Le silence aussi est une réponse. Parfois, c'est la plus honnête.", "Silence is an answer too. Sometimes it is the most honest one."));
		case 78:
			return (L("Tu n'as pas besoin d'être prêt. Tu as besoin de commencer.", "You do not need to be ready. You need to start."));
		case 79:
			return (L("L'échec est une information, pas un verdict.", "Failure is information, not a verdict."));
		case 80:
			return (L("Les racines poussent dans le noir avant que l'arbre ne se voie.", "Roots grow in the dark before the tree can be seen."));
		case 81:
			return (L("Être lent n'empêche pas d'arriver. S'arrêter, si.", "Being slow does not stop you from arriving. Stopping does."));
		case 82:
			return (L("Une bonne question vaut parfois mieux que dix réponses.", "A good question is sometimes worth more than ten answers."));
		case 83:
			return (L("Le temps que tu passes à comprendre n'est jamais perdu.", "Time spent understanding is never wasted."));
		case 84:
			return (L("On ne se compare bien qu'à la personne qu'on était hier.", "The only fair comparison is with who you were yesterday."));
		case 85:
			return (L("La patience, c'est du courage qui dure.", "Patience is courage that lasts."));
		case 86:
			return (L("Ce que tu répètes devient ce que tu es.", "What you repeat becomes who you are."));
		case 87:
			return (L("Une erreur que tu comprends vaut plus qu'une réussite par hasard.", "A mistake you understand is worth more than a lucky success."));
		case 88:
			return (L("Le chemin le plus court n'est pas toujours celui qui t'apprend le plus.", "The shortest path is not always the one that teaches you the most."));
		case 89:
			return (L("Fatigué ne veut pas dire fini. Repose-toi, puis reprends.", "Tired does not mean finished. Rest, then start again."));
		case 90:
			return (L("Chaque expert a d'abord été quelqu'un qui ne savait pas.", "Every expert was first someone who did not know."));
		case 91:
			return (L("La curiosité ouvre plus de portes que la peur n'en ferme.", "Curiosity opens more doors than fear closes."));
		case 92:
			return (L("Tu es plus solide que le problème qui te fait face.", "You are stronger than the problem in front of you."));
		case 93:
			return (L("Le vent ne pousse que les voiles qu'on a hissées.", "The wind only pushes the sails that have been raised."));
		case 94:
			return (L("Simplifier est souvent plus difficile que compliquer.", "Simplifying is often harder than complicating."));
		case 95:
			return (L("Rien ne pousse plus vite parce qu'on tire dessus.", "Nothing grows faster because you pull on it."));
		case 96:
			return (L("Il y a du courage à dire « je ne sais pas ».", "It takes courage to say “I don’t know”."));
		case 97:
			return (L("Ce n'est pas la vitesse qui compte, c'est la direction.", "It is not the speed that matters, it is the direction."));
		case 98:
			return (L("Un problème bien posé est déjà à moitié résolu.", "A well-stated problem is already half solved."));
		case 99:
			return (L("L'eau finit par creuser la pierre, sans jamais la frapper fort.", "Water ends up carving stone without ever hitting it hard."));
		case 100:
			return (L("Apprendre, c'est accepter d'être débutant encore une fois.", "Learning means accepting to be a beginner once again."));
		case 101:
			return (L("Les jours sans progrès visible préparent souvent les grands sauts.", "Days without visible progress often prepare the big leaps."));
		case 102:
			return (L("Ta valeur ne se mesure pas à ta dernière note.", "Your worth is not measured by your last grade."));
		case 103:
			return (L("Ce qui est clair pour toi aujourd'hui était flou hier. Souviens-t'en.", "What is clear to you today was blurry yesterday. Remember that."));
		case 104:
			return (L("On grandit moins dans le confort que dans l'effort.", "We grow less in comfort than in effort."));
		case 105:
			return (L("Une petite victoire reste une victoire. Célèbre-la.", "A small victory is still a victory. Celebrate it."));
		case 106:
			return (L("La lumière d'une étoile met des années à arriver. Ton travail aussi.", "A star’s light takes years to arrive. So does your work."));
		case 107:
			return (L("Le plus dur n'est pas de tomber, c'est de rester assis.", "The hardest part is not falling, it is staying down."));
		case 108:
			return (L("Entre deux pensées, il y a toujours un peu d'espace. Respire dedans.", "Between two thoughts there is always a little space. Breathe in it."));
		case 109:
			return (L("Ce que tu construis lentement tient plus longtemps.", "What you build slowly lasts longer."));
		case 110:
			return (L("Demander de l'aide, c'est avancer à deux.", "Asking for help is moving forward together."));
		case 111:
			return (L("Une idée ne vaut rien tant qu'on ne l'essaie pas.", "An idea is worth nothing until you try it."));
		case 112:
			return (L("Le calme est une force qu'on oublie trop souvent.", "Calm is a strength we too often forget."));
		case 113:
			return (L("Chaque matin est une page blanche. Tu tiens le crayon.", "Every morning is a blank page. You hold the pencil."));
		case 114:
			return (L("On n'éteint pas une flamme en la partageant.", "A flame does not go out when you share it."));
		case 115:
			return (L("Ce qui te bloque aujourd'hui t'apprend quelque chose pour demain.", "What blocks you today teaches you something for tomorrow."));
		case 116:
			return (L("Le meilleur moment pour commencer était hier. Le deuxième, c'est maintenant.", "The best time to start was yesterday. The second best is now."));
		case 117:
			return (L("La discipline, c'est se souvenir de ce qu'on veut vraiment.", "Discipline is remembering what you really want."));
		case 118:
			return (L("Tout ce qui est grand a commencé petit.", "Everything great started small."));
		case 119:
			return (L("Écoute plus que tu ne parles : on apprend rarement en parlant.", "Listen more than you speak: we rarely learn while talking."));
		case 120:
			return (L("La persévérance transforme l'impossible en « pas encore ».", "Perseverance turns impossible into “not yet”."));
		case 121:
			return (L("Il n'y a pas de pas inutile quand on marche dans la bonne direction.", "No step is useless when you walk in the right direction."));
		case 122:
			return (L("Tu n'es pas en retard. Tu es exactement là où tu dois apprendre.", "You are not late. You are exactly where you need to learn."));
	}
	return ("");
}

typedef struct s_zone
{
	int	x;
	int	y0;
	int	y1;
	int	w;
}	t_zone;

typedef struct s_bulle
{
	int		cur;
	int		prec;
	long	t0;
	long	suite;
	int		x;
	int		y;
	int		w;
	int		n;
	int		cote;
	char	l[9][200];
}	t_bulle;

static t_bulle	g_bulle = {-1, -1, 0, 1200, 0, 0, 0, 0, -1, {{0}}};

static int	bulle_couper(const char *s, int w, char l[][200], int max)
{
	int	n;
	int	len;
	int	i;
	int	c;
	int	coupe;

	n = 0;
	while (*s && n < max)
	{
		while (*s == ' ')
			s++;
		len = 0;
		coupe = -1;
		for (i = 0, c = 0; s[i] && c < w; i++)
		{
			if (s[i] == ' ')
				coupe = i;
			if (((unsigned char)s[i] & 0xC0) != 0x80)
				c++;
			len = i + 1;
		}
		while (s[len] && ((unsigned char)s[len] & 0xC0) == 0x80)
			len++;
		if (s[len] && coupe > 0)
			len = coupe;
		snprintf(l[n++], 200, "%.*s", len, s);
		s += len;
	}
	while (*s == ' ')
		s++;
	return (*s ? -1 : n);
}

static void	neige(int cols, int rows, long anim)
{
	unsigned int	h;
	int				n;
	int				i;
	int				x;
	int				y;

	if (!tdf_noel() || anim_off() || tdf_correction(NULL, 0) || rows < 4)
		return ;
	n = cols * rows / 220;
	for (i = 0; i < n; i++)
	{
		h = (unsigned int)(i + 1) * 2654435761u;
		x = (int)((h >> 7) % (unsigned int)cols);
		y = (int)(((h >> 3) % 997 + anim / (900 + (h % 4) * 300)) % (rows - 1));
		if (x < 0 || x >= cols)
			continue ;
		at(x, y);
		fg(mix(theme()->bg, rgb(235, 242, 255), 0.18 + 0.07 * (h % 3)));
		out(h % 4 ? "·" : "*");
	}
}

static void	bulle_choisir(t_zone *z, int nz, long anim)
{
	t_zone	*q;
	int		cand[4];
	int		nc;
	int		i;
	int		k;

	if (nz <= 0)
	{
		g_bulle.suite = anim + 3000;
		return ;
	}
	for (nc = 0, i = 0; i < nz; i++)
		if ((z[i].x < term_cols() / 2) != g_bulle.cote)
			cand[nc++] = i;
	q = nc ? &z[cand[rand() % nc]] : &z[rand() % nz];
	do
		i = rand() % 100 < 35 ? NB_ASTUCES + (rand() % 12 == 0 ? rand() % NB_BLAGUES
				: NB_BLAGUES + rand() % (NB_ROSES - NB_BLAGUES)) : rand() % NB_ASTUCES;
	while (i == g_bulle.prec);
	g_bulle.w = q->w < 34 ? q->w : 34;
	g_bulle.n = 0;
	if (i < NB_ASTUCES)
		snprintf(g_bulle.l[g_bulle.n++], 200, "%s", L("Le savais-tu ?", "Did you know?"));
	k = bulle_couper(astuce(i), g_bulle.w, g_bulle.l + g_bulle.n, 9 - g_bulle.n);
	if (k < 0 || q->y1 - q->y0 < g_bulle.n + k)
	{
		g_bulle.suite = anim + 500;
		return ;
	}
	g_bulle.n += k;
	if (q->y1 - q->y0 < g_bulle.n)
	{
		g_bulle.suite = anim + 2000;
		return ;
	}
	g_bulle.cur = i;
	g_bulle.prec = i;
	g_bulle.cote = q->x < term_cols() / 2;
	g_bulle.t0 = anim;
	g_bulle.x = q->x;
	g_bulle.y = q->y0 + rand() % (q->y1 - q->y0 - g_bulle.n + 1);
}

static void	bulle(t_zone *z, int nz, long anim)
{
	t_rgb	base;
	t_rgb	c;
	long	dt;
	double	k;
	int		cx;
	int		i;

	if ((g_bulle.cur >= 0 && anim < g_bulle.t0) || g_bulle.suite > anim + 10000)
	{
		g_bulle.cur = -1;
		g_bulle.suite = anim + 1500;
	}
	if (g_bulle.cur < 0)
	{
		if (anim >= g_bulle.suite)
			bulle_choisir(z, nz, anim);
		if (g_bulle.cur < 0)
			return ;
	}
	dt = anim - g_bulle.t0;
	if (dt > 15000)
	{
		g_bulle.cur = -1;
		g_bulle.suite = anim + 1800;
		return ;
	}
	cx = g_bulle.x + g_bulle.w / 2;
	k = 0.10 + 0.10 * sin(anim / 300.0);
	if (perso_couleur_cadre(PC_BULLE, &c) && dt > 350 && dt < 14000)
		box(g_bulle.x - 1, g_bulle.y - 1, g_bulle.w + 2, g_bulle.n + 2, c);
	for (i = 0; i < g_bulle.n; i++)
	{
		base = g_bulle.cur >= NB_ASTUCES ? rgb(255, 140, 220) : (i == 0 ? rgb(255, 190, 70) : rgb(255, 255, 85));
		if (dt < 350)
			c = mix(theme()->bg, base, dt / 350.0);
		else if (dt > 14000)
			c = mix(base, theme()->bg, (dt - 14000) / 1000.0);
		else
			c = mix(base, rgb(255, 255, 255), k);
		text_clip(cx - ulen(g_bulle.l[i]) / 2, g_bulle.y + i, c, g_bulle.l[i], g_bulle.w);
	}
}

static int	vitrine_cartes(int *c)
{
	int	n;

	n = 0;
	if (tdf_noel() && tdf_noel_jour() <= 25)
	{
		c[n++] = 0;
		c[n++] = 1;
	}
	c[n++] = 2;
	if (tdf_nouveau("3.7"))
		c[n++] = 3;
	return (n);
}

static void	vitrine_avatar(int x, int y, const t_look *lk, long t)
{
	t_canvas	cv;

	cv_init(&cv, 28, 32);
	avatar_draw(&cv, 0, 0, lk, t);
	cv_print(&cv, x, y, theme()->bg);
	cv_free(&cv);
}

typedef struct s_vit
{
	int		k;
	int		nc;
	int		cartes[4];
	t_rgb	c;
	t_look	lk;
	char	tt[200];
	char	st[200];
	char	tx[300];
}	t_vit;

static void	vitrine_noel(t_vit *v, int faits)
{
	char	nom[64];
	int		i;
	int		niv;

	if (v->k == 0)
	{
		v->c = rgb(230, 70, 80);
		snprintf(v->tt, sizeof(v->tt), "%s", L("TENUE DE NOËL", "CHRISTMAS OUTFIT"));
		i = tdf_noel_piece(faits / 5);
		if (faits >= 25)
		{
			snprintf(v->st, sizeof(v->st), "%s", L("Les 5 pièces sont à toi", "All 5 pieces are yours"));
			snprintf(v->tx, sizeof(v->tx), "%s", L("Bonnet, écharpe, cape, aura et épée : la tenue est complète.",
					"Hat, scarf, cape, aura and sword: the outfit is complete."));
		}
		else
		{
			snprintf(v->st, sizeof(v->st), L("Pièce %d/5 : %s", "Piece %d/5: %s"), faits / 5 + 1, L(g_items[i].fr, g_items[i].en));
			snprintf(v->tx, sizeof(v->tx), L("Encore %d défi(s) de Noël pour la gagner. Elle ne s'achète pas.",
					"%d more Christmas challenge(s) to win it. It cannot be bought."), (faits / 5 + 1) * 5 - faits);
		}
		for (niv = 0; niv < 5; niv++)
			if (tdf_noel_piece(niv) >= 0 && (niv <= faits / 5 || faits >= 25))
				v->lk.eq[g_items[tdf_noel_piece(niv)].slot] = tdf_noel_piece(niv);
		return ;
	}
	v->c = rgb(255, 205, 90);
	snprintf(v->tt, sizeof(v->tt), "%s", L("DÉFI DU JOUR", "TODAY'S CHALLENGE"));
	snprintf(v->st, sizeof(v->st), "%s", L("Un nouveau défi chaque jour", "A new challenge every day"));
	if (!tdf_noel_du_jour(tdf_noel_jour(), nom, sizeof(nom), &niv))
		return ;
	snprintf(v->st, sizeof(v->st), L("%d décembre : %s", "December %d: %s"), tdf_noel_jour(), nom);
	if (tdf_noel_fait(nom))
		snprintf(v->tx, sizeof(v->tx), L("Niveau %d · déjà réussi. Reviens demain pour le suivant.",
				"Level %d · already passed. Come back tomorrow for the next one."), niv);
	else
		snprintf(v->tx, sizeof(v->tx), L("Niveau %d · réussi aujourd'hui, il rapporte des Octets en plus. Bouton Défis de Noël.",
				"Level %d · passed today, it earns extra Octets. Christmas challenges button."), niv);
}

static void	vitrine_remplir(t_vit *v, long anim)
{
	static long	cache_t = -100000;
	static int	faits;
	int			i;

	v->nc = vitrine_cartes(v->cartes);
	v->k = v->cartes[(anim / 7000) % v->nc];
	if (anim - cache_t > 3000 || anim < cache_t)
	{
		faits = tdf_noel_faits();
		cache_t = anim;
	}
	v->lk = g_save.look;
	v->tx[0] = '\0';
	if (v->k <= 1)
		vitrine_noel(v, faits);
	else if (v->k == 2)
	{
		v->c = rgb(255, 120, 200);
		snprintf(v->tt, sizeof(v->tt), "%s", L("PROMO DE LA SEMAINE", "DEAL OF THE WEEK"));
		snprintf(v->st, sizeof(v->st), "%s · -20 %%", L(g_collections[tdf_promo_coll()].fr, g_collections[tdf_promo_coll()].en));
		i = tdf_promo_objet();
		if (i >= 0)
			snprintf(v->tx, sizeof(v->tx), L("L'ensemble à -20 %%, et aussi %s. Jusqu'à dimanche, dans Chevalier.",
					"The set at -20 %%, and also %s. Until Sunday, in Knight."), L(g_items[i].fr, g_items[i].en));
		tdf_look_collection(tdf_promo_coll(), &v->lk);
	}
	else
	{
		v->c = theme()->accent2;
		snprintf(v->tt, sizeof(v->tt), L("NOUVEAU · v%s", "NEW · v%s"), TDF_VERSION);
		snprintf(v->st, sizeof(v->st), "%s", L("Défis de Noël et vitrine", "Christmas challenges and showcase"));
		snprintf(v->tx, sizeof(v->tx), "%s", L("25 défis, une tenue à gagner, un badge et une promo chaque semaine. Détails : Paramètres, Nouveautés.",
				"25 challenges, an outfit to win, a badge and a deal every week. Details: Settings, What's new."));
		for (i = 0; i < 5; i++)
			if (tdf_noel_piece(i) >= 0)
				v->lk.eq[g_items[tdf_noel_piece(i)].slot] = tdf_noel_piece(i);
	}
}

static void	vitrine_points(const t_vit *v, int x, int y)
{
	int	i;

	for (i = 0; i < v->nc; i++)
		text_at(x + i * 2, y, v->cartes[i] == v->k ? v->c : theme()->dim, v->cartes[i] == v->k ? "●" : "○");
}

static void	vitrine(int x, int y, int w, int h, long anim)
{
	t_vit	v;

	vitrine_remplir(&v, anim);
	fill(x, y, w, h, theme()->bg);
	box(x, y, w, h, mix(theme()->bg, v.c, 0.55));
	text_at(x + 2, y, v.c, L(" VITRINE ", " SHOWCASE "));
	vitrine_points(&v, x + w - 2 - v.nc * 2, y);
	text_clip(x + 2, y + 1, v.c, v.tt, w - 4);
	text_clip(x + 2, y + 2, theme()->text, v.st, w - 4);
	if (h >= 23 && v.k == 1)
		fou_petit(x + (w - g_fou_bloc_w) / 2, y + 4);
	else if (h >= 23)
		vitrine_avatar(x + (w - 28) / 2, y + 3, &v.lk, now_ms());
	text_wrap(x + 2, h >= 23 ? y + 19 : y + 3, y + h - 1, w - 4, mix(theme()->text, theme()->dim, 0.3), v.tx);
}

static void	defile(int x, int y, int w, t_rgb c, const char *s, long anim)
{
	char		b[1400];
	char		o[1400];
	const char	*p;
	int			n;
	int			k;
	size_t		i;

	n = ulen(s);
	if (n <= w || anim_off())
	{
		text_clip(x, y, c, s, w);
		return ;
	}
	snprintf(b, sizeof(b), "%s     %s", s, s);
	k = (int)((anim / 200) % (n + 5));
	for (p = b; k > 0 && *p; k--)
		for (p++; ((unsigned char)*p & 0xC0) == 0x80; p++)
			;
	for (i = 0, k = 0; p[i] && i < sizeof(o) - 1; i++)
	{
		if (((unsigned char)p[i] & 0xC0) != 0x80 && k++ == w)
			break ;
		o[i] = p[i];
	}
	o[i] = '\0';
	text_at(x, y, c, o);
}

static void	vitrine_ligne(int x, int y, int w, long anim)
{
	t_vit	v;
	char	l[500];

	vitrine_remplir(&v, anim);
	fill(x, y, w, 2, theme()->bg);
	bgc(mix(theme()->bg, v.c, 0.35));
	fg(rgb(255, 255, 255));
	at(x, y);
	out(L(" VITRINE ", " SHOWCASE "));
	bgc(theme()->bg);
	snprintf(l, sizeof(l), " %s · %s", v.tt, v.st);
	text_clip(x + ulen(L(" VITRINE ", " SHOWCASE ")), y, v.c, l, w - ulen(L(" VITRINE ", " SHOWCASE ")) - v.nc * 2 - 2);
	vitrine_points(&v, x + w - v.nc * 2, y);
	defile(x + 1, y + 1, w - 1, mix(theme()->text, theme()->dim, 0.3), v.tx, anim);
}

static int	mu_largeur(t_mu *m)
{
	char	lab[200];
	int		w;
	int		i;

	w = 0;
	for (i = 0; i < m->n; i++)
	{
		label_of_item(m->items[i], lab, sizeof(lab));
		if (ulen(lab) + (m->items[i][0] == '!' ? 6 : 0) > w)
			w = ulen(lab) + (m->items[i][0] == '!' ? 6 : 0);
	}
	return (w + 6);
}

static int	mu_echap(t_mu *m)
{
	int	i;

	for (i = 0; i < m->n; i++)
		if (!strcmp(m->act[i], "corr_fin"))
			return (i);
	return (m->n - 1);
}

static long	g_lien_t = -10000;

static int	mu_ecran(t_mu *m, int *sel)
{
	char	lab[200];
	char	tmp[200];
	int		cols;
	int		rows;
	int		haut;
	int		tw;
	int		x;
	int		y;
	int		iw;
	int		ix;
	int		bx;
	int		i;
	int		k;
	int		av;
	long	anim;
	long	prec;
	t_zone	zones[4];
	int		nz;
	int		dq;
	int		dz;
	int		dx;
	int		dw;
	int		cx;
	int		cy;
	int		vh;
	int		vx;

	anim = 0;
	prec = now_ms();
	cls();
	tdf_souris(1);
	while (1)
	{
		cols = term_cols();
		rows = term_rows();
		bgc(theme()->bg);
		frame();
		neige(cols, rows, anim);
		tw = entete_police_largeur("TESTEUR");
		if (entete_police_largeur("DES FOUS") > tw)
			tw = entete_police_largeur("DES FOUS");
		haut = 0;
		if (cols >= tw + 4 + g_fou_petit_w + 4 && rows >= 17 + m->n + 6)
		{
			x = (cols - (tw + 4 + g_fou_petit_w)) / 2;
			titre_bloc(x, 3, "TESTEUR", 0);
			titre_bloc(x, 9, "DES FOUS", 0);
			fou_petit(x + tw + 4, 1);
			haut = 16;
		}
		else if (rows >= 13 + m->n)
		{
			x = (cols - 19) / 2;
			at(x > 0 ? x : 0, 1);
			for (i = 0; "LE TESTEUR DES FOUS"[i]; i++)
			{
				fg(hue(i / 30.0));
				outf("%c", "LE TESTEUR DES FOUS"[i]);
			}
			haut = 2;
		}
		snprintf(tmp, sizeof(tmp), "v%s · %s", TDF_VERSION, L("créé et vibe-codé par Splatch", "created and vibe-coded by Splatch"));
		if (haut && tdf_correction(NULL, 0))
		{
			tdf_correction_titre(tmp, sizeof(tmp));
			center(haut, theme()->accent2, tmp);
			center(haut + 1, theme()->dim, L("Un doute sur une compétence ? Mieux vaut « non acquis » qu'une validation erronée.",
					"Unsure about a skill? Better 'not acquired' than a wrong validation."));
		}
		else if (haut)
			center(haut, theme()->dim, tmp);
		y = haut + 2;
		iw = mu_largeur(m);
		av = cols >= 30 + 4 + iw + 4 && rows >= y + 21;
		bx = (cols - ((av ? 32 : 0) + iw)) / 2;
		if (bx < 1)
			bx = 1;
		if (av && tdf_correction(NULL, 0))
			suivi_panneau(bx, y);
		else if (av)
			avatar_panel(bx, y, &g_save.look, g_save.title, now_ms());
		ix = bx + (av ? 32 : 0);
		for (i = 0; i < m->n; i++)
		{
			label_of_item(m->items[i], lab, sizeof(lab));
			at(ix, y + 1 + i * (rows >= y + 2 * m->n + 10 ? 2 : 1));
			if (!strcmp(m->act[i], "correction"))
			{
				bgc(mix(theme()->bg, rgb(70, 200, 255), i == *sel ? 0.45 : 0.20));
				fg(i == *sel ? rgb(255, 255, 255) : rgb(150, 225, 255));
			}
			else if (!strcmp(m->act[i], "noel"))
			{
				bgc(mix(theme()->bg, rgb(200, 40, 50), i == *sel ? 0.50 : 0.25));
				fg(i == *sel ? rgb(255, 255, 255) : rgb(255, 190, 190));
			}
			else if (i == *sel)
			{
				bgc(mix(theme()->bg, theme()->accent, 0.22));
				fg(theme()->accent2);
			}
			else
				fg(i == 0 ? theme()->accent : theme()->text);
			outf(" %s %-*s", i == *sel ? tdf_curseur() : !strcmp(m->act[i], "correction") ? "◆" : !strcmp(m->act[i], "noel") ? "✦" : " ", iw - 4, lab);
			bgc(theme()->bg);
			if (m->items[i][0] == '!')
			{
				at(ix + 4 + ulen(lab), y + 1 + i * (rows >= y + 2 * m->n + 10 ? 2 : 1));
				tdf_badge_new();
			}
		}
		nz = 0;
		vh = 0;
		vx = ix + iw + 3;
		if (!tdf_correction(NULL, 0) && cols - vx - 2 >= 34)
			vh = rows - 4 >= y + 23 ? 23 : (rows - 4 >= y + 7 ? 7 : 0);
		if (vh)
			vitrine(vx, y, cols - vx - 2 > 40 ? 40 : cols - vx - 2, vh, anim);
		if (!vh && cols - (ix + iw + 3) - 3 >= 22)
			zones[nz++] = (t_zone){ix + iw + 3, y + 1, y + 1 + m->n * (rows >= y + 2 * m->n + 10 ? 2 : 1), cols - (ix + iw + 3) - 3};
		if (bx - 4 >= 22)
			zones[nz++] = (t_zone){2, y + 1, y + 21 < rows - 3 ? (y + 21 < y + 2 + m->n * (rows >= y + 2 * m->n + 10 ? 2 : 1)
					? y + 21 : y + 2 + m->n * (rows >= y + 2 * m->n + 10 ? 2 : 1)) : rows - 3, bx - 4};
		if (haut == 16 && x - 6 >= 22)
			zones[nz++] = (t_zone){3, 2, 14, x - 6};
		if (haut == 16 && cols - (x + tw + 4 + g_fou_bloc_w) - 6 >= 22)
			zones[nz++] = (t_zone){x + tw + 4 + g_fou_bloc_w + 3, 2, 14, cols - (x + tw + 4 + g_fou_bloc_w) - 6};
		if (!tdf_correction(NULL, 0) && tdf_bulles())
			bulle(zones, nz, anim);
		i = y + 2 + m->n * (rows >= y + 2 * m->n + 10 ? 2 : 1);
		if (strchr(m->items[*sel], '|') && i < rows - 2)
		{
			k = vh ? vx - ix - 3 : (cols - ix - 3 > 60 ? 60 : cols - ix - 3);
			fill(ix, i, vh ? vx - ix - 1 : cols - ix - 1, vh ? 4 : 2, theme()->bg);
			text_wrap(ix + 1, i, i + (vh ? 4 : 2), k, theme()->accent, strchr(m->items[*sel], '|') + 1);
		}
		if (!vh && !tdf_correction(NULL, 0) && i + 4 < rows - 3 && cols - ix - 2 >= 40)
			vitrine_ligne(ix, i + 3, cols - ix - 2 > 64 ? 64 : cols - ix - 2, anim);
		dq = rows - 2;
		dz = 0;
		dx = 0;
		dw = 0;
		if (dq > i + 2 && cols >= 60)
		{
			snprintf(tmp, sizeof(tmp), " DISCORD    %s   %s   %s ", L("42 Next Global", "42 Next Global"), TDF_DISCORD,
				L("ouverture du navigateur…", "opening the browser…"));
			dw = ulen(tmp) + 2;
			k = (cols - dw) / 2;
			k = k < 0 ? 0 : k;
			dx = k;
			fill(k, dq, dw, 1, mix(theme()->bg, rgb(88, 101, 242), 0.30));
			k++;
			at(k, dq);
			bgc(rgb(88, 101, 242));
			fg(rgb(255, 255, 255));
			out(" DISCORD ");
			bgc(mix(theme()->bg, rgb(88, 101, 242), 0.30));
			fg(rgb(200, 206, 255));
			outf("   %s   ", L("42 Next Global", "42 Next Global"));
			fg(rgb(255, 255, 255));
			out("[4m");
			out(TDF_DISCORD);
			out("[24m");
			fg(rgb(170, 178, 235));
			outf("   %s", now_ms() - g_lien_t < 3000 ? L("ouverture du navigateur…", "opening the browser…") : L("clique pour ouvrir", "click to open"));
			bgc(theme()->bg);
			dz = 1;
		}
		foot_line(bx, L("▲ ▼ choisir   Entrée : ouvrir   Échap : quitter", "▲ ▼ pick   Enter: open   Esc: quit"));
		flush();
		k = key_dir(key_read(60));
		anim += now_ms() - prec;
		g_phase = fmod(anim / 22.0, cols + 90.0) - 40.0;
		prec = now_ms();
		if (k == 2000)
		{
			tdf_clic(&cx, &cy);
			if (dz && cy == dq && cx >= dx && cx < dx + dw)
			{
				tdf_ouvrir_lien(TDF_DISCORD);
				g_lien_t = now_ms();
			}
		}
		else if (k == 1000)
			*sel = ((*sel - tdf_touche_fleche(k)) % m->n + m->n) % m->n;
		else if (k == 1001)
			*sel = (*sel + tdf_touche_fleche(k)) % m->n;
		else if (k == '\r' || k == '\n' || k == ' ')
			return (tdf_souris(0), cls(), *sel);
		else if (key_quit(k))
			return (tdf_souris(0), cls(), mu_echap(m));
	}
}

int	tdf_menu_principal(void (*profile)(void), void (*boss)(void), void (*credits)(void))
{
	static t_mu	m;
	static int	sel;
	char		dossier[1100];
	char		test[64];
	const char	*a;
	int			i;

	g_choix[0] = '\0';
	if (getenv("TDF_CORR_ACCUEIL") && tdf_correction_accueil() == 2)
	{
		tdf_sortie("relancer", NULL);
		return (46);
	}
	while (1)
	{
		tdf_noel_recompenses();
		mu_charger(&m);
		if (sel >= m.n)
			sel = 0;
		i = mu_ecran(&m, &sel);
		a = m.act[i];
		if (!strcmp(a, "exam") || !strcmp(a, "revoir") || !strcmp(a, "tout"))
		{
			if (!strcmp(a, "tout") && tdf_correction(NULL, 0))
				tdf_suivi_basculer("voir", 1);
			tdf_sortie(a, NULL);
			return (46);
		}
		if (!strcmp(a, "noel"))
			tdf_noel_calendrier();
		else if (!strcmp(a, "banque"))
			tdf_banque();
		else if (!strcmp(a, "chevalier"))
			tdf_menu_chevalier(profile);
		else if (!strcmp(a, "lore"))
		{
			tdf_menu_lore(boss);
			if (g_choix[0])
				return (46);
		}
		else if (!strcmp(a, "stats"))
			tdf_menu_stats();
		else if (!strcmp(a, "params"))
		{
			tdf_menu_params(credits);
			if (g_choix[0])
				return (46);
		}
		else if (!strcmp(a, "correction"))
		{
			tdf_correction_ecrire("");
			sel = 0;
			tdf_correction_dossier(dossier, sizeof(dossier));
		}
		else if (!strcmp(a, "corr_dossier"))
			tdf_correction_dossier(dossier, sizeof(dossier));
		else if (!strcmp(a, "corr_fin"))
		{
			tdf_correction_ecrire(NULL);
			sel = 0;
			tdf_sortie("relancer", NULL);
			return (46);
		}
		else if (!strcmp(a, "liste_corr"))
			liste_corr();
		else if (!strncmp(a, "corr_", 5))
		{
			tdf_correction(dossier, sizeof(dossier));
			if (!dossier[0] && !tdf_correction_dossier(dossier, sizeof(dossier)))
				continue ;
			if (!strcmp(a, "corr_test"))
			{
				if (!tdf_choisir_test(dossier, test, sizeof(test)))
					continue ;
				i = (int)strlen(dossier);
				snprintf(dossier + i, sizeof(dossier) - i, "\t%s", test);
			}
			tdf_suivi_basculer(a + 5, 1);
			tdf_sortie(a, dossier);
			return (46);
		}
		else if (!strcmp(a, "projet"))
		{
			if (tdf_choisir_dossier(dossier, sizeof(dossier)))
			{
				tdf_sortie("autre", dossier);
				return (46);
			}
		}
		else
			return (0);
	}
}

#endif

typedef struct s_shopst
{
	int	tab;
	int	sel;
	int	top;
	int		wardrobe;
	int		jump;
	char	q[48];
}	t_shopst;

#define NTAB (NSLOT + 2)
#define TAB_COLL (NTAB + 1)
#define TAB_PERSO (NTAB + 2)

static int	tab_slot(int tab)
{
	static const int	order[NSLOT] = {SL_CASQUE, SL_DECO, SL_YEUX, SL_ARMURE,
		SL_JAMBES, SL_CAPE, SL_ARME, SL_MAIN, SL_FAMILIER, SL_AURA, SL_FOND};

	return (tab < NSLOT ? order[tab] : -1);
}

static char	plier_c3(unsigned char c)
{
	static const char	t[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";

	if (c >= 0x80 && c <= 0x9F)
		return (t[c - 0x80]);
	if (c >= 0xA0 && c <= 0xBF)
		return (t[c - 0xA0]);
	return (0);
}

static void	plier(const char *src, char *dst, size_t n)
{
	size_t	i;
	size_t	j;
	char	c;

	for (i = 0, j = 0; src[i] && j + 1 < n; i++)
	{
		c = 0;
		if ((unsigned char)src[i] == 0xC3 && src[i + 1])
			c = plier_c3((unsigned char)src[i + 1]);
		if (c)
		{
			dst[j++] = c;
			i++;
		}
		else
			dst[j++] = (char)tolower((unsigned char)src[i]);
	}
	dst[j] = '\0';
}

static int	contient(const char *h, const char *q)
{
	char	ph[256];
	char	pq[64];

	if (!q[0])
		return (1);
	plier(h, ph, sizeof(ph));
	plier(q, pq, sizeof(pq));
	return (strstr(ph, pq) != NULL);
}

static const char	*coll_nom(int c)
{
	if (c < 0 || c >= g_ncollections)
		c = 0;
	return (L(g_collections[c].fr, g_collections[c].en));
}

static int	objet_cherche(const t_shopst *s, int i)
{
	return (contient(L(g_items[i].fr, g_items[i].en), s->q) || contient(coll_nom(g_items[i].collection), s->q));
}

static int	coll_a_genre(int c, int g)
{
	int	i;
	int	autre;
	int	trouve;

	autre = 0;
	trouve = 0;
	for (i = 0; i < g_nitems; i++)
		if (g_items[i].collection == c)
		{
			trouve |= g_items[i].genre == g;
			autre |= g_items[i].genre != 0;
		}
	return (g == 0 ? trouve && !autre : trouve);
}

static int	coll_piece(int c, int g, int i)
{
	return (g_items[i].collection == c && (g_items[i].genre == g || g_items[i].genre == 0));
}

static void	coll_look(int c, int g, t_look *lk)
{
	int	pris[NSLOT];
	int	i;

	memset(pris, 0, sizeof(pris));
	for (i = 0; i < g_nitems; i++)
		if (coll_piece(c, g, i) && !pris[g_items[i].slot])
		{
			lk->eq[g_items[i].slot] = i;
			pris[g_items[i].slot] = 1;
		}
}

static void	coll_compte(int c, int g, int *own, int *tot, long *manque)
{
	int	i;

	*own = 0;
	*tot = 0;
	*manque = 0;
	for (i = 0; i < g_nitems; i++)
		if (coll_piece(c, g, i))
		{
			(*tot)++;
			if (item_owned(i))
				(*own)++;
			else if (g_items[i].price > 0)
				*manque += item_prix(i);
		}
}

static void	coll_libelle(int code, char *b, size_t n)
{
	int	g;

	g = code % 3;
	snprintf(b, n, "%s%s%s", coll_nom(code / 3), g ? " · " : "",
		g == 1 ? L("fille", "girl") : (g == 2 ? L("garçon", "boy") : ""));
}

static int	list_items(const t_shopst *s, int *ids, int max)
{
	int	n;
	int	i;
	int	g;
	int	slot;

	n = 0;
	slot = tab_slot(s->tab);
	if (s->tab == TAB_PERSO)
	{
		for (i = 0; i < g_nperso && n < max; i++)
			if ((!s->wardrobe || perso_possede(i)) && !(g_perso[i].cat == PC_TENUE && g_perso[i].val > 1
				&& !perso_possede(i) && !perso_possede(i - 1)))
				ids[n++] = i;
	}
	else if (s->tab == TAB_COLL)
	{
		for (i = 1; i < g_ncollections; i++)
			for (g = 0; g < 3; g++)
				if (n < max && coll_a_genre(i, g))
					ids[n++] = i * 3 + g;
	}
	else if (slot >= 0)
	{
		for (i = 0; i < g_nitems && n < max; i++)
			if ((s->q[0] || g_items[i].slot == slot) && (!s->wardrobe || item_owned(i)) && objet_cherche(s, i))
				ids[n++] = i;
	}
	else if (s->tab == NSLOT)
	{
		for (i = 0; i < g_ntheme && n < max; i++)
			if (!s->wardrobe || g_save.themes[i] == '1')
				ids[n++] = i;
	}
	else
		for (i = 0; i < NTITLE && n < max; i++)
			if (!s->wardrobe || g_save.titles[i] == '1')
				ids[n++] = i;
	return (n);
}

static const char	*tab_name(int tab)
{
	if (tab == TAB_COLL)
		return (L("Collections", "Collections"));
	if (tab == TAB_PERSO)
		return (L("Personnalisation", "Personalisation"));
	if (tab < NSLOT)
		return (L(g_slot_fr[tab_slot(tab)], g_slot_en[tab_slot(tab)]));
	if (tab == NSLOT)
		return (L("Thèmes de couleur", "Color themes"));
	return (L("Titres (1000)", "Titles (1000)"));
}

static void	puce(int *x, int y, const char *touche, const char *quoi)
{
	at(*x, y);
	bgc(mix(theme()->bg, theme()->accent, 0.45));
	fg(rgb(255, 255, 255));
	outf(" %s ", touche);
	bgc(theme()->bg);
	fg(theme()->text);
	outf(" %s", quoi);
	*x += ulen(touche) + ulen(quoi) + 6;
}

static int	ordre_onglets(const t_shopst *s, int *t)
{
	int	n;
	int	i;

	n = 0;
	if (s->wardrobe)
		t[n++] = NTAB;
	t[n++] = TAB_COLL;
	for (i = 0; i < NTAB; i++)
		t[n++] = i;
	t[n++] = TAB_PERSO;
	return (n);
}

static int	rang_onglet(const t_shopst *s, int *total)
{
	int	t[NTAB + 3];
	int	i;

	*total = ordre_onglets(s, t);
	for (i = 0; i < *total; i++)
		if (t[i] == s->tab)
			return (i + 1);
	return (1);
}

static int	onglet_suivant(const t_shopst *s, int sens)
{
	int	t[NTAB + 3];
	int	n;
	int	i;

	n = ordre_onglets(s, t);
	for (i = 0; i < n && t[i] != s->tab; i++)
		;
	if (i == n)
		i = 0;
	return (t[(i + (sens > 0 ? 1 : n - 1)) % n]);
}

static void	coins(int x, int y, int amount)
{
	long	t0;
	long	t;
	int		i;
	char	tmp[40];

	t0 = now_ms();
	while ((t = now_ms() - t0) < anim_ms(650))
	{
		for (i = 0; i < 10; i++)
		{
			at(x + (int)(cos(i * 0.63) * t / 40.0), y + (int)(sin(i * 0.63) * t / 120.0));
			fg(mix(rgb(255, 215, 0), theme()->bg, t / 650.0));
			out("◈");
		}
		snprintf(tmp, sizeof(tmp), "-%d ◈", amount);
		text_at(x - 2, y - 1 - (int)(t / 230), mix(rgb(255, 215, 0), theme()->bg, t / 650.0), tmp);
		flush();
		sleep_ms(25);
	}
}

static int	price_of(const t_shopst *s, int id)
{
	if (s->tab == TAB_COLL)
		return (0);
	if (s->tab == TAB_PERSO)
		return (g_perso[id].prix);
	if (tab_slot(s->tab) >= 0)
		return (g_items[id].price < 0 ? -1 : item_prix(id));
	if (s->tab == NSLOT)
		return (g_themes[id].price);
	return (title_price(id));
}

static int	owns(const t_shopst *s, int id)
{
	if (s->tab == TAB_COLL)
		return (0);
	if (s->tab == TAB_PERSO)
		return (perso_possede(id));
	if (tab_slot(s->tab) >= 0)
		return (item_owned(id));
	if (s->tab == NSLOT)
		return (g_save.themes[id] == '1');
	return (g_save.titles[id] == '1');
}

static int	equipped(const t_shopst *s, int id)
{
	if (s->tab == TAB_COLL)
		return (0);
	if (s->tab == TAB_PERSO)
		return (perso_choisi(id));
	if (tab_slot(s->tab) >= 0)
		return (g_save.look.eq[g_items[id].slot] == id);
	if (s->tab == NSLOT)
		return (!strcmp(g_save.theme, g_themes[id].id));
	return (g_save.title == id);
}

static void	count_achs(void)
{
	int	i;
	int	n;

	for (n = 0, i = 0; i < g_nitems; i++)
		n += item_owned(i) && g_items[i].price > 0;
	if (n >= 10)
		ach_give(13);
	for (n = 0, i = 0; i < NTITLE; i++)
		n += g_save.titles[i] == '1';
	if (n >= 25)
		ach_give(14);
	for (n = 0, i = 0; i < NSLOT; i++)
		n += g_save.look.eq[i] >= 0 && g_items[g_save.look.eq[i]].price >= 0
			&& !strstr(g_items[g_save.look.eq[i]].id, "_aucun");
	if (n >= NSLOT - 1)
		ach_give(17);
	if (g_save.octets >= 1000)
		ach_give(15);
}

static void	equip(const t_shopst *s, int id)
{
	if (s->tab == TAB_PERSO)
		perso_choisir(id);
	else if (tab_slot(s->tab) >= 0)
		g_save.look.eq[g_items[id].slot] = id;
	else if (s->tab == NSLOT)
		snprintf(g_save.theme, sizeof(g_save.theme), "%s", g_themes[id].id);
	else
		g_save.title = id;
}

static void	coll_entree(const t_shopst *s, int code, int x, int y)
{
	const char	*it[3];
	char		a[120];
	char		b[120];
	char		titre[120];
	int			own;
	int			tot;
	long		manque;
	int			n;
	int			r;
	int			i;

	coll_compte(code / 3, code % 3, &own, &tot, &manque);
	coll_libelle(code, titre, sizeof(titre));
	n = 0;
	snprintf(a, sizeof(a), L("Porter toute la tenue (%d/%d pièces)", "Wear the whole outfit (%d/%d pieces)"), own, tot);
	it[n++] = a;
	if (!s->wardrobe && manque > 0)
	{
		snprintf(b, sizeof(b), L("Acheter les pièces manquantes (%ld ◈)", "Buy the missing pieces (%ld ◈)"), manque);
		it[n++] = b;
	}
	it[n++] = L("Annuler", "Cancel");
	r = tdf_choix(x, y, titre, it, n);
	if (r < 0 || r == n - 1)
		return ;
	if (r == 1)
	{
		if (g_save.octets < manque)
		{
			toast(L("PAS ASSEZ D'OCTETS", "NOT ENOUGH OCTETS"), titre, rgb(255, 90, 100));
			return ;
		}
		for (i = 0; i < g_nitems; i++)
			if (coll_piece(code / 3, code % 3, i) && !item_owned(i) && g_items[i].price > 0)
			{
				g_save.octets -= item_prix(i);
				item_own(i);
			}
	}
	for (i = 0; i < g_nitems; i++)
		if (coll_piece(code / 3, code % 3, i) && item_owned(i))
			g_save.look.eq[g_items[i].slot] = i;
	count_achs();
	save_write();
}

static int	g_onglet_depart = -1;
static char	g_svg_msg[2][400];
static long	g_svg_fin;

static void	puce_nouveau(int *x, int y)
{
	if (!tdf_nouveau("3.5"))
		return ;
	at(*x - 2, y);
	tdf_badge_new();
	*x += 5;
}

static t_rgb	svg_couleur(const t_canvas *c, int i)
{
	if (!c->a[i])
		return (rgb(13, 17, 23));
	return (c->px[i]);
}

static int	svg_meme(t_rgb a, t_rgb b)
{
	return (a.r == b.r && a.g == b.g && a.b == b.b);
}

static int	svg_garde(const t_canvas *c, const t_canvas *base, int i)
{
	if (!base)
		return (c->a[i] != 0);
	return (!svg_meme(svg_couleur(c, i), svg_couleur(base, i)));
}

static void	svg_pixels(FILE *f, const t_canvas *c, const t_canvas *base)
{
	t_rgb	a;
	int		x;
	int		y;
	int		d;

	for (y = 0; y < c->h; y++)
		for (x = 0; x < c->w; x = d)
		{
			d = x + 1;
			if (!svg_garde(c, base, y * c->w + x))
				continue ;
			a = svg_couleur(c, y * c->w + x);
			while (d < c->w && svg_garde(c, base, y * c->w + d) && svg_meme(svg_couleur(c, y * c->w + d), a))
				d++;
			fprintf(f, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"1\" fill=\"#%02x%02x%02x\"/>",
				x, y, d - x, a.r & 255, a.g & 255, a.b & 255);
		}
}

static void	exporter_svg(void)
{
	t_canvas	cv[12];
	char		path[700];
	FILE		*f;
	int			ok;
	int			i;

	snprintf(path, sizeof(path), "%s/chevalier_des_fous.svg", getenv("HOME") ? getenv("HOME") : ".");
	for (i = 0; i < 12; i++)
	{
		cv_init(&cv[i], 28, 32);
		avatar_draw(&cv[i], 0, 0, &g_save.look, 1 + i * 400L);
	}
	f = fopen(path, "w");
	ok = f != NULL;
	if (f)
	{
		fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"224\" height=\"256\" viewBox=\"0 0 28 32\" shape-rendering=\"crispEdges\">\n<rect width=\"28\" height=\"32\" fill=\"#0d1117\"/>\n");
		svg_pixels(f, &cv[0], NULL);
		for (i = 1; i < 12; i++)
		{
			fprintf(f, "\n<g visibility=\"hidden\"><animate attributeName=\"visibility\" values=\"hidden;visible;hidden\" keyTimes=\"0;%.4f;%.4f\" calcMode=\"discrete\" dur=\"4.8s\" repeatCount=\"indefinite\"/>",
				i / 12.0, (i + 1) / 12.0);
			svg_pixels(f, &cv[i], &cv[0]);
			fprintf(f, "</g>");
		}
		fprintf(f, "\n</svg>\n");
		fclose(f);
	}
	for (i = 0; i < 12; i++)
		cv_free(&cv[i]);
	snprintf(g_svg_msg[0], sizeof(g_svg_msg[0]), ok ? L("Exporté : %s", "Exported: %s")
		: L("Impossible d'écrire %s", "Cannot write %s"), path);
	snprintf(g_svg_msg[1], sizeof(g_svg_msg[1]), "%s",
		L("Mets-le dans ton dépôt GitHub, puis dans ton README : <img src=\"chevalier_des_fous.svg\">",
			"Put it in your GitHub repository, then in your README: <img src=\"chevalier_des_fous.svg\">"));
	g_svg_fin = now_ms() + 9000;
}


void	tdf_look_collection(int c, t_look *lk)
{
	look_default(lk);
	if (c > 0 && c < g_ncollections)
		coll_look(c, 0, lk);
}

void	tdf_boutique(int onglet)
{
	g_onglet_depart = onglet;
	screen_shop(0);
}

static void	perso_apercu(int tab, int id, int x, const t_look *lk, int title, long t)
{
	const char	*lignes[3];
	t_rgb		c;
	int			cat;
	int			i;
#ifndef TDF_PRINTF
	double		ph;
#endif

	if (tab != TAB_PERSO || id < 0 || g_perso[id].cat == PC_TEINTURE || g_perso[id].cat == PC_TENUE)
	{
		avatar_panel(x, 3, lk, title, t);
		return ;
	}
	cat = g_perso[id].cat;
	perso_essai(id);
	if (cat == PC_EMBLEME || cat == PC_CADRE)
		avatar_panel(x, 3, lk, title, t);
	else if (cat == PC_BULLE)
	{
		if (perso_couleur_cadre(PC_BULLE, &c))
			box(x, 5, 30, 6, c);
		text_at(x + 8, 6, rgb(255, 190, 70), L("Le savais-tu ?", "Did you know?"));
		text_at(x + 2, 7, rgb(255, 255, 85), L("La moulinette juge le code,", "The moulinette judges code,"));
		text_at(x + 2, 8, rgb(255, 255, 85), L("jamais la personne.", "never the person."));
	}
	else if (cat == PC_CURSEUR)
	{
		lignes[0] = L("Tester mon projet", "Test my project");
		lignes[1] = L("Mode correction", "Grading mode");
		lignes[2] = L("Exam en C", "C exam");
		for (i = 0; i < 3; i++)
		{
			at(x, 5 + i * 2);
			if (i == 0)
			{
				bgc(mix(theme()->bg, theme()->accent, 0.22));
				fg(theme()->accent2);
			}
			else
				fg(theme()->text);
			outf(" %s %-24s", i == 0 ? tdf_curseur() : " ", lignes[i]);
			bgc(theme()->bg);
		}
	}
	else
	{
#ifndef TDF_PRINTF
		ph = g_phase;
		g_phase = x + fmod(t / 22.0, 80.0) - 25.0;
		titre_bloc(x, 3, "FOUS", t);
		fou_petit(x, 9);
		g_phase = ph;
#else
		avatar_panel(x, 3, lk, title, t);
#endif
	}
	perso_essai(-1);
}

void	screen_shop(int wardrobe)
{
	t_shopst	s;
	int			ids[NTITLE];
	int			n;
	int			k;
	int			i;
	int			x;
	int			id;
	int			rows;
	long		t;
	long		shake;
	t_look		lk;
	int			title;
	char		tmp[200];
	char		tn[80];
	int			apercu;
	int			srch;
	int			y0;
	int			r1;
	int			rt;
	size_t		lq;

	memset(&s, 0, sizeof(s));
	s.wardrobe = wardrobe != 0;
	s.jump = 1;
	if (wardrobe == 2)
	{
		s.tab = NTAB;
		s.jump = 0;
	}
	if (g_onglet_depart > 0)
	{
		s.tab = g_onglet_depart == 1 ? TAB_COLL : TAB_PERSO;
		s.jump = 0;
	}
	g_onglet_depart = -1;
	shake = 0;
	cls();
	while (1)
	{
		t = now_ms();
		n = s.tab == NTAB ? 1 + perso_tenues() : list_items(&s, ids, NTITLE);
		srch = tab_slot(s.tab) >= 0;
		y0 = srch ? 5 : 4;
		if (s.jump && s.tab != NTAB && s.tab != TAB_COLL && s.tab != TAB_PERSO)
		{
			s.jump = 0;
			for (i = 0; i < n; i++)
				if (equipped(&s, ids[i]))
					s.sel = i;
		}
		if (s.sel >= n)
			s.sel = n ? n - 1 : (srch ? -1 : 0);
		if (s.sel < -1 || (s.sel == -1 && !srch))
			s.sel = 0;
		rows = term_rows() - (srch ? 16 : 9);
		if (rows > 14)
			rows = 14;
		if (rows < 3)
			rows = 3;
		if (s.sel >= 0 && s.sel < s.top)
			s.top = s.sel;
		if (s.sel >= s.top + rows)
			s.top = s.sel - rows + 1;
		if (s.top < 0)
			s.top = 0;
		id = n && s.tab != NTAB && s.sel >= 0 ? ids[s.sel] : -1;
		lk = g_save.look;
		title = g_save.title;
		apercu = s.tab == NTAB && tdf_tenues_apercu(s.sel, &lk);
		if (id >= 0 && tab_slot(s.tab) >= 0)
			lk.eq[g_items[id].slot] = id;
		else if (id >= 0 && s.tab == TAB_COLL)
			coll_look(id / 3, id % 3, &lk);
		else if (id >= 0 && s.tab == NSLOT + 1)
			title = id;
		x = (term_cols() - 78) / 2;
		if (x < 0)
			x = 0;
		bgc(theme()->bg);
		frame();
		center(0, mix(theme()->accent, theme()->accent2, 0.5 + 0.5 * sin(t / 300.0)),
			wardrobe ? L("◈  G A R D E - R O B E  ◈", "◈  W A R D R O B E  ◈")
			: L("◈  B O U T I Q U E   D E S   F O U S  ◈", "◈  T H E   C R A Z Y   S H O P  ◈"));
		snprintf(tmp, sizeof(tmp), "%ld ◈", g_save.octets);
		text_at(x + 78 - ulen(tmp) + (shake > t ? rand() % 3 - 1 : 0), 0,
			shake > t ? rgb(255, 80, 90) : rgb(255, 215, 0), tmp);
		r1 = rang_onglet(&s, &rt);
		if (s.q[0])
			snprintf(tmp, sizeof(tmp), L("Recherche « %s » : %d objet(s)", "Search '%s': %d item(s)"), s.q, n);
		else
			snprintf(tmp, sizeof(tmp), "◀  %s  ▶   (%d/%d)", s.tab == NTAB ? L("Tenues", "Outfits") : tab_name(s.tab), r1, rt);
		text_at(x, 2, theme()->accent, tmp);
		if (!s.q[0] && ((s.tab == NTAB && tdf_nouveau("3.2"))
			|| ((s.tab == TAB_COLL || s.tab == TAB_PERSO) && tdf_nouveau("3.5"))))
		{
			at(x + ulen(tmp) + 2, 2);
			tdf_badge_new();
		}
		if (s.tab == NTAB)
			tdf_tenues_lister(x, 4, s.sel);
		if (srch)
		{
			at(x, 4);
			if (s.sel == -1)
				bgc(mix(theme()->bg, theme()->accent, 0.2));
			fg(s.q[0] || s.sel == -1 ? theme()->accent2 : theme()->dim);
			snprintf(tn, sizeof(tn), "%s %s%s", s.sel == -1 ? tdf_curseur() : " ", L("Rechercher : ", "Search: "), s.q);
			outf(" %s%s", tn, s.sel == -1 && (t / 500) % 2 ? "_" : " ");
			outf("%*s", 42 - ulen(tn) > 0 ? 42 - ulen(tn) : 1, "");
			bgc(theme()->bg);
		}
		for (i = s.top; s.tab != NTAB && i < n && i < s.top + rows; i++)
		{
			at(x, y0 + i - s.top);
			if (i == s.sel)
				bgc(mix(theme()->bg, theme()->accent, 0.2));
			fg(equipped(&s, ids[i]) ? rgb(80, 230, 140) : theme()->text);
			if (tab_slot(s.tab) >= 0)
				snprintf(tn, sizeof(tn), "%s", L(g_items[ids[i]].fr, g_items[ids[i]].en));
			else if (s.tab == TAB_COLL)
				coll_libelle(ids[i], tn, sizeof(tn));
			else if (s.tab == TAB_PERSO)
				snprintf(tn, sizeof(tn), "%s", L(g_perso[ids[i]].fr, g_perso[ids[i]].en));
			else if (s.tab == NSLOT)
				snprintf(tn, sizeof(tn), "%s", g_themes[ids[i]].name);
			else
				title_name(ids[i], tn, sizeof(tn));
			outf(" %s ", i == s.sel ? tdf_curseur() : " ");
			out(tn);
			outf("%*s", 30 - ulen(tn) > 0 ? 30 - ulen(tn) : 1, "");
			if (s.tab == TAB_COLL)
			{
				coll_compte(ids[i] / 3, ids[i] % 3, &r1, &rt, &shake);
				shake = 0;
				fg(r1 == rt ? rgb(80, 230, 140) : theme()->dim);
				if (r1 == rt)
					out(L("complète", "complete"));
				else
					outf("%d/%d", r1, rt);
				if (ids[i] / 3 == tdf_promo_coll() && r1 < rt)
				{
					fg(rgb(255, 120, 200));
					out("  -20 %");
				}
			}
			else if (equipped(&s, ids[i]))
				out(L("ÉQUIPÉ  ", "EQUIPPED"));
			else if (owns(&s, ids[i]))
				out(L("possédé ", "owned   "));
			else if (price_of(&s, ids[i]) < 0)
			{
				fg(rgb(255, 200, 80));
				out(L("exclusif", "exclusive"));
			}
			else
			{
				fg(g_save.octets >= price_of(&s, ids[i]) ? rgb(255, 215, 0) : theme()->dim);
				outf("%4d ◈  ", price_of(&s, ids[i]));
				if (tab_slot(s.tab) >= 0 && tdf_promo(ids[i]))
				{
					fg(rgb(255, 120, 200));
					out("-20 %");
				}
			}
			bgc(theme()->bg);
		}
		if (!n)
			text_at(x, y0, theme()->dim, s.q[0] ? L("Aucun objet ne porte ce nom.", "No item has this name.")
				: L("Rien ici pour l'instant. Passe à la boutique !", "Nothing here yet. Visit the shop!"));
		perso_apercu(s.tab, id, x + 50, &lk, title, t);
		if (s.tab == NTAB)
			text_at(x + 50, 24 > term_rows() - 3 ? term_rows() - 3 : 24, apercu ? rgb(255, 200, 80) : rgb(80, 230, 140),
				apercu ? L("Aperçu de cette tenue", "Preview of this outfit") : L("Ton chevalier, tel qu'il est équipé", "Your knight, as equipped"));
		else if (id >= 0 && tab_slot(s.tab) >= 0 && !equipped(&s, id))
			text_at(x + 50, 24 > term_rows() - 3 ? term_rows() - 3 : 24, rgb(255, 200, 80),
				L("Aperçu : pas encore équipé (Entrée)", "Preview: not equipped yet (Enter)"));
		else if (id >= 0 && tab_slot(s.tab) >= 0)
			text_at(x + 50, 24 > term_rows() - 3 ? term_rows() - 3 : 24, rgb(80, 230, 140),
				L("Ton chevalier, tel qu'il est équipé", "Your knight, as equipped"));
		if (s.tab == TAB_PERSO && id >= 0 && g_perso[id].cat <= PC_CURSEUR)
			text_at(x + 50, 24 > term_rows() - 3 ? term_rows() - 3 : 24, rgb(255, 200, 80),
				L("Visible dans le menu principal", "Visible in the main menu"));
		if (s.tab == NSLOT && id >= 0)
		{
			for (i = 0; i < 6; i++)
				fill(x + 50 + i * 4, 23 > term_rows() - 2 ? term_rows() - 2 : 23, 3, 1,
					((t_rgb[]){g_themes[id].accent, g_themes[id].accent2, g_themes[id].wall,
						g_themes[id].floor, g_themes[id].text, g_themes[id].bg})[i]);
		}
		i = s.tab == NTAB ? 12 : y0 + 1 + (n < rows ? n : rows);
		if (id >= 0 && srch)
		{
			snprintf(tn, sizeof(tn), "%s · %s", L(g_slot_fr[g_items[id].slot], g_slot_en[g_items[id].slot]),
				coll_nom(g_items[id].collection));
			text_clip(x + 1, i, theme()->dim, tn, 46);
			if (item_histoire(id))
				i = text_wrap(x + 1, i + 1, i + 5, 46, mix(theme()->text, theme()->dim, 0.35), item_histoire(id));
			i += 2;
		}
		k = x;
		if (!(srch && s.q[0] && !n))
		{
			puce(&k, i, L("Entrée", "Enter"), s.tab == NTAB || s.tab == TAB_COLL ? L("choisir", "choose")
				: wardrobe ? L("équiper", "equip") : L("acheter / équiper", "buy / equip"));
			puce(&k, i, "V", L("voir en grand", "see it large"));
		}
		k = x;
		puce(&k, i + 2, "◀ ▶", wardrobe ? L("autres rayons, dont Tenues", "other sections, Outfits included")
			: L("autres rayons", "other sections"));
		if (srch)
		{
			puce(&k, i + 2, "/", L("rechercher", "search"));
			puce_nouveau(&k, i + 2);
		}
		if (srch && perso_teinte_suivante(0))
		{
			puce(&k, i + 2, "C", L("teinture", "dye"));
			puce_nouveau(&k, i + 2);
		}
		if (wardrobe && i + 4 < term_rows() - 1)
		{
			k = x;
			puce(&k, i + 4, "E", L("exporter mon chevalier en SVG", "export my knight as SVG"));
			puce_nouveau(&k, i + 4);
		}
		if (wardrobe && g_svg_fin > t && i + 7 < term_rows() - 1)
		{
			k = text_wrap(x, i + 6, term_rows() - 2, 46, rgb(80, 230, 140), g_svg_msg[0]);
			text_wrap(x, k + 1, term_rows() - 2, 46, theme()->dim, g_svg_msg[1]);
		}
		foot_line(x, L("▲ ▼ choisir   Échap : retour", "▲ ▼ pick   Esc: back"));
		if (s.tab == NSLOT + 1)
			foot_line(x, L("+ / - : sauter de 20   r : titre au hasard", "+ / -: jump 20   r: random title"));
		flush();
		k = key_read(40);
		if (srch && k == '/' && s.sel != -1)
		{
			s.sel = -1;
			s.top = 0;
			continue ;
		}
		if (srch && s.sel == -1 && k >= 32 && k != 127 && k < 1000 && strlen(s.q) + 4 < sizeof(s.q))
		{
			lq = strlen(s.q);
			s.q[lq] = (char)k;
			s.q[lq + 1] = '\0';
			s.top = 0;
			cls();
			continue ;
		}
		if (srch && s.sel == -1 && (k == 127 || k == 8))
		{
			lq = strlen(s.q);
			while (lq > 0 && ((unsigned char)s.q[lq - 1] & 0xC0) == 0x80)
				lq--;
			if (lq > 0)
				lq--;
			s.q[lq] = '\0';
			cls();
			continue ;
		}
		if (k == 27 && s.q[0])
		{
			s.q[0] = '\0';
			s.sel = -1;
			cls();
			continue ;
		}
		k = key_dir(k);
		if (key_quit(k) || k == 127 || k == 8)
			break ;
		if (k == 1002 || k == 1003)
		{
			s.tab = onglet_suivant(&s, k == 1002 ? 1 : -1);
			s.q[0] = '\0';
			s.sel = 0;
			s.top = 0;
			s.jump = 1;
			cls();
		}
		else if (s.tab == NTAB && (k == '\r' || k == '\n' || k == ' '))
		{
			tdf_tenues_entree(s.sel, x + 30, 5 + s.sel);
			cls();
		}
		else if (s.tab == TAB_COLL && (k == '\r' || k == '\n' || k == ' ') && id >= 0)
		{
			coll_entree(&s, id, x + 20, y0 + s.sel - s.top);
			cls();
		}
		else if (srch && s.sel == -1 && (k == '\r' || k == '\n') && n)
			s.sel = 0;
		else if (k == 1000 && s.sel > (srch ? -1 : 0))
			s.sel--;
		else if (k == 1001 && s.sel < n - 1)
			s.sel++;
		else if (k == '+' && n)
			s.sel = s.sel + 20 < n ? s.sel + 20 : n - 1;
		else if (k == '-')
			s.sel = s.sel - 20 > 0 ? s.sel - 20 : 0;
		else if ((k == 'c' || k == 'C') && id >= 0 && srch && item_owned(id)
			&& g_save.look.eq[g_items[id].slot] == id && perso_teinte_suivante(g_save.look.col[g_items[id].slot]) != g_save.look.col[g_items[id].slot])
		{
			g_save.look.col[g_items[id].slot] = perso_teinte_suivante(g_save.look.col[g_items[id].slot]);
			save_write();
		}
		else if ((k == 'e' || k == 'E') && wardrobe)
			exporter_svg();
		else if (k == 'v' || k == 'V')
		{
			tdf_grand_apercu(&lk, title);
			cls();
		}
		else if (k == 'r' && n && s.tab == NSLOT + 1)
			s.sel = rand() % n;
		else if ((k == '\r' || k == '\n' || k == ' ') && id >= 0)
		{
			if (!owns(&s, id))
			{
				if (price_of(&s, id) < 0)
				{
					if (tab_slot(s.tab) >= 0 && g_items[id].collection == 18)
						toast(L("EXCLUSIF", "EXCLUSIVE"), L("à gagner avec les Défis de Noël : une pièce tous les 5 défis réussis",
								"won with the Christmas challenges: one piece every 5 challenges passed"), rgb(230, 70, 80));
					else
						toast(L("EXCLUSIF", "EXCLUSIVE"), L("réservé aux Vétérans de la Libft (testeur printf)",
								"for Libft Veterans only (printf tester)"), rgb(255, 200, 80));
					cls();
					continue ;
				}
				if (g_save.octets < price_of(&s, id))
				{
					shake = now_ms() + 500;
					continue ;
				}
				g_save.octets -= price_of(&s, id);
				if (s.tab == TAB_PERSO)
					perso_acheter(id);
				else if (tab_slot(s.tab) >= 0)
					item_own(id);
				else if (s.tab == NSLOT)
					g_save.themes[id] = '1';
				else
					g_save.titles[id] = '1';
				coins(x + 36, 5 + s.sel - s.top, price_of(&s, id));
			}
			equip(&s, id);
			count_achs();
			save_write();
		}
	}
	cls();
}

static const char	*opt_val(int i, char *buf)
{
	static const char	*anim[3][2] = {{"normales", "normal"}, {"rapides", "fast"},
		{"aucune", "none"}};
	static const char	*keys[3] = {"flèches + ZQSD", "flèches + WASD", "flèches + HJKL"};
	static const char	*aud[3][2] = {{"auto", "auto"}, {"toujours", "always"},
		{"jamais", "never"}};

	if (i == 0)
		return (L(anim[g_save.cfg.anim][0], anim[g_save.cfg.anim][1]));
	if (i == 1)
		return (g_save.cfg.col256 ? "256" : L("24 bits (millions)", "24-bit (millions)"));
	if (i == 2)
		return (langue_nom(g_save.cfg.lang));
	if (i == 3)
		return (keys[g_save.cfg.keys]);
	if (i == 4)
		return (g_save.cfg.sound ? L("activé", "on") : L("coupé", "off"));
	if (i == 5)
		return (theme()->name);
	if (i == 6)
		return (((const char *[3]){L("aucune (le cas seul)", "none (the case only)"),
			L("+ la ligne de ton code", "+ your code line"),
			L("+ la ligne et un conseil", "+ line and advice")})[g_save.cfg.help]);
	if (i == 7)
		return (sprintf(buf, "%d s", g_save.cfg.tmo), buf);
	if (i >= 8 && i <= 11)
		return (((int []){g_save.cfg.asan, g_save.cfg.ubsan, g_save.cfg.valg,
				g_save.cfg.norm})[i - 8] ? L("oui", "yes") : L("non", "no"));
	if (i == 12)
		return (L(aud[g_save.cfg.audit][0], aud[g_save.cfg.audit][1]));
	if (i == 13)
		return (g_save.login);
	if (i == 15)
		return (g_save.cfg.lore == 2 ? L("non", "no") : L("oui", "yes"));
	if (i == 16 && !g_save.cfg.rendu)
		return (sprintf(buf, "auto (%s)", rendu_nom(rendu_palier())), buf);
	if (i == 16)
		return (rendu_nom(rendu_palier()));
	if (i == 17)
		return (sprintf(buf, "%d %%", rendu_deploiement(NULL)), buf);
	return ("");
}

static void	opt_change(int i, int d)
{
	static const int	tmo[4] = {10, 30, 60, 120};
	int					k;

	if (i == 0)
		g_save.cfg.anim = (g_save.cfg.anim + 3 + d) % 3;
	else if (i == 1)
		g_save.cfg.col256 = !g_save.cfg.col256;
	else if (i == 2)
		g_save.cfg.lang = (g_save.cfg.lang + NLANG + d) % NLANG;
	else if (i == 3)
		g_save.cfg.keys = (g_save.cfg.keys + 3 + d) % 3;
	else if (i == 4)
		g_save.cfg.sound = !g_save.cfg.sound;
	else if (i == 5)
	{
		for (k = 0; k < g_ntheme && strcmp(g_themes[k].id, g_save.theme); k++)
			;
		do
			k = (k + g_ntheme + d) % g_ntheme;
		while (g_save.themes[k] != '1');
		snprintf(g_save.theme, sizeof(g_save.theme), "%s", g_themes[k].id);
	}
	else if (i == 6)
		g_save.cfg.help = (g_save.cfg.help + 3 + d) % 3;
	else if (i == 7)
	{
		for (k = 0; k < 4 && tmo[k] != g_save.cfg.tmo; k++)
			;
		g_save.cfg.tmo = tmo[(k + 4 + d) % 4];
	}
	else if (i == 8)
		g_save.cfg.asan = !g_save.cfg.asan;
	else if (i == 9)
		g_save.cfg.ubsan = !g_save.cfg.ubsan;
	else if (i == 10)
		g_save.cfg.valg = !g_save.cfg.valg;
	else if (i == 11)
		g_save.cfg.norm = !g_save.cfg.norm;
	else if (i == 12)
		g_save.cfg.audit = (g_save.cfg.audit + 3 + d) % 3;
	else if (i == 15)
		g_save.cfg.lore = g_save.cfg.lore == 2 ? 1 : 2;
	else if (i == 16)
	{
		k = g_save.cfg.rendu;
		do
			k = (k + 5 + d) % 5;
		while (k && !rendu_dispo(k - 1));
		g_save.cfg.rendu = k;
	}
}

int	confirm(const char *q)
{
	int	k;

	fill(0, term_rows() / 2 - 2, term_cols(), 5, mix(theme()->bg, rgb(255, 60, 60), 0.2));
	center(term_rows() / 2 - 1, rgb(255, 120, 120), q);
	center(term_rows() / 2 + 1, theme()->text, L("o : oui   n : non", "y: yes   n: no"));
	flush();
	while ((k = key_read(100)) < 0)
		;
	return (k == 'o' || k == 'y' || k == 'O' || k == 'Y');
}

void	screen_settings(void)
{
	static const int	ids[18] = {0, 1, 16, 17, 2, 3, 4, 5, 15, 6, 7, 8, 9, 10, 11, 12, 13, 14};
	static int			row;
	const char			*lab[18];
	char				buf[64];
	int					k;
	int					r;
	int					i;
	int					sel;
	int					x;

	cls();
	while (1)
	{
		lab[0] = L("Animations", "Animations");
		lab[1] = L("Couleurs", "Colors");
		lab[2] = L("Langue", "Language");
		lab[3] = L("Touches", "Keys");
		lab[4] = L("Son (bip)", "Sound (beep)");
		lab[5] = L("Thème (ceux que tu possèdes)", "Theme (owned ones)");
		lab[6] = L("Niveau d'aide", "Help level");
		lab[7] = L("Temps max par test", "Max time per test");
		lab[8] = "AddressSanitizer";
		lab[9] = "UndefinedBehaviorSanitizer";
		lab[10] = L("Repasser sous valgrind", "Rerun under valgrind");
		lab[11] = L("Norminette", "Norminette");
		lab[12] = L("Audit moulinette", "Moulinette audit");
		lab[13] = L("Pseudo", "Nickname");
		lab[14] = L("Remettre la sauvegarde à zéro", "Reset the save");
		lab[15] = L("Histoire et cinématiques", "Story and cutscenes");
		lab[16] = L("Rendu des images", "Image rendering");
		lab[17] = L("Déploiement graphique", "Graphics deployment");
		x = (term_cols() - 72) / 2;
		if (x < 0)
			x = 0;
		bgc(theme()->bg);
		frame();
		center(1, theme()->accent2, L("P A R A M È T R E S", "S E T T I N G S"));
		sel = ids[row];
		for (r = 0; r < 18; r++)
		{
			i = ids[r];
			at(x, 3 + r);
			if (i == sel)
				bgc(mix(theme()->bg, theme()->accent, 0.2));
			fg(i == 14 ? rgb(255, 120, 120) : theme()->text);
			outf(" %s %s%*s", i == sel ? tdf_curseur() : " ", lab[i], 33 - ulen(lab[i]), "");
			fg(theme()->accent);
			if (i < 13 || i == 15 || i == 16)
				outf("◀ %s ▶", opt_val(i, buf));
			else if (i == 17)
				outf("%s  (Entrée : détail)", opt_val(i, buf));
			else if (i == 13)
				outf("%s  (Entrée)", opt_val(i, buf));
			outf("   ");
			bgc(theme()->bg);
		}
		text_at(x, 21, theme()->dim, L("Les réglages des tests (temps, sanitizers, valgrind, audit)",
				"Test settings (time, sanitizers, valgrind, audit)"));
		if (sel == 11)
			text_at(x, 22, theme()->dim, L("La Norme reste obligatoire à l'entraînement.",
					"The Norm stays required in training."));
		else
			text_at(x, 22, theme()->dim, L("s'appliquent au prochain « Relancer les tests ».",
					"apply to the next \"Run the tests again\"."));
		foot_line(x, L("▲ ▼ choisir   ◀ ▶ changer   Échap : retour",
				"▲ ▼ pick   ◀ ▶ change   Esc: back"));
		flush();
		k = key_dir(key_read(60));
		if (key_quit(k) || k == 127 || k == 8)
			break ;
		if (k == 1000)
			row = (row + 17) % 18;
		else if (k == 1001)
			row = (row + 1) % 18;
		else if ((k == 1002 || k == 1003) && (sel < 13 || sel == 15 || sel == 16))
		{
			opt_change(sel, k == 1002 ? 1 : -1);
			save_write();
			cls();
		}
		else if ((k == '\r' || k == '\n' || k == ' ') && sel == 17)
		{
			screen_rendu();
			cls();
		}
		else if ((k == '\r' || k == '\n' || k == ' ') && sel == 13)
		{
			screen_login();
			cls();
		}
		else if ((k == '\r' || k == '\n' || k == ' ') && sel == 14)
		{
			if (confirm(L("Tout effacer ? XP, Octets, objets, boss, entraînement...",
						"Erase everything? XP, Octets, items, bosses, training..."))
				&& confirm(L("Vraiment ? C'est définitif.", "Really? This is final.")))
			{
				t_cfg	keep;
				char	login[32];

				keep = g_save.cfg;
				snprintf(login, sizeof(login), "%s", g_save.login);
				memset(g_save.ach, '0', 32);
				g_save.xp = 0;
				g_save.octets = 0;
				g_save.runs = 0;
				g_save.boss[0] = 0;
				g_save.boss[1] = 0;
				g_save.boss[2] = 0;
				memset(g_save.exo, '0', NEXO);
				memset(g_save.cleared, '0', NFN);
				memset(g_save.titles, '0', NTITLE);
				g_save.titles[1] = '1';
				g_save.title = 1;
				memset(g_save.themes, '0', 15);
				g_save.themes[0] = '1';
				strcpy(g_save.theme, "nuit");
				for (i = 0; i < g_nitems; i++)
					g_save.items[i] = g_items[i].price == 0 ? '1' : '0';
				look_default(&g_save.look);
				g_save.cfg = keep;
				snprintf(g_save.login, sizeof(g_save.login), "%s", login);
				save_write();
			}
			cls();
		}
	}
	cls();
}

static int	sa_octet(const char *s, int car)
{
	int	i;

	for (i = 0; s[i] && car > 0; car--)
	{
		i++;
		while (s[i] && ((unsigned char)s[i] & 0xC0) == 0x80)
			i++;
	}
	return (i);
}

int	tdf_saisie_selection;

static void	sa_dessiner(const char *buf, int cur, int x, int y, int w, int login)
{
	int		n;
	int		debut;
	int		i;
	int		o;
	int		k;
	t_rgb	fond;

	n = ulen(buf);
	debut = cur > w - 2 ? cur - (w - 2) : 0;
	fond = mix(theme()->bg, theme()->accent, 0.15);
	fill(x, y, w + 2, 1, fond);
	at(x + 1, y);
	bgc(fond);
	for (i = debut; i <= n && i - debut < w; i++)
	{
		if (i == cur)
		{
			bgc(theme()->accent2);
			fg(theme()->bg);
		}
		else if (tdf_saisie_selection && i < n)
		{
			bgc(mix(theme()->bg, theme()->accent, 0.55));
			fg(rgb(255, 255, 255));
		}
		else
			fg(login ? pseudo_color() : theme()->text);
		o = sa_octet(buf, i);
		k = sa_octet(buf, i + 1) - o;
		if (i < n)
			outf("%.*s", k, buf + o);
		else
			out(" ");
		bgc(fond);
	}
	bgc(theme()->bg);
}

int	tdf_saisir(const char *titre, const char *aide, char *buf, int size, int maxcar, int login, int annulable)
{
	char	avant[1100];
	char	tmp[200];
	char	u[8];
	int		cur;
	int		k;
	int		w;
	int		x;
	int		n;
	int		o;
	int		lu;
	int		i;

	snprintf(avant, sizeof(avant), "%s", buf);
	cur = ulen(buf);
	cls();
	while (1)
	{
		w = term_cols() - 8 < 70 ? term_cols() - 8 : 70;
		if (login && w > 34)
			w = 34;
		x = (term_cols() - w - 2) / 2;
		bgc(theme()->bg);
		frame();
		center(5, theme()->accent2, titre);
		if (aide && aide[0])
			center(6, theme()->dim, aide);
		sa_dessiner(buf, cur, x, 8, w, login);
		n = ulen(buf);
		snprintf(tmp, sizeof(tmp), "%d/%d", n, maxcar);
		text_at(x + w + 4, 8, n >= maxcar ? rgb(255, 190, 70) : theme()->dim, tmp);
		center(11, theme()->dim, annulable
			? L("Entrée : valider   Échap : annuler   ◀ ▶ : se déplacer   Ctrl+U : tout effacer", "Enter: confirm   Esc: cancel   ◀ ▶: move   Ctrl+U: clear all")
			: L("Entrée : valider   ◀ ▶ : se déplacer   Ctrl+U : tout effacer", "Enter: confirm   ◀ ▶: move   Ctrl+U: clear all"));
		if (login)
			center(12, theme()->dim, L("Lettres, chiffres et - _ . : pas d'espace ni d'accent.", "Letters, digits and - _ .: no space nor accent."));
		flush();
		k = key_read(200);
		if (k < 0)
			continue ;
		if (k == 27 && annulable)
		{
			snprintf(buf, size, "%s", avant);
			tdf_saisie_selection = 0;
			cls();
			return (0);
		}
		if (tdf_saisie_selection && ((k >= 32 && k < 256) || k == 8 || k == 21))
		{
			buf[0] = '\0';
			cur = 0;
			n = 0;
			tdf_saisie_selection = 0;
			if (k == 127 || k == 8 || k == 21)
				continue ;
		}
		else if (k == 1002 || k == 1003)
			tdf_saisie_selection = 0;
		if ((k == '\r' || k == '\n') && n > 0)
		{
			tdf_saisie_selection = 0;
			cls();
			return (1);
		}
		o = sa_octet(buf, cur);
		if (k == 1003 && cur > 0)
			cur--;
		else if (k == 1002 && cur < n)
			cur++;
		else if (k == 1)
			cur = 0;
		else if (k == 5)
			cur = n;
		else if (k == 21)
		{
			buf[0] = '\0';
			cur = 0;
		}
		else if (k == 11)
			buf[o] = '\0';
		else if ((k == 127 || k == 8) && cur > 0)
		{
			i = sa_octet(buf, cur - 1);
			memmove(buf + i, buf + o, strlen(buf + o) + 1);
			cur--;
		}
		else if (k == 4 && cur < n)
		{
			i = sa_octet(buf, cur + 1);
			memmove(buf + o, buf + i, strlen(buf + i) + 1);
		}
		else if (k >= 32 && k < 256 && k != 127 && n < maxcar)
		{
			u[0] = (char)k;
			lu = 1;
			if (k >= 0xC0)
			{
				i = k >= 0xF0 ? 4 : k >= 0xE0 ? 3 : 2;
				while (lu < i && (k = key_read(30)) >= 0x80 && k < 0xC0)
					u[lu++] = (char)k;
				if (lu < i)
					continue ;
			}
			else if (k >= 0x80)
				continue ;
			if (login && (lu > 1 || !(isalnum(u[0]) || u[0] == '-' || u[0] == '_' || u[0] == '.')))
				continue ;
			if ((int)strlen(buf) + lu >= size)
				continue ;
			memmove(buf + o + lu, buf + o, strlen(buf + o) + 1);
			memcpy(buf + o, u, lu);
			cur++;
		}
	}
}

int	ask_text(const char *q, const char *hint, char *buf, int size)
{
	return (tdf_saisir(q, hint, buf, size, size - 1, 0, 1));
}

static void	path_expand(const char *in, char *out, size_t sz)
{
	const char	*h;

	h = getenv("HOME");
	if (in[0] == '~' && (in[1] == '/' || !in[1]) && h)
		snprintf(out, sz, "%s%s", h, in + 1);
	else
		snprintf(out, sz, "%s", in);
}

static int	connect_file(const char *path, int ask)
{
	static t_save	p;
	char			q[160];
	int				r;

	r = save_probe(path, &p);
	if (r)
		return (r);
	if ((g_save.runs > 0 || g_save.xp > 0) && strcmp(p.login, g_save.login))
		return (-3);
	if (ask && (g_save.runs > 0 || g_save.xp > 0))
	{
		snprintf(q, sizeof(q), L("Remplacer ta progression (niveau %d) par celle du fichier (niveau %d) ?",
				"Replace your progress (level %d) with the file's (level %d)?"),
			level_of(g_save.xp), level_of(p.xp));
		if (!confirm(q))
			return (1);
	}
	save_adopt(&p);
	return (0);
}

static void	connect_report(int r, const char *login)
{
	char	tmp[200];

	if (r == 0)
	{
		snprintf(tmp, sizeof(tmp), L("Bienvenue, %s · niveau %d", "Welcome, %s · level %d"),
			g_save.login, level_of(g_save.xp));
		toast(L("CONNECTÉ", "CONNECTED"), tmp, rgb(80, 230, 140));
	}
	else if (r == -1)
		toast(L("FICHIER ILLISIBLE", "UNREADABLE FILE"),
			L("introuvable ou non lisible", "not found or not readable"), rgb(255, 90, 100));
	else if (r == -2)
		toast(L("SAUVEGARDE MODIFIÉE", "SAVE EDITED"),
			L("la somme de contrôle ne correspond pas : refusée", "checksum mismatch: refused"),
			rgb(255, 90, 100));
	else if (r == -3)
	{
		snprintf(tmp, sizeof(tmp), L("ce fichier est celui de %s, tu es %s",
				"this file belongs to %s, you are %s"), login, g_save.login);
		toast(L("AUTRE LOGIN : REFUSÉ", "OTHER LOGIN: REFUSED"), tmp, rgb(255, 90, 100));
	}
}

int	save_connect_cli(const char *path)
{
	static t_save	p;
	char			full[600];
	int				r;

	path_expand(path, full, sizeof(full));
	r = connect_file(full, 1);
	if (r == -3)
	{
		save_probe(full, &p);
		connect_report(r, p.login);
	}
	else if (r != 1)
		connect_report(r, "");
	return (r);
}

static void	save_screen_export(void)
{
	char	raw[560];
	char	full[600];
	int		r;

	snprintf(raw, sizeof(raw), "~/testeur_des_fous_save.txt");
	if (!ask_text(L("Où copier ta sauvegarde ?", "Where to copy your save?"),
			L("Un chemin de fichier, par exemple ~/ma_sauvegarde.txt",
				"A file path, for example ~/my_save.txt"), raw, sizeof(raw)))
		return ;
	path_expand(raw, full, sizeof(full));
	r = save_export(full, 0);
	if (r == -2 && confirm(L("Ce fichier existe déjà. L'écraser ?", "That file already exists. Overwrite it?")))
		r = save_export(full, 1);
	if (r == 0)
		toast(L("SAUVEGARDE EXPORTÉE", "SAVE EXPORTED"), full, rgb(80, 230, 140));
	else if (r == -2)
		toast(L("ANNULÉ", "CANCELLED"), L("rien n'a été copié", "nothing was copied"), theme()->accent);
	else
		toast(L("ÉCHEC DE LA COPIE", "COPY FAILED"),
			L("vérifie le chemin et les droits", "check the path and permissions"), rgb(255, 90, 100));
}

static void	save_screen_load(void)
{
	static t_save	p;
	char			raw[560];
	char			full[600];
	int				r;

	raw[0] = '\0';
	if (!ask_text(L("Quel fichier de sauvegarde charger ?", "Which save file to load?"),
			L("Le chemin de ton save.txt copié (par exemple ~/ma_sauvegarde.txt)",
				"The path of your copied save.txt (for example ~/my_save.txt)"), raw, sizeof(raw)))
		return ;
	path_expand(raw, full, sizeof(full));
	r = connect_file(full, 1);
	if (r == -3)
	{
		save_probe(full, &p);
		connect_report(r, p.login);
	}
	else if (r != 1)
		connect_report(r, "");
}

void	screen_save(void)
{
	static int	sel;
	const char	*it[3];
	char		tmp[300];
	int			k;
	int			i;
	int			x;

	it[0] = L("Exporter ma sauvegarde", "Export my save");
	it[1] = L("Charger un fichier de sauvegarde (se connecter)", "Load a save file (log in)");
	it[2] = L("Retour", "Back");
	cls();
	while (1)
	{
		x = (term_cols() - 72) / 2;
		if (x < 0)
			x = 0;
		center(1, theme()->accent2, L("S A U V E G A R D E   E T   C O N N E X I O N",
				"S A V E   A N D   L O G I N"));
		snprintf(tmp, sizeof(tmp), L("Connecté : %s · niveau %d · %ld ◈", "Logged in: %s · level %d · %ld ◈"),
			g_save.login, level_of(g_save.xp), g_save.octets);
		center(3, theme()->text, tmp);
		for (i = 0; i < 3; i++)
		{
			at(x + 6, 6 + i * 2);
			if (i == sel)
			{
				bgc(mix(theme()->bg, theme()->accent, 0.2));
				fg(theme()->accent2);
			}
			else
				fg(theme()->text);
			outf(" %s %-52s ", i == sel ? tdf_curseur() : " ", it[i]);
			bgc(theme()->bg);
		}
		snprintf(tmp, sizeof(tmp), L("Ta sauvegarde : %s/save.txt (dans ton dossier personnel, pas dans le dossier du testeur).",
				"Your save: %s/save.txt (in your home folder, not in the tester folder)."), g_savedir);
		text_clip(x, 13, theme()->dim, tmp, term_cols() - x - 1);
		text_clip(x, 14, theme()->dim, L("Tu peux supprimer le dossier du testeur : ta progression reste ici.",
				"You can delete the tester folder: your progress stays here."), term_cols() - x - 1);
		text_clip(x, 15, theme()->dim, L("Pour la garder ailleurs ou sur un autre poste : exporte-la, puis charge-la.",
				"To keep it elsewhere or on another machine: export it, then load it."), term_cols() - x - 1);
		text_clip(x, 16, theme()->dim, L("Un fichier modifié à la main ou d'un autre login est refusé.",
				"A hand-edited file, or one from another login, is refused."), term_cols() - x - 1);
		foot_line(x, L("▲ ▼ choisir   Entrée : valider   Échap : retour",
				"▲ ▼ pick   Enter: confirm   Esc: back"));
		flush();
		k = key_read(60);
		if (key_quit(k))
			break ;
		if (k == 1000 || k == 'k')
			sel = (sel + 2) % 3;
		else if (k == 1001 || k == 'j')
			sel = (sel + 1) % 3;
		else if (k == '\r' || k == '\n' || k == ' ')
		{
			if (sel == 2)
				break ;
			if (sel == 0)
				save_screen_export();
			else
				save_screen_load();
			cls();
		}
	}
	cls();
}

#ifndef TDF_PRINTF
void	screen_boss_menu(void)
{
	static int	sel;
	const char	*items[9];
	int			act[9];
	char		path[700];
	long		off;
	int			combats;
	int			n;
	int			i;
	t_scene_out	g;

	snprintf(path, sizeof(path), "%s/derniere/libft.res", g_savedir);
	combats = access(path, R_OK) == 0;
	if (combats && !g_run.loaded)
	{
		off = 0;
		results_load(path, &off);
		results_tout_montrer();
	}
	combats = combats && g_run.loaded;
	n = 0;
	act[n] = 0;
	items[n++] = L("Intro · la Tour de la Libft|Moulinette en cage, les trois gardiens, Marvin arrive.", "Intro · the Libft Tower|Moulinette caged, the three guardians, Marvin arrives.");
	for (i = 0; i < 3; i++)
	{
		act[n] = 1 + i;
		items[n++] = i == 0 ? L("Salle 1 · le Gardien de la Mémoire|L'entrée de la première salle.", "Room 1 · the Memory Warden|Entering the first room.")
			: i == 1 ? L("Salle 2 · le Tisseur|L'entrée de la deuxième salle.", "Room 2 · the Weaver|Entering the second room.")
			: L("Salle 3 · l'Hydre des Maillons|L'entrée de la troisième salle.", "Room 3 · the Link Hydra|Entering the third room.");
	}
	for (i = 0; combats && i < 3; i++)
	{
		act[n] = 4 + i;
		items[n++] = i == 0 ? L("Combat · le Gardien de la Mémoire|Le combat, avec les résultats de ta dernière tentative.", "Fight · the Memory Warden|The fight, with the results of your last attempt.")
			: i == 1 ? L("Combat · le Tisseur|Le combat, avec les résultats de ta dernière tentative.", "Fight · the Weaver|The fight, with the results of your last attempt.")
			: L("Combat · l'Hydre des Maillons|Le combat, avec les résultats de ta dernière tentative.", "Fight · the Link Hydra|The fight, with the results of your last attempt.");
	}
	act[n] = 7;
	items[n++] = L("Finale · Libft validée|Moulinette est libre.", "Finale · Libft validated|Moulinette is free.");
	while (1)
	{
		if (sel >= n)
			sel = 0;
		i = tdf_list_menu(L("LIBFT · LA TOUR", "LIBFT · THE TOWER"), items, n, &sel,
				combats ? NULL : L("Les combats apparaissent après un test de ta Libft.", "The fights show up after a test of your Libft."));
		if (i < 0)
			break ;
		tdf_cine_force = 1;
		cls();
		if (act[i] == 0)
			story_libft_intro();
		else if (act[i] <= 3)
			story_room(act[i] - 1);
		else if (act[i] <= 6)
			scene_play(&g, act[i] - 4, 1);
		else
			story_libft_finale();
		tdf_cine_force = 0;
		cls();
	}
	cls();
}
#endif
