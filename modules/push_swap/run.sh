#!/usr/bin/env bash
set -u

ICI="$(cd "$(dirname "$0")" && pwd)"
export TDF_RACINE="${TDF_RACINE:-$(cd "$ICI/../.." && pwd)}"
RACINE="$(cd "$ICI/../.." && pwd)"
MOT="$RACINE/moteur"
TDF_JOURNAL_MOD="push_swap"
. "$MOT/chargement.sh"
. "$MOT/langue.sh"
. "$MOT/conformite.sh"
CC="${CC:-cc}"
OS="$(uname -s 2>/dev/null)"
PROJET="${TDF_PROJET:-}"
NOM="${TDF_NOM:-testeur_des_fous}"
VERSION="$(sed -n 's/^# *define TDF_VERSION "\(.*\)"/\1/p' "$MOT/version.h" | head -1)"
VERBEUX=0
GARDER=0
N100=100
N500=50

usage() {
	printf '%s\n\n' "Le testeur des fous · push_swap"
	printf '  %-50s %s\n' "bash $NOM/run.sh push_swap" "$(tt "tester ton push_swap" "test your push_swap")"
	printf '  %-50s %s\n' "bash $NOM/run.sh push_swap --projet CHEMIN" "$(tt "tester le push_swap de ce dossier" "test the push_swap in this folder")"
	printf '  %-50s %s\n' "bash $NOM/run.sh push_swap -v" "$(tt "tous les détails" "every detail")"
}

while [ $# -gt 0 ]; do
	case "$1" in
		-h|--help) usage; exit 0 ;;
		-v|--debug) VERBEUX=1 ;;
		--rendu) RENDU=1 ;;
		-k) GARDER=1 ;;
		--projet|--dir) shift; PROJET="$(cd "${1:-.}" && pwd)" ;;
		--no-lore|--fast|--menu) ;;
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

BUILD="$(mktemp -d "${TMPDIR:-/tmp}/tdf_ps.XXXXXX")"
[ -n "$BUILD" ] && [ -d "$BUILD" ] || { echo "testeur des fous : impossible de créer un dossier temporaire" >&2; exit 1; }
trap '[ "$GARDER" = 1 ] || rm -rf "$BUILD"' EXIT
N_OK=0
N_KO=0
N_INFO=0
ECHECS=()
T_DEBUT="$(date +%s)"
ps_stats() {
	local e now st="$HOME/.testeur_des_fous/stats.txt"
	[ -z "${TDF_SANS_STATS:-}" ] || return 0
	[ $((N_OK + N_KO)) -gt 0 ] || return 0
	mkdir -p "$HOME/.testeur_des_fous" 2>/dev/null || return 0
	now="$T_DEBUT"
	for e in ${ECHECS[@]+"${ECHECS[@]}"}; do
		printf 'K %s push_swap %s %s\n' "$now" "$(printf '%s' "${e%|*}" | sed $'s/\x1b\\[[0-9;]*m//g' | tr ' \t' '__' | cut -c1-39)" "${e##*|}" >> "$st"
	done
	printf 'R %s push_swap %d %d\n' "$now" "$N_OK" $((N_OK + N_KO)) >> "$st"
	printf 'D %s push_swap %d\n' "$now" $(( $(date +%s) - now )) >> "$st"
	chmod 600 "$st" 2>/dev/null
}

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

DER="$HOME/.testeur_des_fous/derniere"
PS_RES="$DER/push_swap.res"
PS_NORME="$DER/norme_push_swap.txt"
REJ="$DER/push_swap"
mkdir -p "$DER" 2>/dev/null
rm -f "$PS_NORME" 2>/dev/null
rm -rf "$REJ" 2>/dev/null
mkdir -p "$REJ" 2>/dev/null
[ -s "$PS_RES" ] && cp "$PS_RES" "${PS_RES%.res}.avant.res" 2>/dev/null
: > "$PS_RES" 2>/dev/null || PS_RES=/dev/null
ps_res() {
	printf '%s\n' "$*" | tr -d '\r' | sed $'s/\x1b\\[[0-9;]*m//g' >> "$PS_RES" 2>/dev/null
}
ps_fin() {
	ps_res "F	$N_OK	$N_KO	$N_INFO	$PROJET"
}
trap 'ps_fin; jobs -p | xargs kill 2>/dev/null; [ "$GARDER" = 1 ] || rm -rf "$BUILD"' EXIT
N_REJ=0

ligne() {
	local st="$1" titre="$2" detail="${3:-}" rej="${4:-}"
	printf '  '
	pill "$st"
	printf '  %s\n' "$titre"
	[ -n "$detail" ] && printf '            %s%s%s\n' "$D" "$detail" "$R"
	ps_res "L	$st	$(printf '%s' "$titre" | tr '\t\n' '  ')	$(printf '%s' "$detail" | tr '\t\n' '  ')	$rej"
	case "$st" in
		OK) N_OK=$((N_OK + 1)) ;;
		INFO|NOTE) N_INFO=$((N_INFO + 1)) ;;
		*) N_KO=$((N_KO + 1)); ECHECS+=("$titre|$st") ;;
	esac
}

