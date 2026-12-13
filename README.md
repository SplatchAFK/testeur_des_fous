# Le testeur des fous

> **Version 3.9.0** · [nouveautés](docs/nouveautes/3.9.md) · [historique](CHANGELOG.md) · créé et vibe-codé par **Splatch** (`romasant`) pour les étudiants de 42 Next · projet étudiant non officiel.

**Un seul testeur pour Libft, ft_printf, get_next_line et push_swap, un examshell en C, une banque d'exercices et un mode correction.** Il teste comme la moulinette, ne contient aucune solution et n'écrit rien à ta place : il casse ton code et te montre où regarder. Tout se fait aux flèches, dans un seul menu.

<p align="center"><img src="docs/captures/menu.png" width="820" alt="Le menu du testeur des fous"></p>

## Démarrer en 30 secondes

```bash
git clone https://github.com/SplatchAFK/testeur_des_fous.git   # à côté de tes projets, pas dedans
bash testeur_des_fous/run.sh
```

```text
ton_dossier/
├── testeur_des_fous/
├── libft/
├── ft_printf/
├── get_next_line/
└── push_swap/
```

Mets ton terminal en plein écran, choisis ta langue, suis le tuto (7 écrans, tu peux le passer). Il te faut seulement `bash`, `cc` et `make`, sans `sudo`. `norminette` et `valgrind` servent s'ils sont installés (pour ft_printf, valgrind a aussi besoin de ses en-têtes, paquet `valgrind-devel` ; sinon le testeur utilise ASan).

Astuce : Paramètres › « Installer la commande tdf », puis `tdf` suffit dans n'importe quel dossier. Le testeur se met à jour tout seul au lancement (une vérification par heure au plus) ; `tdf maj` force la mise à jour. Une fois par jour, cette vérification lit le fichier `version.txt` de la dernière release : GitHub compte ces téléchargements, ce qui donne le nombre de testeurs lancés chaque jour. Au premier lancement, le testeur te demande une seule fois si tu veux partager des stats anonymes : avec Oui, il compte de la même façon, une fois par jour au plus, des faits généraux (module, langue, système, tranche de réussite, fonctions et sujets d'exam ratés, version), tous listés dans `moteur/compteurs.txt`. Jamais ton login, ton code, tes chemins ni tes fichiers. Tu changes d'avis dans Paramètres › Stats anonymes ; `TDF_SANS_PARTAGE=1` coupe tout. Tu as supprimé puis recloné le testeur ailleurs ? Paramètres › « Réinstaller la commande tdf ».

Après chaque mise à jour, Paramètres › « Nouveautés » montre ce qui a changé, page par page, avec un bouton pour y aller ([nouveautés de la 3.9](docs/nouveautes/3.9.md)).

## Tester ton projet

« Tester mon projet », puis « . » pour le dossier où tu es, Tab pour parcourir comme dans zsh, ou un des projets trouvés. Les résultats s'affichent tout de suite : Entrée sur une fonction ouvre un petit menu (fiche, norminette, audit de la moulinette, relancer les tests). « Revoir la dernière tentative » les rouvre plus tard, et « Tout voir » montre tout le détail : chaque test ligne par ligne, la norminette complète, ce que le module a affiché et le journal.

Les tests tournent en parallèle sur tous les cœurs du PC, sans en retirer un seul : sur un même PC, Libft passe de 11 à 8 s, ft_printf de 15 à 9 s, get_next_line de 20 à 8 s, et un push_swap propre prend environ 7 s.

<p align="center"><img src="docs/captures/libft.png" width="720" alt="Résultats Libft : une case par fonction, Entrée ouvre la fiche, la norminette, l'audit ou la relance"></p>

