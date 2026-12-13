# Historique du testeur des fous

Le numéro de version est dans `moteur/version.h`.

## 3.9.0 · 2026-12-13

- push_swap est en **bêta** : le label est affiché dans le menu des modules, le choix du dossier, l'écran des résultats, le mode texte, les pages Nouveautés et le README.
- push_swap : avant la sortie, les vérifications ont été passées dans un entonnoir de plus de 100 000 essais : le vérificateur comparé à une version écrite à part sur des dizaines de milliers de cas, des dizaines de milliers de tris réels lancés et revérifiés, plus de 40 push_swap cassés exprès, et des lancements complets répétés sous forte charge et en bash 3.2.
- push_swap : `--bench` est lu avec souplesse (`[BENCH]`, `Disorder`, `sa : 0`, `total ops`, lignes sans `[bench]`). Avant, ces formats donnaient un faux KO sur un programme juste.
- push_swap : « signe seul » est testé en deux fois (`1 +` puis `- 2`). Avant, `1 + -` laissait passer un programme qui lit un signe seul comme 0, car le doublon 0 0 déclenchait `Error` à sa place.
- push_swap : nouveaux contrôles après un audit à l'aveugle (52 projets cassés ou justes écrits sans regarder le testeur, 13 défauts passaient) : valgrind sur 13 chemins en parallèle (sans argument, pile déjà triée, `--bench`, chaque option, désordre 10, 35 et 80 %), toutes les tailles de 1 à 50 nombres avec et sans chaque option, croissance des coups de `--medium` et `--complex` entre 100 et 500 nombres (KO si elle ressemble à un O(n²)), vrai `make fclean` puis `make re`. Puis, après un 2e lot à l'aveugle : piles à l'envers de 100 et 500 nombres, 1000 nombres au hasard, `--bench --simple` vérifié aussi sur 500 nombres, valgrind sur 500 nombres (14 chemins en tout), tri vérifié dans les tests des seuils adaptatifs.
- push_swap : les classes de complexité écrites en toutes lettres (« quadratic », « linearithmic ») sont reconnues.
- push_swap : les passages sont comptés dans les Stats (nouvel onglet push_swap : passages, meilleur, coups pour 100 et 500 nombres, ce qui échoue le plus, détails) et, pour ceux qui partagent des stats anonymes, dans les compteurs (`mod_push_swap`, tranches de réussite). Il rejoint aussi l'historique des projets.
- Stats : la barre des 9 onglets tient en 80 colonnes, badges NEW compris (noms raccourcis seulement si la place manque).
- push_swap : nouveau module, d'après le sujet v1.2 (le projet n'a pas de moulinette). Rendu (Makefile, `-Wall -Wextra -Werror`, relink, README avec algorithmes, IA et deux logins, Norme, fichiers en trop), fonctions autorisées, variables globales (un `static` de fichier est une NOTE), libft construite par le Makefile, erreurs (`Error` sur la sortie d'erreur, 10 cas), limites de `int`, piles déjà triées, tous les ordres de 3, 4 et 5 nombres, 100 nombres (100 tirages) et 500 nombres (50 tirages) avec pire cas, moyenne et palier du sujet, `--simple`, `--medium`, `--complex`, `--adaptive`, `--bench` (désordre, total, 11 opérations, classe de complexité), seuils adaptatifs à 10, 20, 35, 50, 80 et 100 % de désordre, fuites avec valgrind. Chaque sortie est vérifiée coup par coup par un vérificateur écrit pour le testeur (`modules/push_swap/src/tdf_ps.c`) : crash avec son signal, boucle infinie, sortie géante, opération inconnue.
- push_swap : écran de résultats avec jauges des paliers, et **pas à pas** (badge NEW) : Entrée sur une ligne marquée ▸ rejoue les piles a et b coup par coup (◀ ▶, Espace, ▲ ▼, Entrée pour la fin).
- Holygraph : push_swap (milestone 3) a ses preuves comme les autres projets (tests complets, rendu, norminette, git, code identique, intra) au lieu de « sans testeur ». Le compte des projets prêts passe à 4.
- Le dossier push_swap est reconnu partout : liste des projets trouvés, choix du dossier, menu des modules (badge NEW), « Revoir la dernière tentative ».
- Examshell : en mode entraînement, la ligne « Exercices » des réglages (badge NEW) ouvre la liste de tous les exercices à cocher, un par un ou par niveau. Ils arrivent dans l'ordre de la liste, puis elle recommence ; rien de coché, au hasard comme avant. Le choix est gardé dans `~/.testeur_des_fous/exam_choix.txt`.
- Vitesse, sans retirer aucun test : get_next_line lance ses BUFFER_SIZE et catégories en parallèle, ft_printf compile et lance en tâche de fond, le contrôle des includes est parallèle, l'audit Libft compile plus tôt, le relevé du mode debug tourne en fond. Sur un même PC : Libft 11,0 → 8,3 s, ft_printf 15,4 → 9,4 s, get_next_line 20,1 → 7,6 s (31,7 → 11,1 s avec des bugs).
- Pages Nouveautés de la 3.9 dans le testeur et dans `docs/nouveautes/3.9.md`. README et captures à jour (nouvelle capture push_swap). Tous les nouveaux textes en 8 langues.

## 3.8.4 · 2026-12-08

- Examshell : en mode Entraînement et en mode Série, `reroll` est libre, sans code. Il donne un autre exercice du même niveau (de préférence un exercice jamais réussi) et ne compte pas comme un cheat : les Octets restent gagnés. Il apparaît sous les commandes et dans `help`.
- En mode Examen, `reroll` demande toujours un code, comme `skip` et `trace` ; en Conditions réelles, aucun cheat.

## 3.8.3 · 2026-12-07

- Stats anonymes : la première session après une mise à jour automatique ne coupe plus le partage. Avant, le testeur se relançait avec `TDF_NO_UPDATE=1`, ce qui coupait aussi les envois de ceux qui avaient dit Oui. Il se relance maintenant avec `TDF_MAJ_FAITE=1` en plus, et le partage reste actif. `TDF_NO_UPDATE=1` seul coupe toujours tout envoi.
- Effet à partir des mises à jour qui partent de la 3.8.3 : la relance vers la 3.8.3 elle-même suit encore l'ancien code.
- Les lancements de Splatch ne sont plus comptés : pour le login `romasant`, ou si le fichier `~/.testeur_des_fous/pas_compte` ou `C:\Users\<nom>\.testeur_pas_compte` existe, le testeur ne télécharge ni `version.txt` ni aucun compteur. La mise à jour se vérifie quand même, par les tags et `version.h`.
- La release automatique ajoute `c_temoin.txt`, un fichier que le testeur ne télécharge jamais : ses téléchargements viennent de robots ou de visiteurs et sont retirés des chiffres dans Stat des fous.

## 3.8.2 · 2026-12-07

- Retour au testeur de la 3.8.0, sans aucun changement de fonctionnement. La release 3.8.1 (un essai retiré le jour même) restait la « dernière version » sur GitHub alors que le code était revenu en 3.8.0 : à chaque lancement, le testeur annonçait une mise à jour vers la 3.8.1, faisait un `git pull` qui ne changeait rien, puis recommençait la fois suivante. La 3.8.2 devient la dernière version et arrête cette boucle.
- Ceux qui avaient pris la 3.8.1 sont remis à jour automatiquement vers la 3.8.2.
- `AGENTS.md` et `CLAUDE.md` ne parlent plus d'un fichier qui n'existe plus.

## 3.8.0 · 2026-12-06

- Stats anonymes : au premier lancement, une question une seule fois, « Partager des stats anonymes ? » (Oui choisi d'avance, Échap pour refuser). Le choix se change dans Paramètres › Stats anonymes (badge NEW). Sans réponse ou avec Non, rien de nouveau n'est envoyé.
- Avec Oui, le testeur télécharge en tâche de fond de petits fichiers `c_<fait>.txt` de la dernière release, chacun une fois par jour au plus : module lancé, mode (banque, examen blanc, correction, debug, valgrind, audit, lore), langue, système, shell, compilateur, réglages, tranche de réussite, fonctions Libft, conversions ft_printf et sujets d'exam ratés, type d'erreur, durée, version, nouvel ordinateur ou retour. GitHub compte ces téléchargements : Splatch ne voit que des totaux. La liste complète est dans `moteur/compteurs.txt` ; rien d'autre ne peut partir (ni login, ni code, ni chemin, ni nom de test libre).
- En mode correction, seuls le module et « correction » sont comptés, jamais les résultats du corrigé.
- `TDF_SANS_PARTAGE=1` ou `TDF_NO_UPDATE=1` coupent tout envoi.
- La release automatique ajoute un fichier par fait de `moteur/compteurs.txt` et un par version depuis la 3.8.0. Elle crée d'abord la release avec `version.txt`, puis envoie les compteurs un par un avec une pause (GitHub refuse 189 fichiers d'un coup), réessaie en cas de refus et complète une release incomplète si on la relance.
- macOS : le Makefile n'est plus signalé en trop à tort (`wc -c` y ajoute des espaces devant le nombre).

## 3.7.2 · 2026-12-04

- Mise à jour : une fois par jour, le testeur lit la dernière version dans le fichier `version.txt` de la dernière release GitHub (les autres vérifications de la journée passent toujours par les tags et `moteur/version.h`). GitHub compte les téléchargements de ce fichier : c'est le nombre de testeurs lancés par jour. Rien d'autre n'est envoyé.
- Chaque nouvelle version pousse automatiquement sa release (tag `vX.Y.Z`, `version.txt`, notes tirées de ce fichier) grâce à `.github/workflows/release.yml`.

## 3.7.1 · 2026-12-04

- Menu principal : la description de l'entrée choisie prend toute la place libre sous la liste (jusqu'à 6 lignes). En 80x24 et 100x30, elle n'est plus coupée au milieu d'une phrase.
- Chevalier : la barre de niveau se place après le texte « Niveau 17 ». En russe et en italien, le texte ne touche plus la barre.
- Libft : les messages de récompense (tenue, badges) ne dépassent plus la largeur du terminal, comme dans ft_printf.
- Noël : l'année du calendrier est écrite à un seul endroit (`TDF_NOEL_AN` dans `moteur/version.h`). La tenue et le badge « Calendrier de Noël 2026 » se gagnent jusqu'au 31 décembre 2026 ; ensuite, les défis restent dans la banque, sans ces récompenses.
- Au lancement, le testeur supprime ses propres dossiers temporaires vieux de plus d'un jour (`/tmp/testeur_des_fous.*`, `tdf_gnl.*`…), restés après un arrêt brutal avec une ancienne version.
- `outils/verif.sh` compile aussi le suivi mémoire de ft_printf dans sa version macOS, pour repérer sous Linux une erreur comme celle de la 3.7.0.
- Nettoyage : `exam --serie` et `--difficulte` sont retirés (les réglages de l'exam font la même chose, une ligne en 8 langues l'indique) ; `--menu` n'est plus dans l'aide (lancer sans argument ouvre déjà le menu) ; l'aide de get_next_line est traduite ; les variables de dépannage `TDF_CACHE`, `TDF_COLORS`, `TDF_IMAGES`, `TDF_SANS_SONDE` et `TDF_LENT_VOIR` sont retirées ; les dates des milestones sont écrites à un seul endroit.
- Noël : une date forcée à la main (`TDF_AUJOURDHUI`) ne donne plus la tenue, le badge ni les Octets du jour, comme un cheat.