section() {
	ps_res "S	$1"
	printf '\n  %s%s%s %s' "$AC" "$B" "$1" "$D"
	printf '%.0s─' $(seq 1 $((56 - ${#1})))
	printf '%s\n' "$R"
}

fatal() {
	printf '\n  %s%s%s%s\n\n' "$F_KO" "$B" "$1" "$R"
	ps_res "X	$1"
	tdf_journal "arrêt : $1"
	ps_stats
	exit 1
}

printf '\n  %s╭──────────────────────────────────────────────────────────╮%s\n' "$AC" "$R"
printf '  %s│%s  %sLE TESTEUR DES FOUS%s · push_swap %s · v%-16s%s│%s\n' "$AC" "$R" "$B" "$R" "$(tt "BÊTA" "BETA")" "$VERSION" "$AC" "$R"
printf '  %s╰──────────────────────────────────────────────────────────╯%s\n' "$AC" "$R"
printf '  %s%s %s%s\n' "$D" "$(tt "projet :" "project:")" "$PROJET" "$R"
tdf_journal "projet $PROJET"

section "$(tt "Rendu · ce que le sujet demande" "Submission · what the subject asks")"
MK="$PROJET/Makefile"
[ -f "$MK" ] || { ligne KO "$(tt "Makefile à la racine" "Makefile at the root")" "$(tt "fichier introuvable" "file not found")"; fatal "$(tt "Pas de Makefile : rien à compiler." "No Makefile: nothing to build.")"; }
manque=""
for r in all clean fclean re; do
	grep -Eq "^$r[[:space:]]*:" "$MK" || manque="$manque $r"
done
grep -Eq '^\$\(NAME\)[[:space:]]*:|^\$\{NAME\}[[:space:]]*:|^push_swap[[:space:]]*:' "$MK" || manque="$manque \$(NAME)"
grep -Eq '^NAME[[:space:]]*[:?+]?=[[:space:]]*push_swap[[:space:]]*$' "$MK" || manque="$manque NAME=push_swap"
if [ -z "$manque" ]; then
	ligne OK "$(tt "Makefile : NAME, all, clean, fclean, re" "Makefile: NAME, all, clean, fclean, re")"
else
	ligne KO "$(tt "Makefile : NAME, all, clean, fclean, re" "Makefile: NAME, all, clean, fclean, re")" "$(tt "introuvable :" "not found:")$manque"
fi
fl=""
for f in -Wall -Wextra -Werror; do grep -q -- "$f" "$MK" || fl="$fl $f"; done
if [ -z "$fl" ]; then
	ligne OK "$(tt "Makefile : -Wall -Wextra -Werror" "Makefile: -Wall -Wextra -Werror")"
else
	ligne KO "$(tt "Makefile : -Wall -Wextra -Werror" "Makefile: -Wall -Wextra -Werror")" "$(tt "absent :" "missing:")$fl"
fi
grep -Eq '^CC[[:space:]]*[:?]?=[[:space:]]*(gcc|clang)' "$MK" && ligne NOTE "$(tt "Makefile : le sujet demande cc" "Makefile: the subject asks for cc")" "$(grep -m1 -E '^CC[[:space:]]*[:?]?=' "$MK")"

NORM=""
norminette --version 2>/dev/null | grep -qi norminette && NORM="norminette"
[ -z "$NORM" ] && python3 -m norminette --version 2>/dev/null | grep -qi norminette && NORM="python3 -m norminette"
if [ -z "$NORM" ]; then
	ligne NOTE "$(tt "norminette introuvable : la Norme n'est pas vérifiée" "norminette not found: the Norm is not checked")" "python3 -m pip install --user norminette"
else
	nout="$(cd "$PROJET" && find . -type f \( -name '*.c' -o -name '*.h' \) -not -path './.git/*' -not -path '*/testeur_des_fous*' -not -path "./$(basename "$RACINE")/*" | sed 's#^\./##' | sort | tr '\n' '\0' | xargs -0 $NORM 2>&1 | sed $'s/\x1b\\[[0-9;]*m//g')"
	printf '%s\n' "$nout" > "$PS_NORME" 2>/dev/null
	if echo "$nout" | grep -q 'Error'; then
		ligne KO "norminette" "$(echo "$nout" | grep -m2 -E 'Error' | tr '\t' ' ' | tr '\n' ' ' | cut -c1-120)"
	else
		ligne OK "norminette"
	fi
fi

RM="$PROJET/README.md"
if [ ! -f "$RM" ]; then
	ligne KO "$(tt "README.md à la racine" "README.md at the root")" "$(tt "le sujet (chapitre 7) le demande" "the subject (chapter 7) requires it")"
else
	pb=""
	head -1 "$RM" | grep -q "This activity has been created as part of the 42 curriculum by" || pb="$(tt "1re ligne imposée" "imposed 1st line")"
	head -1 "$RM" | grep -Eq '^[*_].*[*_][[:space:]]*$' || pb="${pb:+$pb, }$(tt "1re ligne pas en italique" "1st line not in italics")"
	for t in Description Instructions Resources; do
		grep -qiE "^#+[[:space:]]*${t/Resources/Ress?ources}" "$RM" || pb="${pb:+$pb, }$(printf "$(tt "section %s absente" "section %s missing")" "$t")"
	done
	if [ -z "$pb" ]; then
		ligne OK "$(tt "README.md : 1re ligne, Description, Instructions, Resources" "README.md: 1st line, Description, Instructions, Resources")"
	else
		ligne KO "$(tt "README.md : 1re ligne, Description, Instructions, Resources" "README.md: 1st line, Description, Instructions, Resources")" "$pb"
	fi
	grep -qiE 'algorithm|algorithme|complexit|O\(n' "$RM" || ligne NOTE "$(tt "README.md : explication des algorithmes introuvable" "README.md: explanation of the algorithms not found")" "$(tt "le sujet veut les algorithmes, les seuils du mode adaptatif et leur complexité ; le testeur ne juge pas le fond" "the subject wants the algorithms, the adaptive thresholds and their complexity; the tester does not judge the content")"
	grep -qiE '(^|[^a-z])(ai|ia)([^a-z]|$)|chatgpt|claude|copilot|intelligence artificielle|artificial intelligence|llm' "$RM" || ligne NOTE "$(tt "README.md : usage de l'IA introuvable" "README.md: use of AI not found")" "$(tt "la section Resources doit dire comment l'IA a été utilisée, et pour quelles parties" "the Resources section must say how AI was used, and for which parts")"
	logins="$(head -1 "$RM" | sed -n 's/.* by \(.*\)/\1/p' | tr -d '*_.' | tr ',&' '\n\n' | sed 's/ and /\n/g' | awk 'NF' | wc -l | tr -d ' ')"
	[ "${logins:-0}" -ge 2 ] || ligne NOTE "$(tt "README.md : un seul login sur la 1re ligne" "README.md: only one login on the 1st line")" "$(tt "push_swap se fait à deux : les deux logins et la part de chacun doivent apparaître" "push_swap is a pair project: both logins and each one's share must appear")"
fi
PARAS="$(tdf_parasites push_swap "$PROJET")"
if [ -z "$PARAS" ]; then
	ligne OK "$(tt "aucun fichier parasite dans le rendu" "no garbage file in the submission")"
else
	while IFS=$'\t' read -r f m; do
		ligne KO "$(printf "$(tt "fichier parasite : %s" "garbage file: %s")" "$f")" "$(printf "$(tt "%s · à retirer : git rm %s" "%s · to remove: git rm %s")" "$m" "$f")"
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

section "$(tt "Compilation" "Build")"
TPS="$BUILD/tdf_ps"
"$CC" -O2 -w "$ICI/src/tdf_ps.c" -o "$TPS" 2> "$BUILD/tps.err" || fatal "$(tt "Le testeur n'a pas pu compiler son vérificateur :" "The tester could not build its checker:") $(head -1 "$BUILD/tps.err")"
P="$BUILD/p"
mkdir -p "$P"
TDF_DIR="$(basename "$RACINE")"
(cd "$PROJET" && tar cf - --exclude=./.git --exclude="./$TDF_DIR" . 2>/dev/null) | (cd "$P" && tar xf - 2>/dev/null)
rm -f "$P/push_swap"
tdf_ch_debut "make" 1
( cd "$P" && make ) > "$BUILD/make1.txt" 2>&1 < /dev/null
mk=$?
tdf_ch_fin
if [ "$mk" != 0 ] || [ ! -x "$P/push_swap" ]; then
	ligne KO "$(tt "make construit push_swap" "make builds push_swap")" "$(grep -m1 -iE 'error|erreur|\*\*\*' "$BUILD/make1.txt" | sed "s#$P/##" | cut -c1-160)"
	fatal "$(tt "Le projet ne compile pas : corrige d'abord ça." "The project does not compile: fix that first.")"
fi
ligne OK "$(tt "make construit push_swap" "make builds push_swap")"
BIN="$BUILD/push_swap"
cp "$P/push_swap" "$BIN"
touch "$BUILD/repere"
(
	sleep 1
	cd "$P" && make > "$BUILD/make2.txt" 2>&1 < /dev/null
	if [ "$P/push_swap" -nt "$BUILD/repere" ] || grep -Eq '(^|[[:space:]/])(cc|gcc|clang|ar)[[:space:]]' "$BUILD/make2.txt"; then
		echo relink > "$BUILD/relink"
	else
		echo ok > "$BUILD/relink"
	fi
) &
RELINK_PID=$!

if [ "$OS" = Darwin ]; then
	UND="$(nm -u "$BIN" 2>/dev/null | awk 'NF {print $NF}' | sed 's/^_//' | sort -u)"
else
	UND="$(nm -u "$BIN" 2>/dev/null | awk 'NF {print $NF}' | sed 's/@.*//' | sort -u)"
fi
INTERDIT=""
COMPIL=""
for s in $UND; do
	case "$s" in
		read|write|malloc|free|exit|__libc_start_main|__cxa_finalize|__gmon_start__|_ITM_*|__stack_chk_fail|__stack_chk_guard|_GLOBAL_OFFSET_TABLE_|dyld_stub_binder|__libc_csu_*|_Jv_RegisterClasses|_exit|__cxa_atexit|__dso_handle) ;;
		memset|memcpy|memmove|__memset_chk|__memcpy_chk|__memmove_chk) COMPIL="$COMPIL $s" ;;
		*) INTERDIT="$INTERDIT $s" ;;
	esac
done
if [ -z "$INTERDIT" ]; then
	ligne OK "$(tt "fonctions externes : read, write, malloc, free, exit" "external functions: read, write, malloc, free, exit")"
else
	ligne KO "$(tt "fonctions externes : read, write, malloc, free, exit" "external functions: read, write, malloc, free, exit")" "$(tt "interdit :" "forbidden:")$INTERDIT"
fi
[ -n "$COMPIL" ] && ligne NOTE "$(printf "$(tt "appel à%s" "call to%s")" "$COMPIL")" "$(tt "souvent ajouté par le compilateur (grand tableau mis à zéro, copie de structure) : vérifie que ce n'est pas un appel écrit à la main" "often added by the compiler (big array set to zero, struct copy): check it is not a call written by hand")"
OBJS="$(find "$P" -name '*.o' -not -path '*/libft/*' 2>/dev/null)"
if [ -z "$OBJS" ]; then
	ligne NOTE "$(tt "variables globales : aucun .o trouvé, non vérifié" "global variables: no .o found, not checked")"
else
	GLOB="$(echo "$OBJS" | tr '\n' '\0' | xargs -0 nm 2>/dev/null | awk 'NF == 3 && $2 ~ /^[BDCGS]$/ {print $3}' | sed 's/^_//' | sort -u | tr '\n' ' ')"
	STAT="$(echo "$OBJS" | tr '\n' '\0' | xargs -0 nm 2>/dev/null | awk 'NF == 3 && $2 ~ /^[bds]$/ && $3 !~ /\./ {print $3}' | sed 's/^_//' | sort -u | tr '\n' ' ')"
	if [ -z "$GLOB" ]; then
		ligne OK "$(tt "aucune variable globale" "no global variable")"
	else
		ligne KO "$(tt "aucune variable globale" "no global variable")" "$(tt "trouvé :" "found:") $GLOB"
	fi
	[ -n "$STAT" ] && ligne NOTE "$(printf "$(tt "variable static hors des fonctions : %s" "static variable outside functions: %s")" "$STAT")" "$(tt "le sujet interdit les variables globales : une static de fichier en est une pour beaucoup de correcteurs, sauf si elle est const" "the subject forbids global variables: a file static is one for many evaluators, unless it is const")"
fi
if [ -d "$PROJET/libft" ]; then
	grep -qE 'libft' "$MK" && ligne OK "$(tt "libft/ compilée par le Makefile" "libft/ built by the Makefile")" || ligne KO "$(tt "libft/ compilée par le Makefile" "libft/ built by the Makefile")" "$(tt "le sujet veut que le Makefile compile la libft avec son propre Makefile" "the subject wants the Makefile to build the libft with its own Makefile")"
fi

JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
case "$JOBS" in ''|*[!0-9]*) JOBS=2 ;; esac
[ "$JOBS" -gt 2 ] && JOBS=$((JOBS - 1))
GRAINE="$(( $(date +%s) % 100000 * 1000 ))"
attendre_place() {
	while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do sleep 0.05; done
}
serie() {
	local nom="$1" delai="$2" n="$3" k="$4" s="$5" morceau i
	shift 5
	morceau=$(( (k + JOBS - 1) / JOBS ))
	[ "$morceau" -lt 1 ] && morceau=1
	i=0
	while [ "$i" -lt "$k" ]; do
		[ $((k - i)) -lt "$morceau" ] && morceau=$((k - i))
		attendre_place
		TDF_PS_STOP="$BUILD/stop_$nom" "$TPS" serie "$delai" "$n" "$morceau" $((s + i)) "$BIN" "$@" > "$BUILD/s_${nom}_$i.tsv" 2>/dev/null &
		i=$((i + morceau))
	done
}
TAILLES="1 2 6 7 8 10 12 16 20 30 50"
lancer_tout() {
	serie g100 8000 100 "$N100" "$GRAINE"
	serie g500 10000 500 "$N500" $((GRAINE + 500))
	for f in simple medium complex adaptive; do
		serie "f5_$f" 5000 5 10 $((GRAINE + 900)) "--$f"
		serie "f100_$f" 8000 100 3 $((GRAINE + 950)) "--$f"
		serie "f500_$f" 10000 500 1 $((GRAINE + 990)) "--$f"
	done
	for t in $TAILLES; do
		for f in defaut simple medium complex adaptive; do
			o="--$f"
			[ "$f" = defaut ] && o=""
			serie "t${t}_$f" 5000 "$t" 3 $((GRAINE + 700 + t)) $o
		done
	done
	attendre_place
	"$TPS" perms 5000 3 "$BIN" > "$BUILD/perm3.tsv" 2>/dev/null &
	attendre_place
	"$TPS" perms 5000 4 "$BIN" > "$BUILD/perm4.tsv" 2>/dev/null &
	attendre_place
	"$TPS" perms 5000 5 "$BIN" > "$BUILD/perm5.tsv" 2>/dev/null &
}
lancer_tout

