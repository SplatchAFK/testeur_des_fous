TDF_PARTAGE_COUPE=""
tdf_pas_compte() {
	local p
	[ "$(id -un 2>/dev/null)" = romasant ] || [ "${USER:-}" = romasant ] || [ "${LOGNAME:-}" = romasant ] && return 0
	for p in "$HOME/.testeur_des_fous/pas_compte" /mnt/c/Users/*/.testeur_pas_compte /c/Users/*/.testeur_pas_compte; do
		[ -e "$p" ] && return 0
	done
	return 1
}
tdf_pas_compte && export TDF_SANS_PARTAGE=1
if [ -z "${TDF_PARTAGE_URL:-}" ]; then
	[ -n "${TDF_NO_UPDATE:-}" ] && [ -z "${TDF_MAJ_FAITE:-}" ] && TDF_PARTAGE_COUPE=1
	TDF_PARTAGE_URL="https://github.com/SplatchAFK/testeur_des_fous/releases/latest/download"
fi

tdf_partage_oui() {
	[ -z "$TDF_PARTAGE_COUPE" ] && [ -z "${TDF_SANS_PARTAGE:-}" ] || return 1
	[ "$(head -c1 "$DOSSIER/partage.txt" 2>/dev/null)" = 1 ]
}

tdf_partage_jour() {
	printf '%s' "$(( $(date -u +%s) / 86400 ))"
}

tdf_compter() {
	local j f liste="$DOSSIER/partage_jour.txt" envoi=""
	tdf_partage_oui || return 0
	j="$(date -u +%Y-%m-%d)"
	[ "$(head -1 "$liste" 2>/dev/null)" = "$j" ] || printf '%s\n' "$j" > "$liste" 2>/dev/null || return 0
	for f in "$@"; do
		case "$f" in
			v_[0-9]*_[0-9]*_[0-9]*) ;;
			*) grep -qx "$f" "$TDF_RACINE/moteur/compteurs.txt" 2>/dev/null || continue ;;
		esac
		grep -qx "$f" "$liste" 2>/dev/null && continue
		printf '%s\n' "$f" >> "$liste"
		envoi="$envoi $f"
	done
	[ -n "$envoi" ] || return 0
	(
		for f in $envoi; do
			if command -v curl >/dev/null 2>&1; then curl -fsSL -o /dev/null --max-time 3 "$TDF_PARTAGE_URL/c_$f.txt"
			elif command -v wget >/dev/null 2>&1; then wget -q -T 3 -O /dev/null "$TDF_PARTAGE_URL/c_$f.txt"; fi
		done
	) >/dev/null 2>&1 </dev/null &
}

tdf_partage_lancement() {
	local f="$DOSSIER/partage_lances.txt" j n=0 l
	[ -d "$DOSSIER" ] || return 0
	j="$(tdf_partage_jour)"
	l="$(head -1 "$f" 2>/dev/null)"
	[ "${l%% *}" = "$j" ] && n="${l#* }"
	case "$n" in ''|*[!0-9]*) n=0 ;; esac
	printf '%s %s\n' "$j" "$((n + 1))" > "$f" 2>/dev/null
}

tdf_partage_env() {
	local l=() s c o
	if [ "$(uname -s 2>/dev/null)" = Darwin ]; then l+=(os_macos)
	elif grep -qi microsoft /proc/version 2>/dev/null; then l+=(os_wsl)
	else l+=(os_linux); fi
	{ [ -d /goinfre ] || [ -d /sgoinfre ]; } && l+=(os_42)
	s="$(basename "${SHELL:-}")"
	case "$s" in zsh|bash) l+=("shell_$s") ;; *) l+=(shell_autre) ;; esac
	c="$(cc --version 2>/dev/null | head -3)"
	case "$c" in *clang*) l+=(cc_clang) ;; *gcc*|*GCC*|*"Free Software"*) l+=(cc_gcc) ;; *) l+=(cc_autre) ;; esac
	[ -n "${TDF_NORME_ABSENTE:-}" ] && l+=(norminette_absente)
	o="$DOSSIER/options_test.txt"
	for s in sans_anim sans_histoire auto pousse; do grep -q "^$s=1" "$o" 2>/dev/null && l+=("reg_$s"); done
	[ "$(head -c1 "$DOSSIER/couleurs.txt" 2>/dev/null)" = 1 ] && l+=(reg_daltonien)
	tdf_compter "${l[@]}"
}

