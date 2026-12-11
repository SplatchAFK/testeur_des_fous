#!/usr/bin/env bash
set -u

ICI="$(cd "$(dirname "$0")" && pwd)"
export TDF_RACINE="${TDF_RACINE:-$(cd "$ICI/../.." && pwd)}"
RACINE="$(cd "$ICI/../.." && pwd)"
MOT="$RACINE/moteur"
TDF_JOURNAL_MOD="gnl"
. "$MOT/chargement.sh"
. "$MOT/langue.sh"
. "$MOT/conformite.sh"
CC="${CC:-cc}"
OS="$(uname -s 2>/dev/null)"
PROJET="${TDF_PROJET:-}"
NOM="${TDF_NOM:-testeur_des_fous}"
VERSION="$(sed -n 's/^# *define TDF_VERSION "\(.*\)"/\1/p' "$MOT/version.h" | head -1)"
TAILLES="1 2 7 42 1024 9999 10000000"
VERBEUX=0
GARDER=0

usage() {
	printf '%s\n\n' "Le testeur des fous · get_next_line"
	printf '  %-50s %s\n' "bash $NOM/run.sh gnl" "$(tt "tester ton get_next_line" "test your get_next_line")"
	printf '  %-50s %s\n' "bash $NOM/run.sh gnl --projet CHEMIN" "$(tt "tester le get_next_line de ce dossier" "test the get_next_line in this folder")"
	printf '  %-50s %s\n' "bash $NOM/run.sh gnl --tailles \"1 42\"" "$(tt "seulement ces BUFFER_SIZE" "only these BUFFER_SIZE values")"
	printf '  %-50s %s\n' "bash $NOM/run.sh gnl -v" "$(tt "tous les détails" "every detail")"
}

while [ $# -gt 0 ]; do
	case "$1" in
		-h|--help) usage; exit 0 ;;
		-v|--debug) VERBEUX=1 ;;
		--rendu) RENDU=1 ;;
		-k) GARDER=1 ;;
		--tailles) shift; TAILLES="${1:-$TAILLES}" ;;
		--projet|--dir) shift; PROJET="$(cd "${1:-.}" && pwd)" ;;
		--no-lore) SANS_LORE=1 ;;
		--fast|--menu) ;;
		*) tl "option inconnue : %s (voir --help)" "unknown option: %s (see --help)" "$1"; exit 2 ;;
	esac
	shift
done
[ -n "$PROJET" ] || PROJET="$(cd "$RACINE/.." && pwd)"

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
	R=$'\033[0m'; B=$'\033[1m'; D=$'\033[2m'; AC=$'\033[38;5;213m'
	P_OK=$'\033[30;48;5;78m'; P_KO=$'\033[30;48;5;203m'; P_CR=$'\033[97;48;5;125m'; P_WN=$'\033[30;48;5;221m'
	P_TM=$'\033[30;48;5;141m'; P_LK=$'\033[30;48;5;215m'; F_OK=$'\033[38;5;78m'; F_KO=$'\033[38;5;203m'; F_WN=$'\033[38;5;221m'
	if [ -n "${TDF_DALTONIEN:-}" ]; then
		P_OK=$'\033[30;48;5;75m'; P_KO=$'\033[30;48;5;208m'; F_OK=$'\033[38;5;75m'; F_KO=$'\033[38;5;208m'
	fi
else
	R=; B=; D=; AC=; P_OK=; P_KO=; P_CR=; P_WN=; P_TM=; P_LK=; F_OK=; F_KO=; F_WN=
fi

BUILD="$(mktemp -d "${TMPDIR:-/tmp}/tdf_gnl.XXXXXX")"
[ -n "$BUILD" ] && [ -d "$BUILD" ] || { echo "testeur des fous : impossible de créer un dossier temporaire" >&2; exit 1; }
trap '[ "$GARDER" = 1 ] || rm -rf "$BUILD"' EXIT
mkdir -p "$BUILD/fichiers"
N_OK=0
N_KO=0
N_INFO=0
ECHECS=()