VG=""
valgrind --version >/dev/null 2>&1 && VG=valgrind

essai_lire() {
	local k v w
	R_etat=""; R_signal=0; R_code=0; R_ms=0; R_lignes=0; R_tri=""; R_rais=""; R_rais2=""; R_sans_fin=0
	R_ops=""; R_out=0; R_err=0; R_outd=""; R_errd=""; R_bench=0; R_bd=""; R_bs=""; R_bt=""; R_bops=""; R_des=""
	while IFS=$'\t' read -r k v w; do
		case "$k" in
			etat) R_etat="$v" ;;
			signal) R_signal="$v" ;;
			code) R_code="$v" ;;
			ms) R_ms="$v" ;;
			lignes) R_lignes="$v" ;;
			tri) R_tri="$v" ;;
			raison) R_rais="$v"; R_rais2="$w" ;;
			sans_fin) R_sans_fin="$v" ;;
			ops) R_ops="$v $(printf '%s' "$w" | tr '\t' ' ')" ;;
			out_octets) R_out="$v" ;;
			err_octets) R_err="$v" ;;
			out_debut) R_outd="$v${w:+ $w}" ;;
			err_debut) R_errd="$v${w:+ $w}" ;;
			bench) R_bench="$v" ;;
			b_desordre) R_bd="$v" ;;
			b_strategie) R_bs="$v${w:+ $w}" ;;
			b_total) R_bt="$v" ;;
			b_ops) R_bops="$v $(printf '%s' "$w" | tr '\t' ' ')" ;;
			desordre) R_des="$v" ;;
		esac
	done
}

essai() {
	local f="$1" d="$2"
	shift 2
	essai_lire < <("$TPS" run "$d" "$f" ${ESSAI_CMD:-"$BIN"} "$@" 2>/dev/null)
}

pourquoi() {
	case "$1" in
		CRASH) printf "$(tt "plantage (signal %s : 11 = segfault, 6 = abort, 7 ou 10 = bus error)" "crash (signal %s: 11 = segfault, 6 = abort, 7 or 10 = bus error)")" "$2" ;;
		BOUCLE) tt "temps limite dépassé : boucle infinie ou bien trop lent" "time limit exceeded: infinite loop or far too slow" ;;
		TROP) tt "sortie énorme (plus de 64 Mo) : une boucle qui affiche sans fin" "huge output (more than 64 MB): a loop that prints forever" ;;
		EXEC) tt "impossible de lancer ./push_swap" "cannot run ./push_swap" ;;
	esac
}

raison_tri() {
	local t="$1" rest="$2" a b c
	IFS=$'\t' read -r a b c <<< "$rest"
	case "$t" in
		op) printf "$(tt "ligne %s : « %s » n'est pas une opération (sa sb ss pa pb ra rb rr rra rrb rrr, une par ligne)" "line %s: '%s' is not an operation (sa sb ss pa pb ra rb rr rra rrb rrr, one per line)")" "$a" "$b" ;;
		b) printf "$(tt "à la fin, la pile b n'est pas vide (%s nombre(s))" "at the end, stack b is not empty (%s number(s))")" "$a" ;;
		ordre) printf "$(tt "à la fin, la pile a n'est pas triée : %s est avant %s (position %s)" "at the end, stack a is not sorted: %s comes before %s (position %s)")" "$b" "$c" "$a" ;;
	esac
}

