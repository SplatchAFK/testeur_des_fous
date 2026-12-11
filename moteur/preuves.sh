tdf_empreinte() {
	local d="${1%/}" f
	[ -d "$d" ] || { echo 0; return 0; }
	find "$d" -type f \( -name '*.c' -o -name '*.h' -o -name Makefile \) \
		-not -path '*/.git/*' -not -path '*/testeur_des_fous/*' -not -path '*/tdf/*' 2>/dev/null | LC_ALL=C sort | while IFS= read -r f; do
		printf '%s\n' "${f#"$d"/}"
		cat "$f" 2>/dev/null
	done | cksum | cut -d' ' -f1
}

tdf_preuve_tests() {
	local m="$1" r="$2"
	[ -f "$r" ] || { echo 0; return 0; }
	case "$m" in
		libft)
			awk -F'\t' '$1 == "T" { n++; if ($3 != "ok") k++ } $1 == "END" { e = 1 } END { print (n == 43 && !k && e) ? 1 : 0 }' "$r" ;;
		printf)
			awk -F'\t' '$1 == "C" { n++; k += $5 } $1 == "E" { e = 1 } END { print (n >= 13 && !k && e) ? 1 : 0 }' "$r" ;;
		gnl|push_swap)
			awk -F'\t' '$1 == "F" { f = 1; k += $3 } $1 == "X" { x = 1 } $1 == "L" && $2 == "KO" { k++ } END { print (f && !k && !x) ? 1 : 0 }' "$r" ;;
		*) echo 0 ;;
	esac
}

tdf_preuve_rendu() {
	local m="$1" r="$2"
	[ -f "$r" ] || { echo 2; return 0; }
	case "$m" in
		libft)
			awk -F'\t' '$1 == "A" && $2 != "" { n++; if ($2 != "ok" && $2 != "warn" && $2 != "info") k++ } END { print !n ? 2 : (k ? 0 : 1) }' "$r" ;;
		printf)
			awk -F'\t' '$1 == "S" { n++; if ($2 == "KO") k++ } END { print !n ? 2 : (k ? 0 : 1) }' "$r" ;;
		gnl)
			awk -F'\t' '$1 == "L" { n++; if ($2 == "KO") k++ } END { print !n ? 2 : (k ? 0 : 1) }' "$r" ;;
		push_swap)
			awk -F'\t' '$1 == "S" { s++ } s == 1 && $1 == "L" { n++; if ($2 != "OK" && $2 != "NOTE" && $2 != "INFO") k++ } END { print !n ? 2 : (k ? 0 : 1) }' "$r" ;;
		*) echo 2 ;;
	esac
}

tdf_preuve_norme() {
	local f="$1"
	[ -s "$f" ] || { echo 2; return 0; }
	grep -q 'Error' "$f" && { echo 0; return 0; }
	echo 1
}

tdf_preuve_git() {
	local d="$1" h u
	git -C "$d" rev-parse --is-inside-work-tree >/dev/null 2>&1 || { printf '0\t-'; return 0; }
	h="$(git -C "$d" rev-parse --short HEAD 2>/dev/null)" || { printf '1\t-'; return 0; }
	if [ -n "$(cd "$d" && git status --porcelain -- . 2>/dev/null | grep -Ev ' (testeur_des_fous|tdf)/' | head -1)" ]; then
		printf '1\t%s' "$h"
		return 0
	fi
	u="$(git -C "$d" rev-parse --short '@{u}' 2>/dev/null)"
	if [ -n "$u" ] && [ "$u" = "$h" ]; then
		printf '3\t%s' "$h"
	else
		printf '2\t%s' "$h"
	fi
}

tdf_preuve_noter() {
	local m="$1" teste="$2" vrai="$3" dos="$4" r ligne t f
	case "$m" in libft|printf|gnl|push_swap) ;; *) return 0 ;; esac
	r="$dos/derniere/$m.res"
	[ -f "$r" ] || return 0
	[ -f "$dos/.module_lance" ] && [ "$dos/.module_lance" -nt "$r" ] && return 0
	t="$(tdf_preuve_tests "$m" "$r")"
	ligne="$(printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s' "$m" "$vrai" "$(date +%s)" "$(tdf_empreinte "$teste")" "$t" \
		"$(tdf_preuve_rendu "$m" "$r")" "$(tdf_preuve_norme "$dos/derniere/norme_$m.txt")" "$(tdf_preuve_git "$vrai")")"
	f="$dos/preuves.txt"
	{ awk -F'\t' -v m="$m" -v p="$vrai" '!($1 == m && $2 == p)' "$f" 2>/dev/null; printf '%s\n' "$ligne"; } | tail -30 > "$f.tmp" && mv "$f.tmp" "$f"
	chmod 600 "$f" 2>/dev/null
	return 0
}