pill() {
	case "$1" in
		OK) printf '%s %-6s %s' "$P_OK" OK "$R" ;;
		KO) printf '%s %-6s %s' "$P_KO" KO "$R" ;;
		CRASH) printf '%s %-6s %s' "$P_CR" CRASH "$R" ;;
		BOUCLE) printf '%s %-6s %s' "$P_TM" BOUCLE "$R" ;;
		FUITE) printf '%s %-6s %s' "$P_LK" FUITE "$R" ;;
		*) printf '%s %-6s %s' "$P_WN" "$1" "$R" ;;
	esac
}

GNL_RES="$HOME/.testeur_des_fous/derniere/gnl.res"
GNL_NORME="$HOME/.testeur_des_fous/derniere/norme_gnl.txt"
mkdir -p "$(dirname "$GNL_RES")" 2>/dev/null
rm -f "$GNL_NORME" 2>/dev/null
[ -s "$GNL_RES" ] && cp "$GNL_RES" "${GNL_RES%.res}.avant.res" 2>/dev/null
: > "$GNL_RES" 2>/dev/null || GNL_RES=/dev/null
gnl_res() {
	printf '%s\n' "$*" | tr -d '\r' | sed $'s/\x1b\\[[0-9;]*m//g' >> "$GNL_RES" 2>/dev/null
}
gnl_fin() {
	gnl_res "F	$N_OK	$N_KO	$N_INFO	$TAILLES	$PROJET"
}
trap 'gnl_fin; [ "$GARDER" = 1 ] || rm -rf "$BUILD"' EXIT

ligne() {
	local st="$1" titre="$2" detail="${3:-}"
	printf '  '
	pill "$st"
	printf '  %s\n' "$titre"
	[ -n "$detail" ] && printf '            %s%s%s\n' "$D" "$detail" "$R"
	gnl_res "L	$st	$(printf '%s' "$titre" | tr '\t\n' '  ')	$(printf '%s' "$detail" | tr '\t\n' '  ')"
	case "$st" in
		OK) N_OK=$((N_OK + 1)) ;;
		INFO|NOTE) N_INFO=$((N_INFO + 1)) ;;
		*) N_KO=$((N_KO + 1)); ECHECS+=("$titre|$st") ;;
	esac
}