etat_vers_pill() {
	case "$1" in CRASH) echo CRASH ;; BOUCLE|TROP) echo BOUCLE ;; *) echo KO ;; esac
}

rejeu() {
	local args="$1" ops="$2" id
	N_REJ=$((N_REJ + 1))
	id="r$N_REJ"
	{ printf '%s\n' "$args"; cat "$ops" 2>/dev/null; } > "$REJ/$id.txt" 2>/dev/null
	printf '%s' "$id"
}

trie_ok() {
	local titre="$1" args="$2" d="${3:-5000}" detail
	shift 2
	[ $# -gt 0 ] && shift
	essai "$BUILD/o.txt" "$d" "$@" $args
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$titre" "$(pourquoi "$R_etat" "$R_signal")"
		return 1
	fi
	if [ "$R_tri" != OK ]; then
		ligne KO "$titre" "$(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
		return 1
	fi
	return 0
}

section "$(tt "Arguments et erreurs" "Arguments and errors")"
essai - 5000
if [ "$R_etat" = OK ] && [ "$R_out" = 0 ] && [ "$R_err" = 0 ]; then
	ligne OK "$(tt "sans argument : n'affiche rien" "no argument: prints nothing")"
elif [ "$R_etat" != OK ]; then
	ligne "$(etat_vers_pill "$R_etat")" "$(tt "sans argument : n'affiche rien" "no argument: prints nothing")" "$(pourquoi "$R_etat" "$R_signal")"
else
	ligne KO "$(tt "sans argument : n'affiche rien" "no argument: prints nothing")" "$(printf "$(tt "reçu : %s" "got: %s")" "${R_outd}${R_errd}")"
fi
erreur() {
	local titre="$1"
	shift
	essai - 5000 "$@"
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$titre" "$(pourquoi "$R_etat" "$R_signal")"
	elif [ "$R_out" != 0 ]; then
		if [ "$R_outd" = 'Error\n' ]; then
			ligne KO "$titre" "$(tt "Error est écrit sur la sortie standard : il doit aller sur la sortie d'erreur (fd 2)" "Error is written on standard output: it must go to standard error (fd 2)")"
		else
			ligne KO "$titre" "$(printf "$(tt "attendu : Error sur la sortie d'erreur et rien d'autre · reçu sur la sortie standard : %s" "expected: Error on standard error and nothing else · got on standard output: %s")" "$R_outd")"
		fi
	elif [ "$R_errd" != 'Error\n' ]; then
		ligne KO "$titre" "$(printf "$(tt "attendu sur la sortie d'erreur : Error\\\\n · reçu : %s" "expected on standard error: Error\\\\n · got: %s")" "${R_errd:-$(tt "rien" "nothing")}")"
	else
		ligne OK "$titre"
	fi
}
erreur "$(tt "pas un entier : 0 one 2 3" "not an integer: 0 one 2 3")" --adaptive 0 one 2 3
erreur "$(tt "pas un entier : 1 2a 3" "not an integer: 1 2a 3")" 1 2a 3
erreur "$(tt "pas un entier : 4.2" "not an integer: 4.2")" 4.2 1
erreur "$(tt "signe seul : +" "lone sign: +")" 1 +
erreur "$(tt "signe seul : -" "lone sign: -")" - 2
erreur "$(tt "doublon : 3 2 3" "duplicate: 3 2 3")" --simple 3 2 3
erreur "$(tt "doublon loin l'un de l'autre" "duplicates far apart")" 5 8 -1 12 7 0 9 5
erreur "$(tt "hors int : 2147483648" "outside int: 2147483648")" 1 2147483648
erreur "$(tt "hors int : -2147483649" "outside int: -2147483649")" -2147483649 3
erreur "$(tt "hors int : 99999999999999999999" "outside int: 99999999999999999999")" 99999999999999999999 1
erreur "$(tt "hors int qui revient dans int : 4294967297" "outside int that wraps back into int: 4294967297")" 4294967297 2
if trie_ok "$(tt "limites de int : 2147483647 -2147483648 0" "int limits: 2147483647 -2147483648 0")" "2147483647 -2147483648 0"; then
	ligne OK "$(tt "limites de int : 2147483647 -2147483648 0" "int limits: 2147483647 -2147483648 0")"
fi
info_cas() {
	local titre="$1" res
	shift
	essai "$BUILD/o.txt" 5000 "$@"
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$titre" "$(pourquoi "$R_etat" "$R_signal")"
		return
	fi
	if [ "$R_errd" = 'Error\n' ] && [ "$R_out" = 0 ]; then
		res="$(tt "ton programme affiche Error" "your program prints Error")"
	elif [ "$R_tri" = OK ] && [ "$R_err" = 0 ]; then
		res="$(printf "$(tt "ton programme trie (%s coups)" "your program sorts (%s moves)")" "$R_lignes")"
	elif [ "$R_out" = 0 ] && [ "$R_err" = 0 ]; then
		res="$(tt "ton programme n'affiche rien" "your program prints nothing")"
	else
		res="$(printf "$(tt "sortie : %s %s" "output: %s %s")" "$R_outd" "$R_errd")"
	fi
	ligne INFO "$titre" "$res · $(tt "le sujet ne tranche pas : sache l'expliquer en correction" "the subject does not decide: be ready to explain it at evaluation")"
}
info_cas "$(tt "argument vide : \"\"" "empty argument: \"\"")" ""
info_cas "$(tt "tous les nombres dans un seul argument : \"3 2 1\"" "every number in one argument: \"3 2 1\"")" "3 2 1"
info_cas "$(tt "signe plus : +5 3" "plus sign: +5 3")" +5 3
info_cas "$(tt "-0 et 0 : doublon ou pas ?" "-0 and 0: duplicate or not?")" -0 0
info_cas "$(tt "option inconnue : --vite 3 2 1" "unknown option: --vite 3 2 1")" --vite 3 2 1