| Projet | Ce qui est vérifié |
|---|---|
| Libft | 43 fonctions selon le sujet v1.3 (is* qui renvoient 1, calloc(0) libérable), prototypes comparés au sujet (.h et .c), includes, fuites et erreurs mémoire (ASan, UBSan, valgrind en option), Norme, Makefile (règles, relink, flags), fichiers parasites, fonctions interdites |
| ft_printf | sujet v1.1 (sans bonus) : chaque conversion, valeur de retour, `write` et `malloc` qui échouent, stress aléatoire, trace au format de la moulinette |
| get_next_line | sujet v1.3 (sans bonus) : 7 BUFFER_SIZE et sans `-D`, entrée standard, fd invalides, `read` et `malloc` qui échouent, fuites, Norme |
| push_swap (bêta) | sujet v1.2 : erreurs (`Error` sur la sortie d'erreur, doublons, hors `int`), toutes les piles de 3, 4 et 5 nombres, toutes les tailles de 1 à 50 nombres avec chaque option, 100 et 500 nombres avec les paliers du sujet, piles à l'envers, 1000 nombres, `--simple`, `--medium`, `--complex`, `--adaptive`, `--bench` et les seuils de désordre, croissance des coups de `--medium` et `--complex`, fuites sur 14 chemins (chaque option, `--bench`, sans argument, pile triée), relink, `make fclean` et `make re`, fonctions autorisées, variables globales, Norme, README |

Le testeur compile ton projet comme la moulinette (`CFLAGS` imposés compris), repère les fichiers qu'un `git add .` enverrait en trop et vérifie le README demandé par les sujets (1re ligne, Description, Instructions, Resources, en anglais ou en français).

**Options du test** (sous la liste des dossiers) : mode debug, audit complet, valgrind en plus, sans cinématiques, sans animations. Le mode debug affiche tous les rapports détaillés, avec une barre d'avancement et le temps restant.

## push_swap (bêta)

**Version bêta.** push_swap n'a pas de moulinette officielle : avant sa sortie, chaque vérification du testeur a été passée dans un entonnoir de plus de 100 000 essais (le vérificateur comparé à une version écrite à part, des dizaines de milliers de tris réels, plus de 40 push_swap cassés exprès, des lancements répétés sous forte charge). Un résultat te semble faux ? Signale-le sur Discord.

push_swap n'a pas de moulinette : le testeur vérifie ce que le sujet demande, sans juger ton algorithme à ta place. Chaque tri est rejoué avec ton propre programme, puis vérifié coup par coup (`sa`, `pb`, `rra`…) : une opération inconnue, une pile b non vide ou un nombre mal placé est signalé avec la ligne exacte. Pour 100 et 500 nombres, des dizaines de tirages donnent ton pire cas, ta moyenne et ton palier (moins de 2000, 1500 ou 700 coups pour 100 nombres ; 12000, 8000 ou 5500 pour 500).

Une ligne marquée ▸ se revoit **pas à pas** : Entrée, et les piles a et b se rejouent coup par coup, chaque nombre en barre de couleur (◀ ▶ un coup, Espace lecture, ▲ ▼ vitesse).

Stats › push_swap garde tes passages : le dernier, le meilleur, tes coups pour 100 et 500 nombres et ce qui échoue le plus.

<p align="center"><img src="docs/captures/push_swap.png" width="720" alt="Résultats push_swap : jauges des 100 et 500 nombres, sections du sujet et détail du test choisi"></p>

## Holygraph 42 Next

Stats › Badges et holygraph : les 8 milestones du Common Core avec tes dates (J-x), et pour chaque projet ses preuves : tests complets, rendu, norminette, commit poussé, code identique à celui testé. Une pastille verte quand le testeur des fous a validé ton code actuel, rouge quand il faut retester, et la marche à suivre pour ce qui manque. L'exam de la milestone 2 se prépare avec l'examen blanc de l'examshell.

<p align="center"><img src="docs/captures/holygraph.png" width="720" alt="Le holygraph : les 8 milestones et les preuves de Libft"></p>

## Mode correction

Tu corriges quelqu'un ? Le bouton bleu « Mode correction » du menu, ou directement :

```bash
tdf correction ../son_projet     # ou : bash testeur_des_fous/run.sh correction ../son_projet
```

Le testeur ne s'occupe plus que du dossier du corrigé, avec son login en haut de l'écran :

- **Tester tout le projet** : tous ses tests, sans cinématiques ni animations ;
- **Vérifs de rendu** : fichiers en trop, norminette, Makefile, fonctions interdites, en un seul écran ;
- **Lancer un test précis** : une fonction Libft, une catégorie ft_printf ou un BUFFER_SIZE, relancé seul avec tout le détail (pour la Libft, chaque cas testé) ;
- **Parchemin de correction** : à gauche, ce que le testeur a déjà vérifié se coche tout seul, et tu coches à la main les points propres au projet (memmove, va_arg, la variable statique…) et ton retour écrit ;
- **Tout voir** : ce qui a échoué, sans code, à recopier dans ton retour de correction.

Un chrono discret compte la durée de la correction. Ses résultats ne comptent pas dans ta progression. Échap ramène au testeur normal.

<p align="center"><img src="docs/captures/correction.png" width="640" alt="Le mode correction"></p>

## L'examshell des fous

Examen blanc de 3 h, série d'exercices ou entraînement libre, tout se règle aux flèches.

1. Lis le sujet dans `testeur_des_fous/exam/sujet/<exercice>/`.
2. Écris ton code dans `testeur_des_fous/exam/rendu/<exercice>/`, dans un autre terminal.
3. Dans l'examshell, tape `grademe`. Autres commandes : `sujet` (`sujet en`, `sujet es`…), `status`, `help`, `finish`. En entraînement et en série, `reroll` donne un autre exercice du même niveau. En entraînement, la ligne « Exercices » des réglages ouvre la liste de tous les exercices : coche ceux que tu veux travailler, ils arrivent dans l'ordre de ta liste.

La correction compile avec `cc -Wall -Wextra -Werror`, refuse les fonctions non autorisées, compare ta sortie octet par octet et signale les erreurs mémoire. Une commande mal tapée ? Le testeur propose la bonne.

## La banque d'exercices

120 exercices au choix, en 8 langues : 58 pour l'exam, 21 d'entraînement Libft, 16 d'entraînement printf et les 25 défis de Noël. ◀ ▶ change d'onglet, Entrée ouvre le sujet, puis « Corriger mon code ». Un exercice qui fuit ou qui a une erreur mémoire (ASan, UBSan) est refusé, avec le rapport dans la trace.

## Les défis de Noël

Du 1er au 25 décembre, menu principal › **Défis de Noël** : un calendrier de 25 cases, un nouveau défi chaque jour, écrit pour l'occasion dans les 8 langues, corrigé comme à l'exam. Le 25, le boss **ft_noel** et ses 3 crans de vie. Tous les 5 défis réussis, une pièce de la tenue de Noël (elle ne s'achète pas), et pour les 25, le badge « Calendrier de Noël 2026 » et un petit bonnet sous ton chevalier dans le menu (◀ pour le voir). Le 27 décembre, le calendrier se range : les défis restent dans la banque, onglet Noël.

<p align="center"><img src="docs/captures/noel.png" width="720" alt="Le calendrier des défis de Noël"></p>

## Ta progression

Chaque test réussi rapporte de l'expérience et des Octets. Dépense-les dans la boutique : 18 collections de tenues (dont le voyageur galactique) à essayer en entier, une promo chaque semaine (une collection et une pièce à -20 %), une recherche par nom (touche /), et un rayon Personnalisation qui change le testeur lui-même (couleurs du menu, curseur, emblème, teintures), avec un aperçu avant l'achat. Habille ton chevalier dans la garde-robe (il est animé, ça se coupe dans Paramètres › Réglages › Animations) et exporte-le en image SVG animée avec la touche E pour ton profil GitHub, suis tes courbes dans Stats (par tentative, par jour ou par semaine, touche t) et tes compétences (chaînes, mémoire, listes chaînées…), et découvre l'histoire de « la Cité qui compile » en pixel art (c'est un testeur, pas un jeu vidéo : tout se coupe dans les options).

<p align="center"><img src="docs/captures/boutique.png" width="720" alt="La boutique : chaque collection s'essaie en entier sur ton chevalier avant l'achat"></p>

Ta sauvegarde est dans `~/.testeur_des_fous/`, hors du dossier du testeur : tu peux le supprimer ou le recloner sans rien perdre.

## Le menu en bref

| Touche | Action |
|---|---|
| ↑ ↓ | choisir |
| Entrée | valider |
| ◀ ▶ | onglet ou réglage |
| / | rechercher un objet (boutique, garde-robe) |
| C | teindre l'objet porté (avec une teinture achetée) |
| Échap | revenir |

Langues : français, anglais, espagnol, allemand, italien, portugais, turc, russe (Paramètres › Réglages). Le lien Discord, en bas du menu principal, s'ouvre d'un clic.

## Un problème ?

Active le mode debug (Tester mon projet › Options du test). Chaque lancement est noté dans `~/.testeur_des_fous/debug/` : envoie ce dossier sur Discord si tu bloques. Pendant une analyse, Échap ou Ctrl+C l'arrête.

## Discord

Serveur 42 Next Global (non officiel) · entraide, bugs, idées : [discord.gg/SwAmfRcXCH](https://discord.gg/SwAmfRcXCH) · lien mort ? Contacte **@splatch_afk** sur Discord.

## Crédits et licence

- Créé et vibe-codé par Splatch (`romasant`). Licence MIT, voir [LICENSE](LICENSE). Projet étudiant, sans lien officiel avec l'Association 42.
- Exam : la liste des 58 exercices vient de [42exam.net](https://42exam.net/) (rang 02) et de [Don't Panic](https://code-dontpanic.lovable.app/). Les énoncés sont réécrits avec nos mots. Idée de départ et première version de l'examshell : exam_shell de [Sam-Sepi00l](https://github.com/Sam-Sepi00l) (dépôt qui n'est plus public), avec son accord.
- Mode série de l'exam et commande `tdf` : inspirés de [42-cli](https://github.com/brunogo25/42-cli) de Bruno Gomez.
- Tests Libft, ft_printf et get_next_line : inspirés des testeurs de [Tripouille](https://github.com/Tripouille) ([libftTester](https://github.com/Tripouille/libftTester), [gnlTester](https://github.com/Tripouille/gnlTester), [printfTester](https://github.com/Tripouille/printfTester)) et de [francinette](https://github.com/xicodomingues/francinette) de xicodomingues (archivé).
- Moulinette, la vraie, est une chatte grise et libre.