## 3.7.0 · 2026-12-04

Mise à jour de Noël :
- Défis de Noël : nouvelle entrée du menu principal, un calendrier de 25 cases. Du 1er au 25 décembre, un défi s'ouvre chaque jour (niveaux 1 à 4), écrit pour l'occasion dans les 8 langues, corrigé avec le correcteur de l'exam (mémoire comprise). Un défi réussi le jour de son ouverture rapporte des Octets en plus. Le 27 décembre, le calendrier se range ; les 25 défis restent dans la banque, nouvel onglet Noël.
- Le 25 décembre, le boss ft_noel : 3 crans de vie, et à chaque correction le nombre de crans enlevés et de tests passés.
- Tenue de Noël (bonnet, écharpe, cape rouge, aura de neige, épée sucre d'orge) : une pièce tous les 5 défis réussis, elle ne s'achète pas. Nouvelle collection Noël dans la boutique pour l'essayer en entier. Badge « Calendrier de Noël 2026 » pour les 25 défis.
- Badges d'événement dans le menu principal : les 25 défis mettent un petit bonnet sous le chevalier ; ◀ pour le choisir et lire son nom, « Noël 2026 ».
- Promos : chaque lundi, une collection entière et une pièce d'une autre collection passent à -20 % jusqu'au dimanche, marquées « -20 % » dans la boutique.
- Le fou porte un bonnet de Noël, dont le pompon bouge, et un peu de neige tombe sur le menu en décembre.
- Paramètres › Nouveautés : 6 pages sur la 3.7, avec un bouton vers les défis et la boutique.
- Correction : après « Corriger mon code » dans la banque, la sauvegarde est relue, pour ne plus perdre les Octets gagnés pendant la correction en revenant au menu.
- macOS : le test de ft_printf compile de nouveau (« redefinition of 'tdf_install_segv' », signalé sur Discord). La version macOS du suivi mémoire avait une fonction en double et lisait la table des blocs, qui n'existe que sous Linux.

## 3.6.6 · 2026-12-02

- ft_printf : le mode valgrind (et le passage 2/2 du debug avancé) ne casse plus tous les tests quand valgrind est installé sans ses en-têtes (`valgrind/memcheck.h`, paquet valgrind-devel, souvent absent des postes 42). Avant, le testeur ne se liait plus : 0 test, et rien dans les Stats. Maintenant il le dit et teste avec ASan + UBSan à la place ; en debug avancé, le passage 2/2 est sauté.
- ft_printf : Échap ou Ctrl+C pendant les tests ramène au menu principal du testeur, au lieu d'ouvrir l'ancien menu propre à ft_printf.
- Libft : l'écran des combats des boss reste centré quand on agrandit la fenêtre en cours de route, et son fond ne déborde plus jusqu'au bord droit du terminal.
- ft_printf : quand le testeur ne peut pas se lier à ta lib (fonction manquante, symbole en double…), l'écran des résultats affiche une ligne KO « aucun test n'a pu tourner », sélectionnée, avec l'erreur du lieur dans « Voir le détail ». Avant, l'écran montrait « 0 OK · 0 KO » et seulement des OK, comme si le souci venait du README. Même chose quand `make` échoue : son message est dans le détail.
- Libft : en mode texte, le message de fin ne conseille plus l'option `--ci`, retirée en 3.6.0. Les aides des modules Libft et ft_printf ne citent plus les options retirées ni la touche Q.
- Fermer la fenêtre du terminal pendant que le testeur est ouvert l'arrête vraiment. Avant, l'interface restait en arrière-plan et occupait tout un cœur du processeur, sans fin.
- ft_printf : un dossier sans Makefile affiche une ligne KO claire dans les résultats (avant : « 0 OK · 0 KO » et « Aucun résultat »). Quand les tests s'arrêtent avant de commencer, l'en-tête indique le mode et « 1 KO ».
- ft_printf : depuis le menu unique, l'ancien menu propre à ft_printf ne peut plus s'ouvrir.
- Libft : les pistes des fiches (« ta fonction appelle… qui manque », « prototype absent de libft.h ? », « pendant : … ») sont traduites dans les 8 langues.
- Banque : un exercice d'exam corrigé avec « Corriger mon code » est refusé s'il fuit ou fait une erreur mémoire (ASan, UBSan). Avant, le problème était seulement affiché et l'exercice était validé. Le rapport du sanitizer est dans la trace. L'exam blanc ne change pas.
- Mode debug : l'écran d'avancement s'efface et se recentre quand on change la taille de la fenêtre (moitié d'écran, plein écran…). Avant, les anciennes copies restaient affichées les unes sur les autres. Le titre et la barre s'adaptent aussi à une fenêtre étroite.
- Banque : `tdf banque` (ou `bash run.sh banque`) ouvre la même banque graphique que le menu principal. Avant, il ouvrait une ancienne liste qui ne suivait pas la taille de la fenêtre et se quittait avec q.
- Exam : dans les réglages et le choix de la langue, on quitte avec Échap et non plus avec q ; q sert maintenant de flèche gauche, comme z, s et d (ZQSD).
- Les messages d'erreur de la ligne de commande (« fonction inconnue », « option inconnue », « sauvegarde introuvable »…) sont traduits dans les 8 langues.
- Nettoyage : `--dir` et `projet` renvoient à `--projet` ; les modules n'acceptent plus les anciennes options que plus rien n'envoie (`--update`, `--no-update`, `--lore-off`, `--no-anim`) ; 4 fonctions jamais appelées, une constante, une variable et une image inutilisées retirées ; l'outil `gen_dispatch.py` écrit de nouveau au bon endroit.