section() {
	gnl_res "S	$1"
	printf '\n  %s%s%s %s' "$AC" "$B" "$1" "$D"
	printf '%.0s─' $(seq 1 $((56 - ${#1})))
	printf '%s\n' "$R"
}

printf '\n  %s╭──────────────────────────────────────────────────────────╮%s\n' "$AC" "$R"
printf '  %s│%s  %sLE TESTEUR DES FOUS%s · get_next_line · v%-17s%s│%s\n' "$AC" "$R" "$B" "$R" "$VERSION" "$AC" "$R"
printf '  %s╰──────────────────────────────────────────────────────────╯%s\n' "$AC" "$R"
printf '  %s%s %s%s\n' "$D" "$(tt "projet :" "project:")" "$PROJET" "$R"
tdf_journal "projet $PROJET · tailles $TAILLES"

section "$(tt "Rendu · ce que le sujet demande" "Submission · what the subject asks")"
MANQUE=0
for f in get_next_line.c get_next_line_utils.c get_next_line.h; do
	if [ -f "$PROJET/$f" ]; then
		ligne OK "$(printf "$(tt "%s à la racine" "%s at the root")" "$f")"
	else
		ligne KO "$(printf "$(tt "%s à la racine" "%s at the root")" "$f")" "$(tt "fichier introuvable : le sujet demande les trois fichiers à la racine du dépôt" "file not found: the subject wants the three files at the root of the repository")"
		MANQUE=1
	fi
done
if [ "$MANQUE" = 1 ]; then
	printf "$(tt "\n  %s%sIl manque des fichiers : les tests ne peuvent pas compiler.%s\n\n" "\n  %s%sFiles are missing: the tests cannot compile.%s\n\n")" "$F_KO" "$B" "$R"
	gnl_res "X	$(tt "Il manque des fichiers : les tests ne peuvent pas compiler." "Files are missing: the tests cannot compile.")"
	tdf_journal "fichiers manquants"
	exit 1
fi
if printf '#include "%s"\n_Static_assert(_Generic(&get_next_line, char *(*)(int): 1, default: 0), "proto");\n' "$PROJET/get_next_line.h" \
	| "$CC" -fsyntax-only -w -I "$PROJET" -x c - >/dev/null 2>&1; then
	ligne OK "$(tt "prototype de get_next_line dans get_next_line.h" "get_next_line prototype in get_next_line.h")"
else
	ligne KO "$(tt "prototype de get_next_line dans get_next_line.h" "get_next_line prototype in get_next_line.h")" "$(printf "$(tt "trouvé : %s · attendu : char *get_next_line(int fd);" "found: %s · expected: char *get_next_line(int fd);")" "$(grep -m1 'get_next_line[[:space:]]*(' "$PROJET/get_next_line.h" | tr -s '\t ' ' ' | sed 's/^ //')")"
fi
if tdf_inc_garde "$PROJET/get_next_line.h" && printf '#include "%s"\n#include "%s"\n' "$PROJET/get_next_line.h" "$PROJET/get_next_line.c" \
	| LC_ALL=C "$CC" -fsyntax-only -w -I "$PROJET" -x c - 2>&1 | grep -qE "conflicting types for '?get_next_line'?"; then
	ligne KO "$(tt "get_next_line.c : défini autrement que dans get_next_line.h" "get_next_line.c: defined differently than in get_next_line.h")" "$(grep -m1 -E '^[A-Za-z].*get_next_line[[:space:]]*\(' "$PROJET/get_next_line.c" | tr -s '\t ' ' ')"
fi
n_inc=0
while IFS=$'\t' read -r st f msg; do
	n_inc=$((n_inc + 1))
	if [ "$st" = ko ]; then ligne KO "$f : $msg"; else ligne NOTE "$f : $msg"; fi
done < <(tdf_inclusions "$PROJET" "$PROJET/get_next_line.c" "$PROJET/get_next_line_utils.c" "$PROJET/get_next_line.h" | tdf_inc_grouper)
[ "$n_inc" = 0 ] && ligne OK "$(tt "includes : get_next_line.c, get_next_line_utils.c et get_next_line.h trouvent leurs .h" "includes: get_next_line.c, get_next_line_utils.c and get_next_line.h find their .h")"

SRC=("$PROJET/get_next_line.c" "$PROJET/get_next_line_utils.c")
if "$CC" -Wall -Wextra -Werror -I "$PROJET" -c "${SRC[0]}" -o "$BUILD/a.o" 2> "$BUILD/sans_d.err" \
	&& "$CC" -Wall -Wextra -Werror -I "$PROJET" -c "${SRC[1]}" -o "$BUILD/b.o" 2>> "$BUILD/sans_d.err"; then
	ligne OK "$(tt "compile sans -D BUFFER_SIZE (cc -Wall -Wextra -Werror)" "compiles without -D BUFFER_SIZE (cc -Wall -Wextra -Werror)")"
else
	ligne KO "$(tt "compile sans -D BUFFER_SIZE (cc -Wall -Wextra -Werror)" "compiles without -D BUFFER_SIZE (cc -Wall -Wextra -Werror)")" "$(grep -m1 -E 'error' "$BUILD/sans_d.err" | sed "s#$PROJET/##")"
	printf "$(tt "\n  %s%sLe projet ne compile pas : corrige d'abord ça.%s\n\n" "\n  %s%sThe project does not compile: fix that first.%s\n\n")" "$F_KO" "$B" "$R"
	gnl_res "X	$(tt "Le projet ne compile pas : corrige d'abord ça." "The project does not compile: fix that first.")"
	exit 1
fi

if [ "$OS" = Darwin ]; then
	UND="$(nm -u "$BUILD/a.o" "$BUILD/b.o" 2>/dev/null | awk 'NF && $NF !~ /:$/ {print $NF}' | sed 's/^_//' | sort -u)"
	DEF="$(nm "$BUILD/a.o" "$BUILD/b.o" 2>/dev/null | awk 'NF == 3 {print $3}' | sed 's/^_//' | sort -u)"
else
	UND="$(nm -u "$BUILD/a.o" "$BUILD/b.o" 2>/dev/null | awk 'NF && $NF !~ /:$/ {print $NF}' | sort -u)"
	DEF="$(nm --defined-only "$BUILD/a.o" "$BUILD/b.o" 2>/dev/null | awk 'NF == 3 {print $3}' | sort -u)"
fi
INTERDIT=""
for s in $UND; do
	case "$s" in
		read|malloc|free|__stack_chk_fail|__stack_chk_guard|_GLOBAL_OFFSET_TABLE_|dyld_stub_binder) ;;
		*) echo "$DEF" | grep -qx "$s" || INTERDIT="$INTERDIT $s" ;;
	esac
done
if [ -z "$INTERDIT" ]; then
	ligne OK "$(tt "fonctions externes : seulement read, malloc et free" "external functions: only read, malloc and free")"
else
	case " $INTERDIT " in
		*" lseek "*) ligne KO "$(tt "fonctions externes : seulement read, malloc et free" "external functions: only read, malloc and free")" "interdit :$INTERDIT (lseek est interdit par le sujet)" ;;
		*) ligne KO "$(tt "fonctions externes : seulement read, malloc et free" "external functions: only read, malloc and free")" "interdit :$INTERDIT" ;;
	esac