section "$(tt "Déjà trié : rien à afficher" "Already sorted: nothing to print")"
for a in "42" "1 2 3" "-5 0 7 12" "$(seq -s ' ' 1 100)"; do
	court="$a"
	[ ${#court} -gt 30 ] && court="1 2 3 … 100"
	essai "$BUILD/o.txt" 5000 $a
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$court" "$(pourquoi "$R_etat" "$R_signal")"
	elif [ "$R_out" = 0 ]; then
		ligne OK "$(printf "$(tt "%s : aucun coup" "%s: no move")" "$court")"
	else
		ligne KO "$(printf "$(tt "%s : aucun coup" "%s: no move")" "$court")" "$(printf "$(tt "%s coup(s) affichés alors que la pile est déjà triée : le sujet veut la plus petite liste possible" "%s move(s) printed although the stack is already sorted: the subject wants the smallest list possible")" "$R_lignes")"
	fi
done
deja=""
for f in simple medium complex; do
	essai - 5000 "--$f" 1 2 3 4 5
	[ "$R_etat" = OK ] && [ "$R_out" != 0 ] && deja="$deja --$f ($R_lignes)"
done
[ -n "$deja" ] && ligne NOTE "$(tt "1 2 3 4 5 avec une stratégie forcée : des coups inutiles" "1 2 3 4 5 with a forced strategy: useless moves")" "$deja"

section "$(tt "Petites piles : tous les ordres possibles" "Small stacks: every possible order")"
essai "$BUILD/o.txt" 5000 2 1
if [ "$R_etat" != OK ]; then
	ligne "$(etat_vers_pill "$R_etat")" "2 1" "$(pourquoi "$R_etat" "$R_signal")"
elif [ "$R_tri" != OK ]; then
	ligne KO "2 1" "$(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "2 1" "$BUILD/o.txt")"
else
	ligne OK "$(printf "$(tt "2 nombres : %s coup(s)" "2 numbers: %s move(s)")" "$R_lignes")"
fi
petits() {
	local t="$1" f="$BUILD/perm$1.tsv" tot ko pire pmax args etat
	while [ ! -s "$f" ] || [ "$(wc -l < "$f" | tr -d ' ')" -lt "$(case $t in 3) echo 6 ;; 4) echo 24 ;; 5) echo 120 ;; esac)" ]; do
		jobs -rp | grep -q . || break
		sleep 0.05
	done
	tot="$(wc -l < "$f" | tr -d ' ')"
	ko="$(awk -F'\t' '$3 != "OK" || $4 != "OK"' "$f" | head -1)"
	if [ -n "$ko" ]; then
		IFS=$'\t' read -r _ args etat _ _ sig r1 r2 <<< "$ko"
		essai "$BUILD/o.txt" 5000 $args
		if [ "$etat" != OK ]; then
			ligne "$(etat_vers_pill "$etat")" "$(printf "$(tt "%s nombres : les %s ordres" "%s numbers: the %s orders")" "$t" "$tot")" "$args · $(pourquoi "$etat" "$sig")"
		else
			ligne KO "$(printf "$(tt "%s nombres : les %s ordres" "%s numbers: the %s orders")" "$t" "$tot")" "$args · $(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
		fi
		return
	fi
	pmax="$(awk -F'\t' 'BEGIN { m = -1 } $5 + 0 > m { m = $5 + 0; a = $2 } END { print m "\t" a }' "$f")"
	pire="${pmax%%	*}"
	args="${pmax#*	}"
	essai "$BUILD/o.txt" 5000 $args
	ligne OK "$(printf "$(tt "%s nombres : les %s ordres sont triés, %s coups au plus" "%s numbers: the %s orders are sorted, %s moves at most")" "$t" "$tot" "$pire")" \
		"$(printf "$(tt "le pire : %s · moyenne %s coups" "the worst: %s · average %s moves")" "$args" "$(awk -F'\t' '{ s += $5 } END { printf "%.1f", s / NR }' "$f")")" \
		"$(rejeu "$args" "$BUILD/o.txt")"
}
petits 3
petits 4
petits 5
ligne INFO "$(tt "petites piles : le sujet ne fixe pas de limite de coups" "small stacks: the subject sets no move limit")" "$(tt "beaucoup de correcteurs attendent 3 coups au plus pour 3 nombres et 12 pour 5 : vise ces valeurs" "many evaluators expect 3 moves at most for 3 numbers and 12 for 5: aim for these values")"

attendre_serie() {
	local nom="$1" k="$2"
	while [ "$(cat "$BUILD"/s_"$nom"_*.tsv 2>/dev/null | grep -c '^R')" -lt "$k" ] && [ ! -f "$BUILD/stop_$nom" ]; do
		jobs -rp | grep -q . || break
		sleep 0.1
	done
	cat "$BUILD"/s_"$nom"_*.tsv 2>/dev/null | grep '^R'
}

grande() {
	local n="$1" k="$2" s1="$3" s2="$4" s3="$5" res ko st nb mn mo mx tmax palier args tps
	section "$(printf "$(tt "%s nombres au hasard · %s essais" "%s random numbers · %s runs")" "$n" "$k")"
	tdf_ch_debut "$n" 1
	res="$(attendre_serie "g$n" "$k")"
	tdf_ch_fin
	ko="$(printf '%s\n' "$res" | awk -F'\t' '$3 != "OK" || $4 != "OK"' | head -1)"
	nb="$(printf '%s\n' "$res" | awk -F'\t' '$3 != "OK" || $4 != "OK"' | grep -c .)"
	if [ -n "$ko" ]; then
		IFS=$'\t' read -r _ g st _ _ _ sig _ <<< "$ko"
		args="$("$TPS" gen "$n" "$g")"
		if [ "$st" != OK ]; then
			ligne "$(etat_vers_pill "$st")" "$(printf "$(tt "%s nombres : en échec" "%s numbers: failing")" "$n")" "$(pourquoi "$st" "$sig") · $(printf "$(tt "nombres : %s" "numbers: %s")" "$(printf '%s' "$args" | cut -c1-60)…")"
		else
			essai "$BUILD/o.txt" 10000 $args
			ligne KO "$(printf "$(tt "%s nombres : %s essai(s) mal triés sur %s" "%s numbers: %s run(s) badly sorted out of %s")" "$n" "$nb" "$k")" "$(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
		fi
	else
		ligne OK "$(printf "$(tt "%s nombres : les %s essais sont bien triés" "%s numbers: the %s runs are correctly sorted")" "$n" "$k")"
	fi
	read -r mn mo mx tmax g <<< "$(printf '%s\n' "$res" | awk -F'\t' '$3 == "OK" && $4 == "OK" { c = $5 + 0; s += c; n++; if (n == 1 || c < mn) mn = c; if (c > mx) { mx = c; g = $2 }; if ($6 + 0 > t) t = $6 + 0 } END { if (n) printf "%d %d %d %d %s", mn, s / n, mx, t, g; else print "- - - - -" }')"
	[ "$mn" = - ] && return
	ps_res "B	$n	$mn	$mo	$mx	$k	$nb	$s1	$s2	$s3"
	if [ "$mx" -lt "$s3" ]; then palier="$(printf "$(tt "excellent (moins de %s)" "excellent (less than %s)")" "$s3")"
	elif [ "$mx" -lt "$s2" ]; then palier="$(printf "$(tt "bien (moins de %s)" "good (less than %s)")" "$s2")"
	elif [ "$mx" -lt "$s1" ]; then palier="$(printf "$(tt "passe (moins de %s)" "pass (less than %s)")" "$s1")"
	else palier=""; fi
	args="$("$TPS" gen "$n" "$g")"
	essai "$BUILD/o.txt" 30000 $args
	if [ -n "$palier" ]; then
		ligne OK "$(printf "$(tt "%s nombres : %s coups au pire · palier %s" "%s numbers: %s moves at worst · level %s")" "$n" "$mx" "$palier")" \
			"$(printf "$(tt "meilleur %s · moyenne %s · pire %s · le plus lent %s ms" "best %s · average %s · worst %s · slowest %s ms")" "$mn" "$mo" "$mx" "$tmax")" "$(rejeu "$args" "$BUILD/o.txt")"
	else
		ligne KO "$(printf "$(tt "%s nombres : %s coups au pire, il en faut moins de %s pour valider" "%s numbers: %s moves at worst, you need less than %s to pass")" "$n" "$mx" "$s1")" \
			"$(printf "$(tt "meilleur %s · moyenne %s · pire %s · le plus lent %s ms" "best %s · average %s · worst %s · slowest %s ms")" "$mn" "$mo" "$mx" "$tmax")" "$(rejeu "$args" "$BUILD/o.txt")"
	fi
	pct="$(printf '%s\n' "$res" | awk -F'\t' -v s="$s1" '$3 == "OK" && $4 == "OK" { n++; if ($5 + 0 < s) b++ } END { if (n) printf "%d", b * 100 / n }')"
	[ -n "$pct" ] && [ "$pct" -lt 100 ] && [ "$pct" -gt 0 ] && ligne INFO "$(printf "$(tt "%s nombres : %s %% des essais sous %s" "%s numbers: %s %% of the runs under %s")" "$n" "$pct" "$s1")" "$(tt "en correction, quelques tirages au hasard décident : vise 100 %" "at evaluation, a few random draws decide: aim for 100 %")"
}
grande 100 "$N100" 2000 1500 700
grande 500 "$N500" 12000 8000 5500

section "$(tt "Sélecteur de stratégie" "Strategy selector")"
for f in simple medium complex adaptive; do
	pb=""
	for t in 5 100 500; do
		case "$t" in 5) k=10 ;; 100) k=3 ;; 500) k=1 ;; esac
		res="$(attendre_serie "f${t}_$f" "$k")"
		ko="$(printf '%s\n' "$res" | awk -F'\t' '$3 != "OK" || $4 != "OK"' | head -1)"
		if [ -n "$ko" ] && [ -z "$pb" ]; then
			IFS=$'\t' read -r _ g st _ _ _ sig _ <<< "$ko"
			args="$("$TPS" gen "$t" "$g")"
			if [ "$st" != OK ]; then
				pb="$(etat_vers_pill "$st")"
				ligne "$pb" "$(printf -- "$(tt "--%s : %s nombres" "--%s: %s numbers")" "$f" "$t")" "$(pourquoi "$st" "$sig")"
			else
				essai "$BUILD/o.txt" 20000 "--$f" $args
				pb=KO
				ligne KO "$(printf -- "$(tt "--%s : %s nombres" "--%s: %s numbers")" "$f" "$t")" "$(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
			fi
		fi
		m="$(printf '%s\n' "$res" | awk -F'\t' '$4 == "OK" && $5 + 0 > m { m = $5 + 0 } END { print m + 0 }')"
		case "$t" in 5) c_5="$m" ;; 100) c_100="$m" ;; *) c_500="$m" ;; esac
	done
	[ -z "$pb" ] && ligne OK "$(printf -- "$(tt "--%s trie 5, 100 et 500 nombres" "--%s sorts 5, 100 and 500 numbers")" "$f")" "$(printf "$(tt "coups au pire : 5 nombres %s · 100 nombres %s · 500 nombres %s" "moves at worst: 5 numbers %s · 100 numbers %s · 500 numbers %s")" "$c_5" "$c_100" "$c_500")"
	if [ -z "$pb" ] && { [ "$f" = medium ] || [ "$f" = complex ]; } && [ "${c_100:-0}" -gt 0 ] && [ "${c_500:-0}" -gt 0 ]; then
		x="$(awk -v a="$c_100" -v b="$c_500" 'BEGIN { printf "%.1f", b / a }')"
		[ "$f" = medium ] && vise="O(n√n) ≈ × 11" || vise="O(n log n) ≈ × 7"
		titre="$(printf -- "$(tt "--%s : croissance des coups de 100 à 500 nombres" "--%s: growth of the moves from 100 to 500 numbers")" "$f")"
		if awk -v a="$c_100" -v b="$c_500" 'BEGIN { exit !(b / a >= 16.7) }'; then
			ligne KO "$titre" "$(printf "$(tt "%s puis %s coups : × %s, la croissance d'un O(n²) (× 25) · le sujet veut %s" "%s then %s moves: × %s, the growth of an O(n²) (× 25) · the subject wants %s")" "$c_100" "$c_500" "$x" "$vise")"
		else
			ligne OK "$titre" "$(printf "$(tt "%s puis %s coups : × %s · %s, O(n²) = × 25" "%s then %s moves: × %s · %s, O(n²) = × 25")" "$c_100" "$c_500" "$x" "$vise")"
		fi
	fi
