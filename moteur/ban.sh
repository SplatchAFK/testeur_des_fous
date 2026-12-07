tdf_ban_verifier() {
	local bannis="4060304274:8" n h
	for n in "$(id -un 2>/dev/null)" "${USER:-}" "${LOGNAME:-}" \
		"$(sed -n 's/^login=//p' "$HOME/.testeur_des_fous/save.txt" 2>/dev/null | head -1)"; do
		[ -n "$n" ] || continue
		h="$(printf '%s' "$n" | tr '[:upper:]' '[:lower:]' | cksum | tr ' ' ':')"
		case " $bannis " in
			*" $h "*) tdf_ban_ecran; exit 1 ;;
		esac
	done
}

tdf_ban_ecran() {
	[ -t 1 ] && printf '\033[2J\033[H\033[1;97;41m'
	printf '\n'
	printf '  %-44s\n' "" "              ACCES BANNI" "" \
		"  Ton login est banni du testeur des fous." \
		"  Contact : @splatch_afk sur Discord." ""
	[ -t 1 ] || return 0
	printf '\033[0m\n  Appuie sur Entree pour quitter.'
	read -r _ || true
}

tdf_ban_verifier