fi
GLOB="$(nm "$BUILD/a.o" "$BUILD/b.o" 2>/dev/null | awk 'NF == 3 && $2 ~ /^[BDCGS]$/ {print $3}' | sort -u | tr '\n' ' ')"
if [ -z "$GLOB" ]; then
	ligne OK "$(tt "aucune variable globale (les static sont permises)" "no global variable (statics are allowed)")"
else
	ligne KO "$(tt "aucune variable globale (les static sont permises)" "no global variable (statics are allowed)")" "trouvé : $GLOB"
fi

NORM=""
norminette --version 2>/dev/null | grep -qi norminette && NORM="norminette"
[ -z "$NORM" ] && python3 -m norminette --version 2>/dev/null | grep -qi norminette && NORM="python3 -m norminette"
if [ -z "$NORM" ]; then
	ligne NOTE "$(tt "norminette introuvable : la Norme n'est pas vérifiée" "norminette not found: the Norm is not checked")" "python3 -m pip install --user norminette"
else
	nout="$(cd "$PROJET" && $NORM get_next_line.c get_next_line_utils.c get_next_line.h 2>&1 | sed $'s/\x1b\\[[0-9;]*m//g')"
	printf '%s\n' "$nout" > "$GNL_NORME" 2>/dev/null
	if echo "$nout" | grep -q 'Error'; then
		ligne KO "norminette" "$(echo "$nout" | grep -m2 -E 'Error' | tr '\t' ' ' | tr '\n' ' ' | cut -c1-120)"
	else
		ligne OK "norminette"
	fi
fi

RM="$PROJET/README.md"
if [ ! -f "$RM" ]; then
	ligne KO "$(tt "README.md à la racine" "README.md at the root")" "$(tt "le sujet (chapitre 5) le demande" "the subject (chapter 5) requires it")"
else
	pb=""
	head -1 "$RM" | grep -q "This activity has been created as part of the 42 curriculum by" || pb="1re ligne en italique imposée"
	head -1 "$RM" | grep -Eq '^[*_].*[*_][[:space:]]*$' || pb="${pb:+$pb, }1re ligne pas en italique"
	for t in Description Instructions Resources; do
		grep -qiE "^#+[[:space:]]*${t/Resources/Ress?ources}" "$RM" || pb="${pb:+$pb, }section $t absente"
	done
	if [ -z "$pb" ]; then
		ligne OK "$(tt "README.md : 1re ligne, Description, Instructions, Resources" "README.md: 1st line, Description, Instructions, Resources")"
	else
		ligne KO "$(tt "README.md : 1re ligne, Description, Instructions, Resources" "README.md: 1st line, Description, Instructions, Resources")" "$pb"
	fi
	grep -qiE 'algorithm|algorithme' "$RM" || ligne NOTE "$(tt "README.md : explication de l'algorithme introuvable" "README.md: explanation of the algorithm not found")" "$(tt "exigée par le sujet ; le testeur ne juge pas le fond" "required by the subject; the tester does not judge the content")"