done

section "$(tt "Toutes les tailles : de 1 à 50 nombres" "Every size: from 1 to 50 numbers")"
for f in defaut simple medium complex adaptive; do
	o="--$f"
	[ "$f" = defaut ] && o=""
	nomf="${o:-$(tt "sans option" "no option")}"
	pb=""
	trie_ok "$(printf "$(tt "%s : 1 nombre (42)" "%s: 1 number (42)")" "$nomf")" "42" 5000 $o || pb=1
	[ -z "$pb" ] && { trie_ok "$(printf "$(tt "%s : 2 nombres (2 1)" "%s: 2 numbers (2 1)")" "$nomf")" "2 1" 5000 $o || pb=1; }
	for t in $TAILLES; do
		[ -z "$pb" ] || break
		res="$(attendre_serie "t${t}_$f" 3)"
		ko="$(printf '%s\n' "$res" | awk -F'\t' '$3 != "OK" || $4 != "OK"' | head -1)"
		[ -n "$ko" ] || continue
		pb=1
		IFS=$'\t' read -r _ g st _ _ _ sig _ <<< "$ko"
		args="$("$TPS" gen "$t" "$g")"
		if [ "$st" != OK ]; then
			ligne "$(etat_vers_pill "$st")" "$(printf "$(tt "%s : %s nombres" "%s: %s numbers")" "$nomf" "$t")" "$(pourquoi "$st" "$sig") · $(printf "$(tt "nombres : %s" "numbers: %s")" "$(printf '%s' "$args" | cut -c1-60)")"
		else
			essai "$BUILD/o.txt" 5000 $o $args
			ligne KO "$(printf "$(tt "%s : %s nombres" "%s: %s numbers")" "$nomf" "$t")" "$(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
		fi
	done
	[ -z "$pb" ] && ligne OK "$(printf "$(tt "%s trie de 1 à 50 nombres" "%s sorts 1 to 50 numbers")" "$nomf")" "$(tt "1 et 2 nombres, puis 6, 7, 8, 10, 12, 16, 20, 30 et 50 nombres, 3 tirages par taille" "1 and 2 numbers, then 6, 7, 8, 10, 12, 16, 20, 30 and 50 numbers, 3 draws per size")"
done

classe() {
	local s
	s="$(printf '%s' "$1" | tr 'A-Z' 'a-z')"
	case "$s" in
		*log*|*linearithm*|*quasilin*) echo nlogn ;;
		*√*|*sqrt*|*1.5*|*3/2*|*racine*) echo nsqrtn ;;
		*²*|*'^2'*|*n2*|*'n*n'*|*'n x n'*|*squared*|*carr*|*quadrat*) echo n2 ;;
		*) echo inconnue ;;
	esac
}
nom_classe() {
	case "$1" in n2) printf 'O(n²)' ;; nsqrtn) printf 'O(n√n)' ;; nlogn) printf 'O(n log n)' ;; *) tt "non reconnue" "not recognised" ;; esac
}

section "$(tt "Grandes piles particulières" "Special big stacks")"
for t in 100 500; do
	a="$(seq -s ' ' "$t" -1 1)"
	trie_ok "$(printf "$(tt "pile à l'envers : %s … 1" "reversed stack: %s … 1")" "$t")" "$a" 30000 && ligne OK "$(printf "$(tt "pile à l'envers : %s … 1" "reversed stack: %s … 1")" "$t")" "$(printf "$(tt "%s coups" "%s moves")" "$R_lignes")" "$(rejeu "$a" "$BUILD/o.txt")"
done
a="$("$TPS" gen 1000 $((GRAINE + 9)))"
trie_ok "$(tt "1000 nombres au hasard" "1000 random numbers")" "$a" 60000 && ligne OK "$(tt "1000 nombres au hasard" "1000 random numbers")" "$(printf "$(tt "%s coups · le sujet ne fixe pas de limite de taille" "%s moves · the subject sets no size limit")" "$R_lignes")"

section "$(tt "Mode --bench" "--bench mode")"
args="$("$TPS" gen 100 $((GRAINE + 7)))"
essai - 8000 $args
if [ "$R_etat" = OK ] && [ "$R_err" = 0 ]; then
	ligne OK "$(tt "sans --bench : rien sur la sortie d'erreur" "without --bench: nothing on standard error")"
elif [ "$R_etat" = OK ] && [ "$R_bench" = 1 ]; then
	ligne KO "$(tt "sans --bench : rien sur la sortie d'erreur" "without --bench: nothing on standard error")" "$(tt "le bench s'affiche alors que --bench n'est pas donné" "the bench is printed although --bench is not given")"
elif [ "$R_etat" = OK ]; then
	ligne NOTE "$(tt "sans --bench : rien sur la sortie d'erreur" "without --bench: nothing on standard error")" "$(printf "$(tt "reçu : %s" "got: %s")" "$R_errd")"
