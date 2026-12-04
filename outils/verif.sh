#!/usr/bin/env bash
set -u

TDF_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$TDF_DIR" || exit 1

ECHECS=0

signaler() {
	printf 'KO  %s\n' "$1"
	ECHECS=$((ECHECS + 1))
}

fichiers() {
	find . -type f -name "$1" -not -path './.git/*' -not -path './.banc/*' -not -path '*/.build/*' -not -path '*/.build_jeu/*' -not -path './exam/*'
}

while IFS= read -r f; do
	bash -n "$f" 2>/dev/null || signaler "syntaxe shell : $f"
	if sed '1d' "$f" | grep -nE '^[[:space:]]*#' >/dev/null; then
		signaler "commentaire dans : $f"
	fi
done < <(fichiers '*.sh')

while IFS= read -r f; do
	if sed -e 's/\\"//g' -e 's/"[^"]*"//g' "$f" | grep -nE '//|/\*' >/dev/null; then
		signaler "commentaire dans : $f"
	fi
done < <(fichiers '*.[ch]')

INTERDITS='jeu vid|(^|[^a-z])jouer|Co-Authored'
while IFS= read -r f; do
	case "$f" in
		./outils/verif.sh) continue ;;
	esac
	if grep -nIiE "$INTERDITS" "$f" 2>/dev/null | grep -viE "pas un jeu vid" | grep -q .; then
		signaler "mot interdit dans : $f"
	fi
done < <(find . -type f -not -path './.git/*' -not -path './.banc/*' -not -path '*/.build/*' -not -path '*/.build_jeu/*' -not -path './exam/*')

if command -v cc >/dev/null 2>&1; then
	for f in moteur/*.c modules/libft/src/*.c modules/exam/src/*.c; do
		case "$f" in
			*/exos.c|*/protos.c|*/tests.c) continue ;;
		esac
		cc -fsyntax-only -w -I moteur -I modules/libft/src -I modules/exam/src "$f" 2>/dev/null || signaler "ne compile pas : $f"
	done
	for f in modules/printf/game/*.c; do
		cc -fsyntax-only -w -DTDF_PRINTF -I modules/printf/game -I moteur "$f" 2>/dev/null || signaler "ne compile pas : $f"
	done
	for r in "-DTDF_TRACK=1 -DTDF_GUARD=0" "-DTDF_TRACK=1 -DTDF_GUARD=1" "-DTDF_TRACK=0 -DTDF_GUARD=0" "-DTDF_TRACK=0 -DTDF_GUARD=1"; do
		cc -fsyntax-only -Wall -Wextra -Werror $r -I modules/printf/src modules/printf/src/tdf_alloc.c 2>/dev/null 			|| signaler "ne compile pas : modules/printf/src/tdf_alloc.c ($r)"
	done
fi

[ -f LICENSE ] || signaler "LICENSE absent"
[ -f moteur/version.h ] || signaler "moteur/version.h absent"

if [ "$ECHECS" -eq 0 ]; then
	echo "OK  vérifications passées"
	exit 0
fi
printf '%d problème(s)\n' "$ECHECS"
exit 1