fi
PARAS="$(tdf_parasites gnl "$PROJET")"
if [ -z "$PARAS" ]; then
	ligne OK "$(tt "aucun fichier parasite dans le rendu" "no garbage file in the submission")"
else
	while IFS=$'\t' read -r f m; do
		ligne KO "$(printf "$(tt "fichier parasite : %s (erreur moulinette)" "garbage file: %s (moulinette error)")" "$f")" "$(printf "$(tt "%s · à retirer : git rm %s" "%s · to remove: git rm %s")" "$m" "$f")"
	done <<< "$PARAS"
fi
while IFS=$'\t' read -r f m; do
	[ -n "$f" ] || continue
	ligne NOTE "$(printf "$(tt "hors git : %s" "outside git: %s")" "$f")" "$m"
done <<< "$(tdf_non_suivis "$PROJET")"

if [ "${RENDU:-0}" = 1 ]; then
	printf '\n'
	if [ "$N_KO" = 0 ]; then
		printf "$(tt "  %sRendu propre%s\n\n" "  %sClean submission%s\n\n")" "$F_OK$B" "$R"
	else
		printf "$(tt "  %s%d contrôle(s) de rendu en échec%s\n\n" "  %s%d submission check(s) failing%s\n\n")" "$F_KO$B" "$N_KO" "$R"
	fi
	[ "$N_KO" = 0 ]
	exit
fi

SAN=""
probe='int main(void){return 0;}'
if echo "$probe" | "$CC" -x c - -fsanitize=address,undefined -o "$BUILD/probe" 2>/dev/null && "$BUILD/probe" 2>/dev/null; then
	SAN="-fsanitize=address,undefined -fno-omit-frame-pointer"
fi
WRAP=""
WFLAGS=""
if [ "$OS" != Darwin ]; then
	WRAP="-DTDF_WRAP"
	WFLAGS="-Wl,--wrap=malloc,--wrap=free,--wrap=read"
fi
[ -n "$SAN" ] || tdf_journal "sanitizers indisponibles : fuites non vérifiées"