## 3.6.5 · 2026-12-02

- ft_printf : l'interface graphique compile de nouveau. Depuis la 3.6.0, elle ne compilait plus (aperçu de la Personnalisation), le testeur passait en mode texte et revenait aussitôt à l'écran d'accueil. Dans la version ft_printf, l'aperçu du titre et du fou montre le chevalier.

## 3.6.4 · 2026-12-02

Mise à jour d'après les sujets actuels (Libft v1.3, ft_printf v1.1, get_next_line v1.3) :
- Libft : isalpha, isdigit, isalnum, isascii et isprint doivent renvoyer exactement 1 (vrai) ou 0 (faux) ; une autre valeur non nulle est maintenant FAUX.
- Libft : ft_calloc(0, …) doit renvoyer un pointeur libérable avec free ; NULL est maintenant FAUX (avant, une simple remarque).
- Libft : README vérifié comme pour ft_printf et get_next_line (sections Description, Instructions, Resources et usage de l'IA), en remarque.
- get_next_line : l'explication de l'algorithme absente du README devient une remarque, comme pour ft_printf (le testeur ne juge pas le fond).
- README des trois projets : la section « Ressources » (en français) est acceptée, le sujet autorisant la langue du campus.
- Libft : le message de ft_lstsize suit le sujet v1.3, qui écrit unsigned int.

## 3.6.3 · 2026-12-02

Corrections signalées pendant une correction :
- Libft : un prototype écrit sur plusieurs lignes dans libft.h (ft_lstmap coupé pour la Norme, par exemple) n'affiche plus de fausse remarque « noms des paramètres différents du sujet ». Un vrai nom différent reste signalé.
- ft_printf : quand ft_printf.h inclut « libft.h » et que le Makefile le trouve avec -I, le prototype n'est plus déclaré faux à tort. Un vrai mauvais prototype reste KO.
- macOS : le test de ft_printf ne s'arrête plus dès le départ avec le bash 3.2 du Mac (« EXCL[@]: unbound variable »).

## 3.6.2 · 2026-12-02

- Exam en C et Banque : nouvel exercice `options` (niveau 4), pour suivre la liste actuelle de 42exam.net (58 exercices). Énoncé écrit avec nos mots dans les 8 langues, 16 tests (mode d'emploi, `-h` n'importe où, option invalide, arguments ignorés, options répétées).

## 3.6.1 · 2026-12-02

- Holygraph : une pastille de plus pour chaque projet, verte s'il est validé par le testeur des fous sur le code actuel (tests complets sans échec, même code), rouge s'il faut le retester (jamais testé, échec, code modifié depuis, ou test fait avant la 3.6). La même ligne en tête des preuves, et dans la légende.
- README : crédits mis à jour (le dépôt exam_shell n'est plus public, francinette est archivé).

## 3.6.0 · 2026-12-02

Le testeur suit le nouveau 42 Next (8 milestones, Time to Learn, exams rattachés aux milestones).

Holygraph et validation :
- Stats › Badges et holygraph refait : un chemin M1 → M8 avec les dates et J-x, Treenity ou Agent Smith en M7, ft_resume et ft_transcendence en M8, M3 à M6 marquées « en attente du nouveau LMS ».
- Chaque projet a ses preuves : tests complets sans échec, rendu conforme, norminette, commit poussé, code identique à celui testé (empreinte). Vert : prêt à rendre. Orange : il manque quelque chose, et le testeur dit quoi. Si le code change après le test, le projet repasse en « à revérifier ».
- Entrée sur un projet : le déclarer « validé sur l'intra » (la fenêtre s'ouvre sur Annuler). Un projet prouvé par le testeur reste vert, avec « intra ✓ ».
- Exam de la milestone 2 : une ligne « Exam » dans le holygraph, avec la marche à suivre ; un examen blanc réussi à 100/100 sans aide coche la preuve.
- Échéances par défaut de la rentrée de novembre : les 8 milestones et la fin du Common Core (la milestone 2 passe au 21/01/2027).

Tester et corriger :
- Nouvelle entrée « Tout voir » : chaque test ligne par ligne, la norminette complète, ce que le module a affiché, l'environnement et le journal. En mode correction, ce qui a échoué, sans code, à recopier dans le retour de correction.
- Mode correction : un parchemin remplace le chevalier, avec ce que le testeur a vérifié (coché tout seul) et des points à cocher à la main propres au projet du corrigé ; un chrono discret dans le titre.

Stats :
- Courbes refaites : 3 pages (▲ ▼), réussite par projet, échecs relevés, avance sur l'échéance, durée des tentatives ; touche t pour l'axe (tentative, jour, semaine) ; Entrée pour explorer point par point ; l'XP ne redescend plus après une remise à zéro.
- Nouvelle page Compétences : caractères, chaînes, mémoire, allocation, conversions, descripteurs, listes chaînées, fonctions variadiques, lecture, rendu.

Menu et confort :
- Le lien Discord est dans une barre en bas du menu principal : un clic l'ouvre dans le navigateur, sans Ctrl.
- Boutique › Personnalisation : un vrai aperçu de chaque objet avant l'achat (vague, titre, costume du fou, bulles, curseur, emblème, cadre).
- Options de ligne de commande en double retirées (`--no-lore`, `--ci`, `-a`, `--fast`, `--anim`…) : elles indiquent où se trouve le réglage dans le menu. `--help` montre l'aide générale.
- Pages de nouveautés de la 3.6 dans Paramètres › Nouveautés.

## 3.5.6 · 2026-12-02

- Paramètres › Échéances (Time to Learn de 42 Next) : « Terminée en avance » reporte les jours restants sur l'échéance suivante ; « Utiliser une Extra Life » ajoute 10 jours ; compteur d'Extra Life (3 au plus), rendue si la milestone suivante finit 10 jours en avance.
- Mode correction : un rappel sous le titre, « Un doute sur une compétence ? Mieux vaut « non acquis » qu'une validation erronée. »
- Exam en C : présenté comme l'exam de la milestone 2 (les exams sont désormais rattachés aux milestones).

## 3.5.5 · 2026-12-01

- macOS : le menu graphique compile avec Apple clang (les en-têtes du Mac transformaient memcpy, memmove, bzero, strlcpy et strlcat en macros).

## 3.5.4 · 2026-12-01

- macOS : le testeur se lance de nouveau avec le bash 3.2 du Mac (depuis la 3.4.0, le menu ne s'ouvrait plus et « Tester ma Libft » s'arrêtait aussitôt).

## 3.5.3 · 2026-11-28

- Le savais-tu ? : un nouvel easter egg.
- Crédits (écran du testeur et README) : les inspirations sont citées, dont les testeurs de Tripouille et francinette.
- README : capture du menu aéré en plein écran, capture de la boutique, export du chevalier.

## 3.5.2 · 2026-11-28

- Mises à jour automatiques : au lancement, le testeur vérifie GitHub (une fois par heure au plus, 2 secondes maximum) et se met à jour tout seul, sans question. Le clone reste le même : sauvegarde, commande `tdf` et réglages ne bougent pas.
- Si la nouvelle version ne compile pas sur le poste, le testeur revient à l'ancienne et continue. Si le testeur a été modifié à la main, rien n'est écrasé.
- Après la mise à jour, le testeur se relance dans le menu habituel et ouvre les pages de nouveautés (avant : ancien menu du module Libft).
- `--no-update` et `--update off` ne coupent plus les mises à jour : tout le monde reste sur la dernière version.

## 3.5.1 · 2026-11-28

- Après une mise à jour, les pages de nouveautés s'ouvrent directement : le tuto n'est plus rejoué (il reste dans Paramètres).
- Badges NEW sur les nouveautés de la 3.5 : rayons Collections et Personnalisation, boutons « / rechercher » et « C teinture ».
- Le rayon Personnalisation s'ouvre en haut de la liste, sur la vague de lumière, au lieu de la dernière option.
- Une recherche sans résultat n'affiche plus les boutons « Entrée » et « V ».
- Garde-robe : E exporte ton chevalier, avec sa tenue et ses animations, en image SVG (`~/chevalier_des_fous.svg`), à mettre dans le README de ton profil GitHub.

## 3.5.0 · 2026-11-26

### Pages de nouveautés

- Paramètres › Nouveautés : 8 grandes pages, une par nouveauté, avec à quoi ça sert, comment y aller pas à pas, une illustration animée et un bouton « Y aller » vers le bon rayon. ◀ ▶ pour tourner les pages.
- Les mêmes pages, avec des captures annotées, dans `docs/nouveautes/3.5.md`.
- Le menu texte affiche aussi les nouveautés de la 3.5.

### Boutique

- Édition du voyageur galactique : 11 pièces (ciel, serviette, chausses, veste, bulle, regard, antenne, lame, guide, sonde, étoiles), 2 500 ◈ chacune.
- Le casque moulinette : un seul objet, 10 000 ◈.
- Rechercher : « / » (ou la ligne « Rechercher » en haut de la liste) filtre tous les rayons pendant que tu tapes, par nom d'objet ou de collection.
- Nouveau rayon « Collections » : chaque tenue complète en aperçu sur ton chevalier, puis « Porter toute la tenue » ou « Acheter les pièces manquantes ».
- Sous la liste, l'emplacement et la collection de l'objet choisi.
- La sauvegarde peut maintenant garder plus de 1 000 objets.
- 3 nouvelles collections de 11 pièces : Astronaute, Néon, Cyberpunk.
- 6 collections folles de 11 pièces : le Fou, Carnaval, Cirque, Savant fou, Chapelier, Clown triste.
- 7 collections drôles de 11 pièces : Cuisinier, Pyjama, Canard en caoutchouc, Fruits, Carton et scotch, Mauvaise idée, Déguisement raté.
- Correction : le chevalier ne disparaît plus de l'aperçu après avoir parcouru beaucoup d'objets (les images étaient limitées à 96 en mémoire).
- La recherche ignore les accents : « neon » trouve « Néon ».
- Les auras des collections scintillent aux couleurs de leur thème.
- Chaque objet a son histoire, affichée sous la liste dans la boutique et la garde-robe : toutes se passent pendant le Long Silence, avant l'arrivée de ton chevalier.
- Images de la garde-robe allégées (palette réduite, aucune différence à l'écran) : 2,3 Mo deviennent 0,5 Mo.

### Personnalisation

- Nouveau rayon « Personnalisation » dans la boutique : d'autres façons de dépenser tes Octets que les tenues.
- Vague de lumière du menu : or, rose, verte, violette (150 ◈) ou arc-en-ciel (300 ◈).
- Grand titre : penché, ombré ou tramé (250 ◈).
- Costume du fou : or, nuit, néon ou givre (200 ◈).
- Cadre des bulles « Le savais-tu ? » : doré, cyan ou rose (120 ◈).
- Curseur de sélection : ◆ ★ ➤ ● ♦ (80 ◈), partout dans les menus.
- Teintures : rouge, bleue, verte, or, violette, noire (200 ◈). Touche C sur un objet porté pour le teindre.
- Emblème devant ton login (★ ♛ ☾ ✿ ♞ ♥, 100 ◈) et cadre du profil or, cyan ou rose (150 ◈).
- Emplacements de tenues 6 à 10 (300 ◈ chacun), à acheter dans l'ordre.

### Animations

- Ton chevalier est animé, dans le menu, la garde-robe et la boutique : sa tête respire, sa cape ondule, ses yeux clignent, sa plume bouge, sa lanterne scintille, un reflet glisse sur son arme et son familier flotte.
- Léger : 5 images par seconde au plus, et seules les cases qui changent sont redessinées. Réglages › Animations « aucune » les coupe.

### Commande tdf

- Si tu supprimes le testeur et le reclones ailleurs, Paramètres propose « Réinstaller la commande tdf » : l'ancienne commande pointait vers un dossier disparu. Marche aussi dans le menu texte.

### Plus simple à utiliser

- Résultats Libft et ft_printf : Entrée ouvre un petit menu près de la fonction (fiche, norminette, audit, relancer les tests, continuer). Le pied de page tient maintenant sur un terminal de 80 colonnes. Les touches f, n, m et r marchent toujours.
- Les listes (Paramètres par exemple) s'adaptent à la hauteur du terminal : en 80x24, tout est visible.
- La touche q ne sert plus à quitter (avec le réglage ZQSD, q veut dire gauche) : Échap revient en arrière partout, Ctrl+C quitte l'écran « Agrandis ton terminal ».
- Le tuto annonce bien 7 écrans, et le menu texte affiche les nouveautés de la bonne version.

### Le savais-tu ?

- Un nouvel easter egg.

### Maintenance

- `outils/verif.sh` vérifie aussi que le code C compile.

## 3.4.0 · 2026-11-20

### Prototypes

- Libft : les prototypes sont comparés au sujet actuel dans libft.h, et maintenant aussi dans chaque ft_*.c : un .c qui définit la fonction autrement (même sans inclure libft.h) est signalé ;
- ft_lstsize doit renvoyer unsigned int : le sujet écrit int, mais une vraie trace de la moulinette montre que son main déclare unsigned int ft_lstsize(t_list *begin), et une Libft en int n'y compile pas ;
- restrict est refusé dans les prototypes (le sujet l'interdit) ;
- parties 2 et 3 : une remarque si les noms des paramètres diffèrent de ceux du sujet ;
- ft_printf et get_next_line : le prototype est vérifié par le compilateur (type exact), plus seulement par une recherche de texte, et le .c qui définit la fonction est comparé au .h.

### Ce qui est poussé

- nouvelle option du test « Ce qui est poussé » : le testeur teste ton dernier commit git au lieu du dossier, et liste d'abord les fichiers qui n'y sont pas ou ont changé depuis (ce que la moulinette ne verra pas).

### Échéances

- Stats › Résumé : les deux prochaines échéances avec le nombre de jours restants (Milestone 1 · Libft le 12/12/2026, Milestone 2 · ft_printf et get_next_line le 27/01/2027 par défaut), en orange à 3 semaines et en rouge à une semaine ; le vendredi, un rappel des inscriptions aux exams ;
- Paramètres › Échéances : changer une date, renommer, ajouter ou supprimer (les dates dépendent de ta promo et de ton campus).

### Comparer deux tentatives

- résultats Libft et get_next_line : « depuis la dernière fois : 2 réparée(s) (split, itoa) · 1 cassée (strlcat) », aussi dans « Revoir la dernière tentative ».

### Lenteur

- Libft : une remarque si strtrim, strjoin, strmapi, striteri, strnstr, strlcat, substr ou strdup devient beaucoup plus lente sur une grande chaîne (16 fois plus de caractères, plus de 100 fois plus de temps : signe d'une boucle qui rappelle ft_strlen) ; mesure relative, donc indépendante de la vitesse de la machine ; ft_split n'est pas mesurée (le suivi mémoire du testeur fausserait la mesure).

### Norminette sans sudo

- Paramètres : si la norminette est introuvable, « Installer la norminette » l'installe dans un environnement Python du testeur (sans sudo, pip --user en secours) ; le testeur l'utilise ensuite tout seul.

### Résumé à partager

- Paramètres : « Résumé à partager » écrit ta dernière tentative en quelques lignes (version, système, résultat, ce qui est faux), sans ton code ni tes chemins, à coller sur Discord pour demander de l'aide.

### Couleurs adaptées

- Paramètres : « Couleurs adaptées » remplace le vert et le rouge par du bleu (OK) et de l'orange (FAUX) dans tous les écrans et les résultats en texte, pour les daltoniens.

### Questions pour la soutenance

- Libft : chaque fiche propose 3 questions pour te préparer à la soutenance (cas limites, choix de types, mémoire), sans les réponses. Ce sont nos questions, pas celles d'une grille de correction.

### Relance automatique

- Options du test : « Relance automatique » (Libft) relance les tests dès que tu sauvegardes un .c, un .h ou le Makefile, tant que l'écran des résultats est ouvert à côté de ton éditeur.

### Includes

- nouvelle section dans les trois projets : chaque #include doit exister, aucun .c inclus, aucune fonction utilisée sans déclaration (avec l'en-tête à ajouter, par exemple <stdlib.h> pour malloc) ;
- chaque .h doit compiler seul, même inclus deux fois, et avoir une garde d'inclusion ;
- remarques : un en-tête système inclus pour rien, un .c qui n'inclut aucun .h du projet.
- les remarques identiques sont regroupées : « 7 fichiers : n'inclut aucun .h du projet (ft_isdigit, ft_isalnum, …) » au lieu de 7 lignes.

### Corrections

- ft_lstmap : nouveau test repris d'une vraie trace de la moulinette, un maillon au content NULL au milieu de la liste ; f renvoie NULL pour ce maillon, qui doit rester dans la nouvelle liste (la liste ne doit pas être libérée) ;
- fiche d'une fonction Libft : la commande de terminal héritée de l'ancien testeur (« bash libft/run.sh --ci -v … », qui ne marchait plus) est remplacée par l'action « r : relancer les tests sans quitter le testeur » ;
- écran d'accueil de ft_printf : plus de commande de terminal, il indique le chemin dans le menu ;
- 21 messages des tests (fichiers en trop, hors git, norminette, nm, sanitizers, plantages, boucle infinie…) étaient seulement en français : ils sont traduits dans les 8 langues ;
- note estimée Libft : quand la norminette est introuvable ou désactivée, c'est maintenant reconnu dans toutes les langues (avant, seulement en français).

## 3.3.0 · 2026-11-19

### Mode correction

- nouveau « Mode correction » dans le menu, pour corriger un autre étudiant : tu choisis le dossier du corrigé, le haut de l'écran affiche « testeur des fous | mode : correction » et le menu ne garde que ce qui sert pendant une correction ;
- Tester tout le projet : tous les tests du corrigé, sans cinématiques ni animations ;
- Vérifs de rendu : fichiers en trop, norminette, Makefile (règles, flags, relink), fonctions interdites, en un seul écran, sans lancer les tests ; marche pour Libft, ft_printf et get_next_line ;
- Lancer un test précis : une grille aux flèches pour choisir une fonction Libft, une catégorie ft_printf (%c, %d, malloc, stress…) ou un BUFFER_SIZE get_next_line ; il se relance seul avec tout le détail ; pour la Libft, la liste des cas testés s'affiche (par exemple chaque split(…) essayé) ;
- les tests du corrigé ne comptent pas dans ta progression : ni stats, ni Octets, ni niveau, ni historique de « Tester mon projet » ;
- « Quitter le mode correction » ramène au testeur normal ;
- choix du dossier du corrigé : « Choisir ce dossier », tes propres projets récents ne sont plus mélangés, et un dossier qui n'est pas un projet est refusé tout de suite ;
- si tu avais quitté le testeur en mode correction, il te demande au lancement si tu continues la correction ou si tu reviens au testeur normal ;
- Échap dans le menu de correction ramène au testeur normal ;
- le login du corrigé (lu dans la 1re ligne de son README, sinon le nom du dossier) s'affiche dans le titre ;
- un bandeau « testeur des fous | mode : correction · login » reste en haut de tous ses écrans de résultats, pour ne jamais les confondre avec les tiens ;
- test précis : une ligne explique la catégorie ft_printf ou le BUFFER_SIZE sélectionné ;
- les anneaux du Puits ne s'affichent plus dans les résultats get_next_line du corrigé ;
- « Revoir la dernière tentative » montre de nouveau TA dernière tentative après une correction, pas celle du corrigé ;
- test précis Libft : plus de sections vides ni d'avertissements sans rapport avec le test choisi ;
- « Mode correction » est un bouton bleu à part, juste sous « Tester mon projet », avec le badge NEW ;
- commande directe : tdf correction [chemin] (ou bash run.sh correction [chemin]) ouvre le testeur en mode correction ;
- une page du tuto et une astuce « Le savais-tu ? » présentent le mode correction ;
- les badges NEW restent maintenant le temps de 3 mises à jour (ceux de la 3.2 reviennent).

### Le savais-tu ?

- chaque bulle reste deux fois plus longtemps à l'écran (15 s au lieu de 7,5 s) ;
- 50 nouvelles phrases, sans contexte, pour garder le moral ou faire réfléchir, dans les 8 langues ; elles apparaissent plus souvent.
- les phrases-clins d'œil entre amis sont devenues rares ;
- nouveau réglage dans Paramètres : « Bulles « Le savais-tu ? » : oui / non ».

### Menu et README

- la vague de lumière sur le titre et le fou ne se met plus en pause quand tu bouges les flèches ;
- README refait : tout le testeur en un coup d'œil, avec 3 captures d'écran (docs/captures).

### Mode debug

- les rapports affichés dans le menu n'ont plus de conseils de ligne de commande (--ci, -v, --valgrind…) ;
- le mode debug ne laisse plus un écran vide pendant toute l'analyse : une barre d'avancement affiche l'étape en cours, le temps écoulé et le temps restant estimé d'après ton dernier passage ; Ctrl+C arrête ;
- dès le premier passage, une estimation approximative du temps restant s'affiche.

## 3.2.0 · 2026-11-18

### Libft

- ft_lstclear : nouveau test repris d'une trace de la moulinette, un maillon au content NULL au milieu de la liste ; del doit être appelée sur chaque maillon, même quand son content vaut NULL.

### Norminette

- les erreurs de la norminette se voient clairement dans les trois projets : bannière rouge sur les résultats, touche n pour la liste complète (fichier, ligne, colonne, règle, explication) ;
- Libft : la fiche de chaque fonction (touche f) montre les erreurs de Norme de son fichier ;
- une norminette installée mais cassée (le module Python manque) n'est plus prise pour une norminette sans erreur : le testeur dit qu'elle est introuvable.

### get_next_line

- nouvel écran de résultats dans le style du testeur : bilan, BUFFER_SIZE testés, anneaux du Puits, norminette, vérifications par partie et détail de chacune avec ce qu'il faut corriger ;
- « Revoir la dernière tentative » rouvre cet écran ;
- un test qui échoue seulement avec BUFFER_SIZE=10000000 passe en avertissement (on ne sait pas si la moulinette teste une taille aussi grande), avec le conseil d'allouer le tampon avec malloc ;
- un échec dans la partie « Pour info (hors sujet) » ne compte plus comme un échec.

### Chevalier

- Tenues : un rayon « Tenues » directement dans la garde-robe (◀ ▶, ou Chevalier › Tenues) : « ＋ Enregistrer ce que je porte », puis jusqu'à 5 tenues ; survoler une tenue la montre sur ton chevalier, Entrée ouvre un petit menu (porter, remplacer par ce que je porte, renommer, supprimer) ; tout se fait aux flèches et à Entrée ; elles sont gardées dans `tenues.txt`, à côté de la sauvegarde ;
- garde-robe et boutique : les actions possibles s'affichent juste sous la liste, au lieu d'une ligne en bas de l'écran ;
- grand aperçu (touche v, dans la garde-robe, la boutique et les tenues) : ton chevalier en grand, avec l'objet survolé ;
- pseudo : vraie saisie (les lettres z, q, s, d ne sont plus prises pour des flèches), avec curseur (◀ ▶), Ctrl+U pour tout effacer, compteur de caractères, aperçu dans la couleur du pseudo, Échap pour annuler ; lettres, chiffres et - _ . seulement ; la même saisie sert pour la bio, les tenues et les chemins.

### Examshell des fous

- grademe refuse un rendu avec des fichiers en trop (garbage files) : seuls les fichiers demandés sont acceptés dans `rendu/<exercice>/`, la liste des fichiers en trop s'affiche ; la banque n'est pas concernée.

### Stats et credits

- Stats : ↓ sur les pages Libft, ft_printf, get_next_line et Exam ouvre les détails (chaque fonction ou test, validé ou non, nombre d'échecs, dernier échec, types d'échec) ;
- Stats : nouvel onglet get_next_line (passages, dernier et meilleur score, validé ou non, anneaux du dernier Puits, tes passages, ce qui échoue le plus) ;
- « Ce qui échoue le plus » : noms des tests get_next_line lisibles et colonnes alignées ;
- credits refaits pour tout le testeur : Libft, ft_printf, get_next_line, Examshell des fous et banque, moteur de tests, lore et langues.

### Confort

- Tester mon projet : options du test aux flèches, gardées d'un lancement à l'autre : mode debug (tous les rapports détaillés), audit complet, valgrind en plus, sans cinématiques, sans animations ;
- un badge NEW rose signale les nouveautés de la version, là où elles se trouvent (il disparaît à la version suivante) ;
- l'option `--debug` de la ligne de commande est retirée : le mode debug se règle dans Tester mon projet › Options du test ;
- `bash run.sh projet <chemin>` (ou `bash run.sh <chemin>`) teste le projet puis ouvre le vrai menu, avec le titre et le fou ;
- Tester mon projet : après ↑ (écrire un chemin), ↓ ramène à la liste ;
- « Le savais-tu ? » apparaît directement dans son style, en fondu, sans passer par du texte blanc ;
- « Le savais-tu ? » n'est plus coupé : la bulle de gauche ne descend plus sur la description du menu, et une astuce trop longue pour la place disponible est remplacée par une autre au lieu d'être tronquée ;
- get_next_line : la cinématique du Puits se joue de nouveau après le test, avant le rapport ;
- Banque d'exercices : chaque exercice affiche les Octets qu'il rapporte à la première réussite (+15 à +30 ◈) ;
- le changelog affiché dans le testeur montre de nouveau le lien du Discord en entier.

## 3.1.1 · 2026-11-16

- examshell : les flèches maintenues ou tapées vite ne figent plus les menus : seules les lignes qui changent sont réécrites (environ 200 octets par flèche au lieu de 13 Ko) et plus aucun appui n'est perdu ; plus de « [A » dans la ligne de commande ;
- examshell lancé depuis le menu : il reste dans l'écran du testeur, plus rien ne traîne dans le terminal après l'avoir quitté ;
- résultats Libft et ft_printf : l'écran ne se ferme plus tout seul après quelques secondes (la réponse de certains terminaux, kitty, WezTerm, Ghostty, iTerm2…, était lue comme la touche Échap) ; les touches tapées pendant les tests sont ignorées ;
- les dossiers de compilation font le ménage tout seuls : seule la version à jour de chaque cache est gardée, les anciennes versions et les caches des autres langues (inutilisés depuis plus d'une heure) sont supprimés.

## 3.1.0 · 2026-11-15

### Un seul menu, graphique

- `bash run.sh` ou `tdf` ouvre directement le menu graphique d'origine : titre puis fou centrés en haut, chevalier à gauche, choix centrés ;
- premier bouton « Tester mon projet » : « . » pour le dossier où tu es, les projets trouvés en raccourci, ou le parcours du PC comme dans zsh (Tab, Tab répété, ▶ ouvre, ◀ remonte) ;
- puis Exam en C, Banque d'exercices, Revoir la dernière tentative, Chevalier, Lore, Stats, Paramètres, Quitter ;
- conseils d'affichage au premier lancement, après chaque mise à jour, et dès qu'un problème est détecté (terminal plus petit que 120 × 38, pas d'UTF-8, couleurs limitées) ; ils rappellent aussi de mettre le testeur sur un côté et l'éditeur en grand à côté ;
- après une mise à jour (`git pull`), tout se passe comme à la première installation (conseils, tuto, changelog), sans perdre ta progression ;
- premier lancement : la langue, l'écran d'accueil, le login, puis le tuto ; ensuite plus rien avant le menu ;
- si l'interface graphique ne compile pas, l'ancien menu texte prend le relais.

### Le savais-tu ?

- les conseils apparaissent tour à tour à gauche et à droite du menu, avec un effet pop (le texte jaillit, puis se resserre), restent quelques secondes puis disparaissent en fondu ;
- 50 conseils pour mieux utiliser le testeur et 15 phrases bienveillantes ; de temps en temps, un easter egg.

### get_next_line

- BUFFER_SIZE=0 et BUFFER_SIZE=-1 : get_next_line doit renvoyer NULL, sans planter (des étudiants rapportent que la moulinette teste ce cas).

### Tester mon projet

- aux flèches : « Tester ce dossier » en haut, puis tes derniers tests (chemin, score, date) qu'Entrée relance, puis les projets trouvés à côté du testeur ;
- ↑ tout en haut pour écrire un chemin : Tab complète comme zsh, sans tenir compte des majuscules, Tab répété fait défiler, ▶ ouvre, ◀ remonte ;
- les 10 derniers projets testés sont gardés.

### Discord, crédits et Changelog

- le Discord s'appelle « 42 Next Global - Serveur non Officiel » ; contact : @splatch_afk ;
- crédits du testeur des fous (et non plus d'une édition Libft ou printf), avec le rappel que c'est un testeur et pas un jeu vidéo ;
- « Nouveautés » devient « Changelog », avec le lien du Discord, cliquable (Ctrl + clic) dans les terminaux qui le permettent ;
- la trace « Nous aider » (touche t) est créée dans `testeur_des_fous/trace/` ;
- le mode texte, qui ne changeait rien, est retiré.

### Progression

- Profil : les succès se parcourent aux flèches, avec pour chacun s'il est débloqué et comment le débloquer ;
- la cape et le casque du vétéran se débloquent dès qu'un passage Libft sans échec est enregistré ;
- holygraph : un projet réussi une fois sans échec reste validé pour toujours ; les modules après Programming Fundamentals sont grisés en attendant leurs testeurs ;
- banque : le nombre d'exercices et de réussites s'affiche pour chaque catégorie.

### Niveaux et rangs

- le niveau monte sans limite avec l'XP (tests Libft et ft_printf, banque, exam) ;
- un nouveau rang tous les 10 niveaux, avec des noms tirés de la Cité : Apprenti de la Tour, Gardien des Fondations, Forgeron des Formats, Porteur de Lanterne, Plongeur du Puits, Trieur des Deux Piles, Veilleur du Silence, Ouvreur de Portes, Horloger du Mécanisme, Architecte de la Cité, puis Légende de la Cité (II, III…) ;
- le rang s'affiche sous ton chevalier dans le menu, sur le profil et dans les Stats (avec le niveau du prochain rang) ; un écran « Nouveau rang » apparaît quand tu en changes ;
- Chevalier › Rangs : tous les rangs, ceux déjà passés en vert, le tien en surbrillance, ceux à venir grisés, et en bas ta progression vers le prochain.

### Confort

- le testeur reste à l'écran entre deux choix : plus de retour furtif au terminal ;
- les conseils d'affichage ne reviennent plus à chaque retour au menu : une fois par problème détecté (et toujours au premier lancement et après une mise à jour) ;
- Tester mon projet : un encadré explique où chercher ton projet (../ quand le testeur est à côté, . pour ici, ~/ et /, fichiers attendus) et rappelle le dossier où tu es ;
- « Le savais-tu ? » ne reste plus bloqué en blanc quand tu reviens au menu ;
- Nous aider : après « t », le chemin de la trace reste affiché sur la page ;
- Stats › Courbes : mention « en cours d'amélioration · BETA ».

### Stats

- les pages prennent toute la largeur du terminal ;
- nouvelle page Courbes, sur tes 50 dernières tentatives : réussite par tentative (couleur du projet), niveau et XP, activité par jour, exercices d'exam et de la banque réussis cumulés ;
- Historique : les 50 dernières tentatives se parcourent aux flèches, avec pour chacune la date, le projet, le score, l'écart avec la tentative d'avant et ce qui a échoué ;
- seules les 50 dernières tentatives sont gardées (c'est écrit sur la page) ; un projet validé une fois reste validé même quand sa tentative est supprimée.

### Après un test

- l'écran des résultats s'affiche directement avec tous les tests et leur détail ; en le quittant, retour au menu, sans « Entrée pour continuer » ;
- « Revoir la dernière tentative » rouvre ces résultats depuis le menu (Libft, ft_printf, rapport get_next_line, dernière correction de la banque) ;
- les rapports texte (get_next_line, mode texte) s'affichent dans une fenêtre graphique qu'on fait défiler ;
- plus d'images en pixels à droite des tests ;
- cinématiques seulement quand une étape est franchie : une partie de la Libft terminée, une nouvelle chaîne de ft_printf brisée ;
- toutes les cinématiques se revoient dans Lore : Libft, ft_printf (Fonderie, chaînes, big boss, fins), get_next_line (le Puits de ton dernier passage), l'Épreuve du Silence, la fin.

### Cinématiques

- le Puits (get_next_line), l'Épreuve du Silence (avant et après l'exam), le dernier mécanisme et la fin secrète sont redessinés en pixel art, dans le même style que la Tour de la Libft et la Fonderie de ft_printf, avec ton chevalier, Moulinette et les gardiens en peluche ;
- le Puits : la lanterne descend le long des 22 anneaux, bleus quand le test passe, rouges quand il échoue ;
- l'Épreuve : les portes s'ouvrent une à une selon ton résultat ;
- Lore : la Libft se rejoue scène par scène (intro, trois salles, trois combats après un test, finale), même sans test chargé ; get_next_line, l'exam et la fin se rejouent sans quitter le menu, même si le lore est désactivé pendant les tests.

### Banque d'exercices graphique

- la banque passe dans le menu graphique : onglets Tout, Exam, Libft, printf, sujet qui défile, boutons Corriger mon code, Langue du sujet, Retour ;
- la correction reste celle de l'examshell (mêmes tests, Norme, sanitizers) et s'affiche dans une fenêtre graphique.

### Tuto et nouveautés

- tuto graphique en 6 écrans au premier lancement : les touches, tester un projet, l'exam, la banque, Chevalier/Lore/Stats, Paramètres ;
- à chaque nouvelle version, un écran « Nouveautés de la version X » s'affiche une fois ;
- les deux se revoient depuis Paramètres.

### Le fou

- plus précis : rendu en demi-blocs à partir du dessin peint (deux pixels de couleur par case), dans le menu et l'en-tête de l'examshell des fous.

### Flèches

- une flèche maintenue ne fige plus l'écran : plus d'animations de couleur redessinées à chaque image, les appuis répétés sont regroupés ;
- ✓ à la place de ✔ dans la banque (il était coupé dans certains terminaux).

### Banque d'exercices

- aux flèches : onglets Tout, Exam, Libft, printf (◀ ▶), Entrée ouvre le sujet ;
- sous le sujet : Corriger mon code, Langue du sujet (◀ ▶), Retour à la liste ;
- plus besoin de taper `liste`, `ouvre` ou `grademe`.

### Examshell des fous

- en-tête plus petit, en haut à gauche : le fou et « EXAMSHELL DES FOUS » quand la place le permet, le titre seul sinon ;
- commandes en badges de couleurs claires (grademe, sujet, status, finish, help), comme le badge Discord ;
- SUCCESS et FAILURE en badges vert et rose ;
- une commande mal tapée propose la plus proche (« Tu voulais dire grademe ? »), Entrée pour accepter.

### Langues

- les 94 sujets de l'exam et de la banque existent en 8 langues ; `sujet <code>` (fr, en, es, de, it, pt, tr, ru), l'anglais sert de repli ;
- la langue du sujet suit celle de l'interface par défaut ;
- lanceur, aide, examshell, banque, répliques des boss, rapports Libft, ft_printf et get_next_line, fichiers parasites et valgrind traduits ;
- les sujets anglais Libft et printf n'ont plus de lignes en français ;
- corrigé : « Réglages » et « Paramètres » donnaient le même mot en anglais, les Octets de l'avatar, « niv. », « programme », « fonction » et les notions Libft et printf de la banque restaient en français, les notions en cyrillique étaient coupées au milieu d'une lettre.

### README

- réécrit : démarrage en 30 secondes, le menu et ses touches, l'examshell des fous et la banque pas à pas ;
- deux commandes seulement : `run.sh exam` et `--debug`.

## 3.0.0 · 2026-11-13

Un seul testeur réunit le testeur des fous Libft (2.2.1) et le testeur des fous printf (1.1.1), et ajoute get_next_line, un examshell en C et une banque d'exercices.

### Lancement

- `bash run.sh` ou `tdf` sans argument : menu aux flèches avec les projets trouvés, l'exam, la banque, le menu du testeur ; aucune commande à connaître ;
- premier lancement : langue, interface graphique ou texte, commande `tdf` à installer sans sudo (`~/.local/bin/tdf`, `tdf maj`, `tdf desinstaller`) ;
- en-tête « LE TESTEUR DES FOUS » avec le fou en ASCII couleur, qui s'adapte à la taille du terminal (grosses lettres et grand fou sur grand écran, texte simple sur tout petit) ;
- tout se passe dans un seul terminal : plus de fenêtre séparée, plus de nouveau terminal qui s'ouvre.

### Lore « La Cité qui compile »

- histoire sérieuse réécrite : la Tour des Fondations (Libft), la Fonderie des Formats (printf), le Puits (get_next_line), l'Épreuve du Silence (exam), les Deux Piles (push_swap, plus tard) ;
- décors peints : la tour aux 43 fenêtres qui s'allument selon tes fonctions, les trois gardiens, la Fonderie où Moulinette est en cage et sort quand les 9 chaînes sont brisées, le Puits aux 22 anneaux, l'Épreuve aux 4 portes, la fin et la fin secrète ;
- Lore → Carte de la Cité : chaque lieu s'allume selon ta progression, Entrée pour t'approcher ;
- Marvin et sa garde-robe repeints : 37 objets ; la sauvegarde passe au format 4 et rembourse en Octets les objets disparus ;
- images dans le terminal (kitty, sixel) ou en cellules fines ; mode texte toujours disponible (`--no-lore`).

### Langues

- français, anglais, espagnol, allemand, italien, portugais, turc et russe, au choix au premier lancement et dans Paramètres ;
- une traduction mal formée est ignorée au lieu de faire planter le testeur.

### Conformité et trace moulinette

- printf : une trace au même format que celle de la moulinette (mêmes blocs, mêmes intitulés), enregistrée dans `~/.testeur_des_fous/traces/` ;
- la compilation est faite deux fois, dont une avec des `CFLAGS` imposés comme le fait la moulinette : un `-c` rangé dans `CFLAGS` est détecté ;
- fichiers parasites : README en trop, fichiers hors sujet, `.c` jamais compilés, `.h` jamais inclus, doublons ; les fichiers pas encore dans git qu'un `git add .` enverrait sont signalés ;
- Libft : fonctions d'aide non static et variables globales signalées (sujet 4.1).

### Examshell

- complétion Tab des commandes et de leurs arguments, historique avec les flèches ;
- mode série façon 42-cli : 1 à 5 exercices, difficulté croissante ou fixe (`--serie`, `--difficulte`).

### Sécurité et fiabilité

- audit : appels au shell protégés (chemins avec apostrophes ou `$`), fichiers temporaires créés avec `mktemp`, commande `tdf` écrite sans risque ;
- les décodeurs PNG et JPG, la lecture d'une sauvegarde et les fichiers de langue ont été testés au fuzzing (ASan et UBSan) sans plantage ;
- valgrind est essayé avant usage : s'il ne démarre pas, le testeur le dit et continue avec ASan ;
- testé sur Ubuntu 24.04, Fedora 45, Fedora 44, Debian et Arch ; macOS codé mais non vérifié.

### Discord

- à côté du lien : « Lien mort ? Contacte splatch_afk sur Discord ».

### Banque d'exercices

- `run.sh banque`, ou Tester puis Banque d'exercices : les 94 exercices du testeur (57 de l'exam, 21 d'entraînement Libft, 16 d'entraînement printf), dans l'ordre que tu veux ;
- `liste [exam|libft|printf] [niveau]`, `cherche MOT` (nom ou notion), `ouvre N`, `grademe`, `sujet`, `fait`, `aide` ;
- tu codes dans `testeur_des_fous/banque_travail/<source>/<exercice>/` ; l'exam est corrigé comme à l'exam, Libft et printf par leur propre testeur (Norme, sanitizers, échecs de malloc) ;
- Octets et XP au premier succès, progression gardée dans la sauvegarde.

### get_next_line

- `run.sh gnl`, détection d'un dossier get_next_line à côté du testeur, entrée get_next_line du menu Tester ;
- d'après le sujet v1.3 : les 3 fichiers à la racine, prototype, compilation avec et sans `-D BUFFER_SIZE`, seulement `read`, `malloc` et `free` (`lseek` interdit), aucune variable globale, Norme, README ;
- 22 tests lancés avec 7 BUFFER_SIZE (1 à 10 000 000) et sans `-D` : fichiers vides, sans `\n` final, lignes autour de BUFFER_SIZE, très longues lignes, gros fichiers, NULL après la fin, entrée standard, tubes, fd invalides, dossier, read qui échoue, chaque malloc qui échoue, lecture minimale ;
- erreurs mémoire et fuites avec le fichier et la ligne (AddressSanitizer quand il est là) ; BUFFER_SIZE=0 et négatif, et plusieurs fd en alternance, pour info seulement ;
- résultats dans les Stats et le journal de debug.

### Printf

- cas limites et write en échec passent en bonus : affichés, sans faire échouer le run.

### Lancement, debug et stats

- barre de progression pendant la préparation ; l'interface se compile en parallèle et reste en cache (environ 3 fois plus rapide sur le disque Windows) ;
- l'analyse de ft_printf ne recopie plus les anciens testeurs rangés dans le projet ;
- `--menu`, ou « Menu seul » au lancement : stats, chevalier et lore sans lancer de tests, même sans aucun projet ;
- l'exam se lance sans projet à côté ;
- journal de chaque session dans `~/.testeur_des_fous/debug/` et commandes `run.sh debug` (`liste`, `N`, `suivre`, `paquet`, `effacer`) ;
- Stats en 5 pages (Résumé, Libft, ft_printf, Exam, Historique) : graphique des derniers lancements, plus longue série, fonctions pas encore validées, conversions et flags, exercices de l'exam réussis par niveau, historique détaillé.

### Exam

- `run.sh exam` ou Tester, puis Exam en C : un examshell en C, sans Python ;
- 57 exercices sur 4 niveaux (12, 20, 15, 10), énoncés en français et en anglais, 25 points par niveau, 100 pour valider ;
- session réglable : examen ou entraînement, chronomètre de 3 h, attente après un échec, trace, langue, conditions réelles ;
- `grademe` : fichiers attendus, compilation, fonctions autorisées, sortie comparée octet par octet, 5 s par test, puis contrôle mémoire à titre d'information ;
- `skip`, `reroll`, `trace` avec un code personnel, lié au login ; un exam passé avec un cheat ne rapporte rien ;
- Octets et XP selon la réussite ; l'exam alimente l'écran Stats.

### Menu et Stats

- le menu passe de 13 boutons à 6 : Tester, Chevalier, Lore, Stats, Paramètres, Quitter ; tout ce qui existait reste accessible dans les sous-menus ;
- Tester : relancer, résultats détaillés, entraînement, et passer de Libft à ft_printf sans quitter ; l'exam, la banque d'exercices, get_next_line et push_swap sont annoncés en gris ;
- Stats : progression de chaque module, avancement global, activité (jours actifs, série, réussite récente) et faiblesses (ce qui échoue le plus souvent, avec le type d'échec) ; l'historique est gardé dans `~/.testeur_des_fous/stats.txt` ;
- `--anim on|off` et le réglage « animations » du menu sont désormais le même réglage.

### Fusion

- Libft et printf sont deux modules du même testeur ; le moteur commun n'existe plus qu'en un exemplaire (`moteur/`) ;
- le testeur se clone à côté des projets et les détecte tout seul ; `--projet CHEMIN` pour en désigner un ;
- `-a` coupe les animations pour un lancement, `--anim on|off` pour de bon ; `--no-lore` pour les tests seuls ;
- sauvegarde au format 3 : l'ancienne est reprise sans perte et copiée dans `~/.testeur_des_fous/copies/save_avant_v3.txt` ; une copie par jour, 7 gardées ; dossier et fichiers lisibles par toi seul ;
- les résultats sont les mêmes que ceux des testeurs Libft 2.2.1 et printf 1.1.1 sur le même code ;
- plus aucun commentaire dans le code.

### Socle

- dépôt unique, licence MIT ;
- `run.sh` : `--version`, `--help` ;
- `outils/banc.sh` : lance le testeur avec un dossier personnel factice, sans toucher à la vraie sauvegarde ;
- `outils/distros.sh` : lance une commande sur plusieurs distributions ;
- `outils/verif.sh` : contrôles du dépôt.