tdf_partage_avant() {
	local l=() n j d f="$DOSSIER/partage_dernier.txt"
	tdf_partage_oui || return 0
	grep -qx accord "$DOSSIER/partage_jour.txt" 2>/dev/null && [ "$(head -1 "$DOSSIER/partage_jour.txt" 2>/dev/null)" = "$(date -u +%Y-%m-%d)" ] || {
		j="$(tdf_partage_jour)"
		d="$(head -1 "$f" 2>/dev/null)"
		case "$d" in ''|*[!0-9]*) d="" ;; esac
		if [ -z "$d" ]; then
			grep -q '^R ' "$DOSSIER/stats.txt" 2>/dev/null || l+=(nouveau)
		elif [ "$d" -lt "$j" ]; then
			[ "$d" -eq $((j - 1)) ] && l+=(retour_j1)
			[ "$d" -le $((j - 7)) ] && l+=(retour_j7)
		fi
		printf '%s\n' "$j" > "$f" 2>/dev/null
		tdf_compter accord ${l[@]+"${l[@]}"} "v_$(printf '%s' "$TDF_VERSION" | tr '.' '_')"
		tdf_partage_env
		l=()
	}
	n="$(head -1 "$DOSSIER/partage_lances.txt" 2>/dev/null)"
	n="${n#* }"
	case "$n" in ''|*[!0-9]*) n=0 ;; esac
	[ "$n" -ge 2 ] && l+=(lance_2)
	[ "$n" -ge 6 ] && l+=(lance_6)
	n="${TDF_LANGUE_N:-}"
	case "$n" in [0-7]) l+=("langue_${TDF_CODES[$n]}") ;; esac
	[ "${INTERFACE:-}" = texte ] && l+=(interface_texte)
	[ "${TDF_CLI:-0}" = 1 ] && l+=(cmd_tdf)
	tdf_compter ${l[@]+"${l[@]}"}
}

tdf_partage_type() {
	case "$1" in
		FAUX|WRONG) echo faux ;;
		CRASH) echo crash ;;
		FUITE|LEAK) echo fuite ;;
		UB) echo ub ;;
		BOUCLE|LOOP|TIMEOUT) echo boucle ;;
		COMPIL|BUILD) echo compil ;;
		ABSENT|MISSING) echo absent ;;
		KO) echo ko ;;
		ECHEC) echo echec ;;
		*) echo autre ;;
	esac
}

tdf_partage_apres() {
	local m="$1" debut="$2" corr="$3" l=() s t mod a b nom p
	tdf_partage_oui || return 0
	[ "$m" = exam ] || [ "$m" = libft ] || [ "$m" = printf ] || [ "$m" = gnl ] || [ "$m" = push_swap ] || return 0
	l+=("mod_$m")
	case " ${SUITE[*]:-} " in *" --banque "*) l+=(mode_banque) ;; esac
	case " ${SUITE[*]:-} " in *" --debug "*) l+=(mode_debug) ;; esac
	case " ${SUITE[*]:-} " in *" --valgrind "*) l+=(mode_valgrind) ;; esac
	case " ${SUITE[*]:-} " in *" --audit "*) l+=(mode_audit) ;; esac
	if [ "$corr" = 1 ]; then
		tdf_compter "${l[@]}" mode_correction
		return 0
	fi
	while read -r s t mod a b; do
		case "$t" in ''|*[!0-9]*) continue ;; esac
		[ "$t" -ge "$debut" ] || continue
		case "$s" in
			V) [ "$mod" = examblanc ] && l+=(mode_examblanc) ;;
			R)
				case "$a$b" in *[!0-9]*|'') continue ;; esac
				[ "$b" -gt 0 ] || continue
				p=$((a * 100 / b))
				if [ "$p" -ge 100 ]; then p=100
				elif [ "$p" -ge 75 ]; then p=75
				elif [ "$p" -ge 50 ]; then p=50
				elif [ "$p" -ge 25 ]; then p=25
				else p=0; fi
				l+=("${mod}_p$p")
				;;
			K)
				nom="$a"
				[ "$mod" = printf ] && case "$nom" in X) nom=xmaj ;; %) nom=pourcent ;; esac
				l+=("k_${mod}_$nom" "kt_$(tdf_partage_type "$b")")
				;;
			D)
				case "$a" in ''|*[!0-9]*) continue ;; esac
				if [ "$a" -lt 60 ]; then l+=(duree_1)
				elif [ "$a" -lt 300 ]; then l+=(duree_5)
				elif [ "$a" -lt 900 ]; then l+=(duree_15)
				else l+=(duree_30); fi
				;;
		esac
	done < <(grep '^[RKDV] ' "$DOSSIER/stats.txt" 2>/dev/null | tail -400)
	tdf_compter "${l[@]}"
}