LISTE=()
for t in $TAILLES; do LISTE+=("$t"); done
LISTE+=("sans")
tdf_ch_debut "compilation" $(( ${#LISTE[@]} ))
pids=()
for t in "${LISTE[@]}"; do
	(
		if [ "$t" = sans ]; then dflag=""; else dflag="-D BUFFER_SIZE=$t"; fi
		"$CC" -Wall -Wextra -Werror -g $SAN $dflag -I "$PROJET" -c "${SRC[0]}" -o "$BUILD/a_$t.o" 2> "$BUILD/err_$t" &&
		"$CC" -Wall -Wextra -Werror -g $SAN $dflag -I "$PROJET" -c "${SRC[1]}" -o "$BUILD/b_$t.o" 2>> "$BUILD/err_$t" &&
		"$CC" -w -g $SAN $dflag $WRAP "$ICI/src/tdf_gnl.c" "$BUILD/a_$t.o" "$BUILD/b_$t.o" $WFLAGS -o "$BUILD/t_$t" 2>> "$BUILD/err_$t"
	) &
	pids+=($!)
done
n=0
for p in "${pids[@]}"; do
	wait "$p"
	n=$((n + 1))
	tdf_ch_pas "BUFFER_SIZE $n/${#LISTE[@]}"
done
tdf_ch_fin

mkdir -p "$BUILD/san"
export TDF_SANLOG="$BUILD/san/log"
export ASAN_OPTIONS="detect_leaks=1:exitcode=77:abort_on_error=0:allocator_may_return_null=1:log_path=$TDF_SANLOG"
export LSAN_OPTIONS="exitcode=23:log_path=$TDF_SANLOG"
export UBSAN_OPTIONS="halt_on_error=1:exitcode=77:print_stacktrace=1:log_path=$TDF_SANLOG"
: > "$BUILD/res.tsv"
tdf_ch_debut "tests" "${#LISTE[@]}"
JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
case "$JOBS" in ''|*[!0-9]*) JOBS=2 ;; esac
[ "$JOBS" -gt 2 ] && JOBS=$((JOBS - 1))
CATS="base taille fin fd lecture malloc info"
pids=()
rm -f "$BUILD"/res_*.tsv
for t in "${LISTE[@]}"; do
	if [ ! -x "$BUILD/t_$t" ]; then
		printf 'C\t%s\t%s\n' "$t" "$(grep -m1 -E 'error' "$BUILD/err_$t" | sed "s#$PROJET/##" | tr '\t' ' ')" > "$BUILD/res_$t.tsv"
		continue
	fi
	for c in $CATS; do
		while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do sleep 0.05; done
		rm -rf "$BUILD/fichiers_${t}_$c"
		mkdir -p "$BUILD/fichiers_${t}_$c"
		( "$BUILD/t_$t" "$BUILD/fichiers_${t}_$c" "$c" 2>/dev/null | sed "s/^/$t	/" > "$BUILD/res_${t}_$c.tsv" ) &
		pids+=("$t $!")
	done
done
for t in "${LISTE[@]}"; do
	for e in ${pids[@]+"${pids[@]}"}; do
		case "$e" in "$t "*) wait "${e#* }" ;; esac
	done
	if [ -f "$BUILD/res_$t.tsv" ]; then
		cat "$BUILD/res_$t.tsv" >> "$BUILD/res.tsv"
	else
		for c in $CATS; do cat "$BUILD/res_${t}_$c.tsv" >> "$BUILD/res.tsv" 2>/dev/null; done
	fi
	tdf_ch_pas "BUFFER_SIZE=$t"
done
tdf_ch_fin

nocomp="$(awk -F'\t' '$1 == "C" {print $2}' "$BUILD/res.tsv" | tr '\n' ' ')"
ANNEAUX=""
if [ -n "$nocomp" ]; then
	section "$(tt "Compilation avec -D BUFFER_SIZE" "Compiling with -D BUFFER_SIZE")"
	awk -F'\t' '$1 == "C"' "$BUILD/res.tsv" | while IFS=$'\t' read -r _ t msg; do
		printf '  '; pill KO; printf "$(tt "  BUFFER_SIZE=%s ne compile pas\n            %s%s%s\n" "  BUFFER_SIZE=%s does not compile\n            %s%s%s\n")" "$t" "$D" "$msg" "$R"
	done
	N_KO=$((N_KO + 1))
	ECHECS+=("compilation avec -D BUFFER_SIZE|KO")
fi

for cat in base taille fin fd lecture malloc info; do
	case "$cat" in
		base) titre="$(tt "Lecture de base" "Basic reading")" ;;
		taille) titre="$(tt "Tailles de lignes et de fichiers" "Line and file sizes")" ;;
		fin) titre="$(tt "Fin de fichier" "End of file")" ;;
		fd) titre="Descripteurs : stdin, tube, erreurs" ;;
		lecture) titre="$(tt "Lecture : read en échec, lire le moins possible" "Reading: failing read, read as little as possible")" ;;
		malloc) titre="$(tt "malloc qui échoue" "failing malloc")" ;;
		info) titre="$(tt "Pour info (hors sujet v1.3)" "For info (outside subject v1.3)")" ;;
	esac
	noms="$(awk -F'\t' -v c="$cat" '$2 == "T" && $3 == c {print $4}' "$BUILD/res.tsv" | awk '!vu[$0]++')"
	[ -n "$noms" ] || continue
	section "$titre"
	while IFS= read -r nom; do
		[ -n "$nom" ] || continue
		pire="OK"
		tailles_ko=""
		msg=""
		while IFS=$'\t' read -r t st m; do
			[ "$st" = OK ] && continue
			tailles_ko="${tailles_ko:+$tailles_ko, }$t"
			[ -z "$msg" ] && msg="$m"
			case "$pire:$st" in
				OK:*|INFO:*) pire="$st" ;;
				KO:CRASH|KO:BOUCLE|KO:FUITE) pire="$st" ;;
			esac
		done < <(awk -F'\t' -v c="$cat" -v n="$nom" '$2 == "T" && $3 == c && $4 == n {print $1 "\t" $5 "\t" $6}' "$BUILD/res.tsv")
		if [ "$pire" = OK ]; then
			ligne OK "$nom"
			[ "$cat" = info ] || ANNEAUX="${ANNEAUX}O"
		elif [ "$tailles_ko" = 10000000 ] && [ "$pire" != INFO ]; then
			ligne NOTE "$nom" "$(tt "échoue seulement avec BUFFER_SIZE=10000000 (pile dépassée ?) · on ne sait pas si la moulinette teste une taille aussi grande · pour être tranquille, alloue le tampon avec malloc plutôt que sur la pile" "fails only with BUFFER_SIZE=10000000 (stack overflow?) · we do not know whether the moulinette tests such a big size · to be safe, allocate the buffer with malloc rather than on the stack") · $msg"
			[ "$cat" = info ] || ANNEAUX="${ANNEAUX}O"
		elif [ "$cat" = info ]; then
			ligne NOTE "$nom" "$(tt "hors sujet v1.3 : ne compte pas dans le résultat" "outside subject v1.3: does not count in the result") · BUFFER_SIZE en échec : $tailles_ko · $msg"
		elif [ "$pire" = INFO ]; then
			ligne INFO "$nom" "$msg"
		else
			ligne "$pire" "$nom" "BUFFER_SIZE en échec : $tailles_ko · $msg"
			[ "$cat" = info ] || ANNEAUX="${ANNEAUX}K"
		fi
	done <<< "$noms"