fi
bench_controle() {
	local n="$1" d="$2" opt="$3" pb bd vrai i o bo
	shift 3
	essai "$BUILD/o.txt" "$d" --bench $opt "$@"
	bench_titre="$(printf -- "$(tt "--bench%s : %s nombres" "--bench%s: %s numbers")" "${opt:+ $opt}" "$n")"
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$bench_titre" "$(pourquoi "$R_etat" "$R_signal")"
	elif [ "$R_tri" != OK ]; then
		ligne KO "$bench_titre" "$(tt "avec --bench, les coups doivent rester seuls sur la sortie standard" "with --bench, the moves must stay alone on standard output") · $(raison_tri "$R_rais" "$R_rais2")"
	elif [ "$R_bench" != 1 ]; then
		ligne KO "$bench_titre" "$(printf "$(tt "aucune ligne [bench] sur la sortie d'erreur · reçu : %s" "no [bench] line on standard error · got: %s")" "${R_errd:-$(tt "rien" "nothing")}")"
	else
		pb=""
		bd="${R_bd%\%}"
		if ! printf '%s' "$bd" | grep -Eq '^[0-9]+([.,][0-9]+)?$'; then
			pb="$(printf "$(tt "désordre illisible : « %s »" "unreadable disorder: '%s'")" "$R_bd")"
		elif ! awk -v a="${bd/,/.}" -v b="$R_des" 'BEGIN { d = a - b; if (d < 0) d = -d; exit !(d <= 0.011) }'; then
			pb="$(printf "$(tt "désordre : %s affiché, %s%% attendu" "disorder: %s printed, %s%% expected")" "$R_bd" "$R_des")"
		fi
		[ "$R_bt" = "$R_lignes" ] || pb="${pb:+$pb · }$(printf "$(tt "total_ops : %s affiché, %s coups réels" "total_ops: %s printed, %s real moves")" "$R_bt" "$R_lignes")"
		set -- $R_ops
		vrai=("$@")
		set -- $R_bops
		i=0
		for o in sa sb ss pa pb ra rb rr rra rrb rrr; do
			eval "bo=\${$((i + 1)):--1}"
			if [ "$bo" = -1 ]; then
				pb="${pb:+$pb · }$(printf "$(tt "%s : absent" "%s: missing")" "$o")"
			elif [ "$bo" != "${vrai[$i]}" ]; then
				pb="${pb:+$pb · }$(printf "$(tt "%s : %s affiché, %s réels" "%s: %s printed, %s real")" "$o" "$bo" "${vrai[$i]}")"
			fi
			i=$((i + 1))
		done
		[ "$(classe "$R_bs")" = inconnue ] && pb="${pb:+$pb · }$(printf "$(tt "stratégie sans classe de complexité lisible : « %s »" "strategy without a readable complexity class: '%s'")" "$R_bs")"
		if [ -z "$pb" ]; then
			ligne OK "$(printf -- "$(tt "--bench%s, %s nombres : désordre, stratégie, total et les 11 opérations justes" "--bench%s, %s numbers: disorder, strategy, total and the 11 operations right")" "${opt:+ $opt}" "$n")" "$(printf "$(tt "désordre %s · %s · %s coups" "disorder %s · %s · %s moves")" "$R_bd" "$R_bs" "$R_bt")"
		else
			ligne KO "$bench_titre" "$pb"
		fi
		[ "$n" = 100 ] || return 0
		printf '%s' "$R_bd" | grep -Eq '^[0-9]+\.[0-9]{2}%$' || ligne NOTE "$(tt "--bench : format du désordre" "--bench: disorder format")" "$(printf "$(tt "le sujet montre un pourcentage à deux décimales (49.93%%) · reçu : %s" "the subject shows a percentage with two decimals (49.93%%) · got: %s")" "$R_bd")"
	fi
}
bench_controle 100 8000 "" $args
bench_controle 500 20000 --simple $("$TPS" gen 500 $((GRAINE + 8)))
for f in simple medium complex adaptive; do
	case "$f" in simple) att=n2 ;; medium) att=nsqrtn ;; complex) att=nlogn ;; adaptive) att="" ;; esac
	essai - 8000 --bench "--$f" $args
	[ "$R_etat" = OK ] && [ "$R_bench" = 1 ] || continue
	c="$(classe "$R_bs")"
	nomok=1
	printf '%s' "$R_bs" | tr 'A-Z' 'a-z' | grep -q "$f" || nomok=0
	if [ -n "$att" ] && [ "$c" != "$att" ]; then
		ligne KO "$(printf -- "$(tt "--bench --%s : stratégie annoncée" "--bench --%s: announced strategy")" "$f")" "$(printf "$(tt "attendu %s · reçu : %s" "expected %s · got: %s")" "$(nom_classe "$att")" "$R_bs")"
	elif [ "$nomok" = 0 ]; then
		ligne NOTE "$(printf -- "$(tt "--bench --%s : nom de la stratégie" "--bench --%s: strategy name")" "$f")" "$(printf "$(tt "reçu : %s · le nom doit permettre de reconnaître la stratégie choisie" "got: %s · the name must let you recognise the chosen strategy")" "$R_bs")"
	else
		ligne OK "$(printf -- "$(tt "--bench --%s : %s" "--bench --%s: %s")" "$f" "$R_bs")"
	fi
done
essai - 8000 --adaptive --bench $args
if [ "$R_etat" = OK ] && [ "$R_bench" = 1 ] && [ "$R_tri" = OK ]; then
	ligne OK "$(tt "options dans l'autre ordre : --adaptive --bench" "options in the other order: --adaptive --bench")"
elif [ "$R_etat" = OK ]; then
	ligne NOTE "$(tt "options dans l'autre ordre : --adaptive --bench" "options in the other order: --adaptive --bench")" "$(tt "le sujet ne fixe pas l'ordre des options, mais un correcteur peut l'essayer" "the subject does not set the order of the options, but an evaluator may try it")"
fi

section "$(tt "Mode adaptatif : seuils de désordre" "Adaptive mode: disorder thresholds")"
seuil() {
	local titre="$1" args="$2" att c
	essai "$BUILD/o.txt" 20000 --bench $args
	if [ "$R_etat" != OK ]; then
		ligne "$(etat_vers_pill "$R_etat")" "$titre" "$(pourquoi "$R_etat" "$R_signal")"
		return
	fi
	if [ "$R_tri" != OK ]; then
		ligne KO "$titre" "$(tt "la pile n'est pas triée :" "the stack is not sorted:") $(raison_tri "$R_rais" "$R_rais2")" "$(rejeu "$args" "$BUILD/o.txt")"
		return
	fi
	att="$(awk -v d="$R_des" 'BEGIN { if (d < 20) print "n2"; else if (d < 50) print "nsqrtn"; else print "nlogn" }')"
	if [ "$R_bench" != 1 ]; then
		ligne NOTE "$titre" "$(tt "pas de --bench lisible : seuil non vérifié" "no readable --bench: threshold not checked")"
		return
	fi
	c="$(classe "$R_bs")"
	if [ "$c" = "$att" ]; then
		ligne OK "$titre" "$(printf "$(tt "désordre %s%% · %s" "disorder %s%% · %s")" "$R_des" "$R_bs")"
	else
		ligne KO "$titre" "$(printf "$(tt "désordre %s%% : le sujet impose %s · reçu : %s" "disorder %s%%: the subject requires %s · got: %s")" "$R_des" "$(nom_classe "$att")" "$R_bs")"
	fi
}
seuil "$(tt "désordre 10 % : O(n²)" "disorder 10 %: O(n²)")" "$("$TPS" gen 100 $((GRAINE + 11)) 10)"
seuil "$(tt "désordre 35 % : O(n√n)" "disorder 35 %: O(n√n)")" "$("$TPS" gen 100 $((GRAINE + 12)) 35)"
seuil "$(tt "désordre 80 % : O(n log n)" "disorder 80 %: O(n log n)")" "$("$TPS" gen 100 $((GRAINE + 13)) 80)"
seuil "$(tt "désordre 20 % pile (2 1 3 5 4) : O(n√n)" "disorder exactly 20 % (2 1 3 5 4): O(n√n)")" "2 1 3 5 4"
seuil "$(tt "désordre 50 % pile (4 3 1 2 5) : O(n log n)" "disorder exactly 50 % (4 3 1 2 5): O(n log n)")" "4 3 1 2 5"
seuil "$(tt "désordre 100 % (5 4 3 2 1) : O(n log n)" "disorder 100 % (5 4 3 2 1): O(n log n)")" "5 4 3 2 1"

section "$(tt "Mémoire" "Memory")"
if [ -z "$VG" ]; then
	ligne NOTE "$(tt "valgrind introuvable : fuites non vérifiées" "valgrind not found: leaks not checked")" "$(tt "installe valgrind pour ce test" "install valgrind for this test")"
else
	VGP=""
	vg_lancer() {
		local id="$1"
		shift
		"$TPS" run 60000 - valgrind -q --leak-check=full --show-leak-kinds=definite,indirect --errors-for-leak-kinds=definite,indirect --error-exitcode=42 --log-file="$BUILD/vg$id.txt" "$BIN" "$@" > "$BUILD/vgr$id.tsv" 2>/dev/null &
		VGP="$VGP $!"
	}
	vg_lancer 1 3 2 3
	vg_lancer 2 1 2 x
	vg_lancer 3 4 3 1 2 5
	vg_lancer 4 $args
	vg_lancer 5
	vg_lancer 6 1 2 3 4 5
	vg_lancer 7 --bench $args
	vg_lancer 8 --simple $args
	vg_lancer 9 --medium $args
	vg_lancer 10 --complex $args
	vg_lancer 11 $("$TPS" gen 100 $((GRAINE + 21)) 10)
	vg_lancer 12 $("$TPS" gen 100 $((GRAINE + 22)) 35)
	vg_lancer 13 $("$TPS" gen 100 $((GRAINE + 23)) 80)
	vg_lancer 14 $("$TPS" gen 500 $((GRAINE + 24)))
	tdf_ch_debut "valgrind" 1
	wait $VGP 2>/dev/null
	tdf_ch_fin
	vg() {
		local titre="$1" log="$BUILD/vg$2.txt" l
		essai_lire < "$BUILD/vgr$2.tsv"
		if [ "$R_etat" != OK ]; then
			ligne "$(etat_vers_pill "$R_etat")" "$titre" "$(pourquoi "$R_etat" "$R_signal")"
		elif [ "$R_code" = 42 ]; then
			l="$(grep -m1 -E 'definitely lost|indirectly lost|Invalid|uninitialised|Conditional jump' "$log" | sed 's/^==[0-9]*== *//')"
			if grep -qE 'definitely lost|indirectly lost' "$log"; then
				ligne FUITE "$titre" "$l"
			else
				ligne KO "$titre" "$(tt "erreur mémoire :" "memory error:") $l"
			fi
		else
			ligne OK "$titre"
		fi
	}
	vg "$(tt "valgrind : erreur (doublon)" "valgrind: error (duplicate)")" 1
	vg "$(tt "valgrind : erreur (pas un entier)" "valgrind: error (not an integer)")" 2
	vg "$(tt "valgrind : 5 nombres" "valgrind: 5 numbers")" 3
	vg "$(tt "valgrind : 100 nombres" "valgrind: 100 numbers")" 4
	vg "$(tt "valgrind : sans argument" "valgrind: no argument")" 5
	vg "$(tt "valgrind : déjà trié (1 2 3 4 5)" "valgrind: already sorted (1 2 3 4 5)")" 6
	vg "$(tt "valgrind : --bench, 100 nombres" "valgrind: --bench, 100 numbers")" 7
	vg "$(tt "valgrind : --simple, 100 nombres" "valgrind: --simple, 100 numbers")" 8
	vg "$(tt "valgrind : --medium, 100 nombres" "valgrind: --medium, 100 numbers")" 9
	vg "$(tt "valgrind : --complex, 100 nombres" "valgrind: --complex, 100 numbers")" 10
	vg "$(tt "valgrind : désordre 10 %, 100 nombres" "valgrind: disorder 10 %, 100 numbers")" 11
	vg "$(tt "valgrind : désordre 35 %, 100 nombres" "valgrind: disorder 35 %, 100 numbers")" 12
	vg "$(tt "valgrind : désordre 80 %, 100 nombres" "valgrind: disorder 80 %, 100 numbers")" 13
	vg "$(tt "valgrind : 500 nombres" "valgrind: 500 numbers")" 14
fi

wait "$RELINK_PID" 2>/dev/null
section "Makefile"
if [ "$(cat "$BUILD/relink" 2>/dev/null)" = ok ]; then
	ligne OK "$(tt "pas de relink : un 2e make ne recompile rien" "no relink: a 2nd make rebuilds nothing")"
else
	ligne KO "$(tt "pas de relink : un 2e make ne recompile rien" "no relink: a 2nd make rebuilds nothing")" "$(grep -m1 -E '(cc|gcc|clang|ar)[[:space:]]' "$BUILD/make2.txt" | sed "s#$P/##" | cut -c1-140)"
fi
( cd "$P" && make fclean ) > "$BUILD/fclean.txt" 2>&1 < /dev/null
reste="$(cd "$P" && { [ -e push_swap ] && echo push_swap; find . -name '*.o' -not -path './.git/*' -not -path './libft/*' | sed 's#^\./##' | head -3; } | tr '\n' ' ')"
lib="$(cd "$P" && find . -name '*.o' -path './libft/*' | sed 's#^\./##' | head -3 | tr '\n' ' ')"
if [ -z "$reste" ]; then
	ligne OK "$(tt "make fclean : push_swap et les .o supprimés" "make fclean: push_swap and the .o files removed")"
else
	ligne KO "$(tt "make fclean : push_swap et les .o supprimés" "make fclean: push_swap and the .o files removed")" "$(tt "encore là après make fclean :" "still there after make fclean:") $reste"
fi
[ -n "$lib" ] && ligne NOTE "$(tt "make fclean : .o de la libft encore là" "make fclean: libft .o files still there")" "$lib"
( cd "$P" && make re ) > "$BUILD/re.txt" 2>&1 < /dev/null
if [ -x "$P/push_swap" ]; then
	ligne OK "$(tt "make re reconstruit push_swap" "make re rebuilds push_swap")"
else
	ligne KO "$(tt "make re reconstruit push_swap" "make re rebuilds push_swap")" "$(grep -m1 -iE 'error|erreur|\*\*\*' "$BUILD/re.txt" | sed "s#$P/##" | cut -c1-140)"
fi

printf '\n  %s' "$D"; printf '%.0s─' $(seq 1 58); printf '%s\n\n' "$R"
printf '  %s%d OK%s' "$F_OK$B" "$N_OK" "$R"
[ "$N_KO" -gt 0 ] && printf "$(tt "   %s%d en échec%s" "   %s%d failing%s")" "$F_KO$B" "$N_KO" "$R"
[ "$N_INFO" -gt 0 ] && printf "$(tt "   %s%d pour info%s" "   %s%d for info%s")" "$F_WN" "$N_INFO" "$R"
printf '\n'
if [ "$N_KO" = 0 ]; then
	printf "$(tt "\n  %s%sTout est propre.%s\n\n" "\n  %s%sEverything is clean.%s\n\n")" "$F_OK" "$B" "$R"
else
	printf "$(tt "\n  %s%sCorrige les rouges d'abord.%s\n\n" "\n  %s%sFix the red ones first.%s\n\n")" "$F_KO" "$B" "$R"
fi
tdf_journal "résultat : $N_OK OK, $N_KO en échec, $N_INFO pour info"
ps_stats
if [ -n "${TDF_RETOUR:-}" ] && [ -t 0 ] && [ -t 1 ] && [ "${TDF_INTERFACE:-graphique}" = texte ]; then
	printf "$(tt "  %s[ Entrée pour revenir au menu ]%s " "  %s[ Enter to go back to the menu ]%s ")" "$D" "$R"
	read -r _
fi
[ "$N_KO" = 0 ]