done

section "$(tt "BUFFER_SIZE=0 et négatif : renvoyer NULL" "BUFFER_SIZE=0 and negative: return NULL")"
printf '%s\n' '#include <fcntl.h>' '#include <stdio.h>' '#include <stdlib.h>' 'char *get_next_line(int fd);' \
	'int main(int c, char **v) { int fd = open(v[1], O_RDONLY); char *l = get_next_line(fd); (void)c; puts(l ? "PASNULL" : "NULL"); free(l); return (0); }' > "$BUILD/nul.c"
printf 'une ligne\nune autre\n' > "$BUILD/nul.txt"
for t in 0 -1; do
	if "$CC" -w -g $SAN -D BUFFER_SIZE="$t" -I "$PROJET" "$BUILD/nul.c" "${SRC[@]}" -o "$BUILD/z" 2>/dev/null; then
		out="$(timeout 5 "$BUILD/z" "$BUILD/nul.txt" 2>/dev/null)"
		if [ "$out" = NULL ]; then
			ligne OK "$(printf "$(tt "BUFFER_SIZE=%s : renvoie NULL" "BUFFER_SIZE=%s: returns NULL")" "$t")"
		elif [ "$out" = PASNULL ]; then
			ligne KO "$(printf "$(tt "BUFFER_SIZE=%s : ne renvoie pas NULL" "BUFFER_SIZE=%s: does not return NULL")" "$t")" "$(tt "selon des étudiants, la moulinette teste ce cas et attend NULL : teste BUFFER_SIZE <= 0 au début de get_next_line" "according to students, the moulinette tests this case and expects NULL: check BUFFER_SIZE <= 0 at the start of get_next_line")"
		else
			ligne KO "$(printf "$(tt "BUFFER_SIZE=%s : plantage ou boucle" "BUFFER_SIZE=%s: crash or loop")" "$t")" "$(tt "selon des étudiants, la moulinette teste ce cas et attend NULL, sans plantage" "according to students, the moulinette tests this case and expects NULL, with no crash")"
		fi
	else
		ligne KO "$(printf "$(tt "BUFFER_SIZE=%s : ne compile pas" "BUFFER_SIZE=%s: does not compile")" "$t")" "$(tt "le code doit compiler et renvoyer NULL quand BUFFER_SIZE vaut 0 ou moins" "the code must compile and return NULL when BUFFER_SIZE is 0 or less")"
	fi
done
[ -n "$SAN" ] || printf "$(tt "\n  %s! AddressSanitizer indisponible ici : fuites et erreurs mémoire non vérifiées (valgrind conseillé).%s\n" "\n  %s! AddressSanitizer unavailable here: leaks and memory errors not checked (valgrind recommended).%s\n")" "$F_WN" "$R"

printf '\n  %s' "$D"; printf '%.0s─' $(seq 1 58); printf '%s\n\n' "$R"
printf '  %s%d OK%s' "$F_OK$B" "$N_OK" "$R"
[ "$N_KO" -gt 0 ] && printf "$(tt "   %s%d en échec%s" "   %s%d failing%s")" "$F_KO$B" "$N_KO" "$R"
[ "$N_INFO" -gt 0 ] && printf "$(tt "   %s%d pour info%s" "   %s%d for info%s")" "$F_WN" "$N_INFO" "$R"
printf "$(tt "   %s(BUFFER_SIZE testés : %s, et sans -D)%s\n" "   %s(BUFFER_SIZE tested: %s, and without -D)%s\n")" "$D" "$TAILLES" "$R"
if [ "$N_KO" = 0 ]; then
	printf "$(tt "\n  %s%sTout est propre.%s\n\n" "\n  %s%sEverything is clean.%s\n\n")" "$F_OK" "$B" "$R"
else
	printf "$(tt "\n  %s%sCorrige les rouges d'abord.%s %s-v pour tout le détail.%s\n\n" "\n  %s%sFix the red ones first.%s %s-v for every detail.%s\n\n")" "$F_KO" "$B" "$R" "$D" "$R"
fi

STATS="$HOME/.testeur_des_fous/stats.txt"
if [ -z "${TDF_SANS_STATS:-}" ] && mkdir -p "$HOME/.testeur_des_fous" 2>/dev/null; then
	now="$(date +%s)"
	for e in ${ECHECS[@]+"${ECHECS[@]}"}; do
		nom="${e%%|*}"
		printf 'K %s gnl %s %s\n' "$now" "$(printf '%s' "$nom" | tr ' \t' '__' | cut -c1-39)" "${e##*|}" >> "$STATS"
	done
	printf 'R %s gnl %d %d\n' "$now" "$N_OK" $((N_OK + N_KO)) >> "$STATS"
	chmod 600 "$STATS" 2>/dev/null
fi
tdf_journal "résultat : $N_OK OK, $N_KO en échec, $N_INFO pour info"
[ -n "${TDF_JOURNAL:-}" ] && cp "$BUILD/res.tsv" "$(dirname "$TDF_JOURNAL")/gnl_resultats.tsv" 2>/dev/null

[ -n "$ANNEAUX" ] && [ -z "${TDF_SANS_STATS:-}" ] && printf '%s\n' "$ANNEAUX" > "$HOME/.testeur_des_fous/puits.txt" 2>/dev/null
VU_PUITS=0
if [ -t 0 ] && [ -t 1 ] && [ "${TDF_INTERFACE:-graphique}" != texte ] && [ "${SANS_LORE:-0}" = 0 ] && [ -n "$ANNEAUX" ]; then
	if tdf_scene_bin "$MOT"; then
		printf "$(tt "  %s[ Entrée : descendre dans le Puits ]%s " "  %s[ Enter: go down into the Well ]%s ")" "$D" "$R"
		read -r _
		"$TDF_SCENE" "$ICI" puits "$ANNEAUX" && VU_PUITS=1
	fi
fi
if [ "$VU_PUITS" = 0 ] && [ -n "${TDF_RETOUR:-}" ] && [ -t 0 ] && [ -t 1 ]; then
	printf "$(tt "  %s[ Entrée pour revenir au menu ]%s " "  %s[ Enter to go back to the menu ]%s ")" "$D" "$R"
	read -r _
fi
[ "$N_KO" = 0 ]
