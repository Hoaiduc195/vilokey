#!/usr/bin/env bash
# vnwin-ctl: Quick CLI controller, Telex/VNI switcher, simulator & Waybar helper for fcitx5-vnwin
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: vnwin-ctl <command> [args]

Commands:
  status                  Print current input state ("VN", "EN", or "OFF")
  waybar                  Output JSON status for Waybar / Polybar custom module
  toggle                  Toggle between Vietnamese (vnwin) and English (keyboard-us)
  vn                      Switch to Vietnamese (vnwin)
  en                      Switch to English (keyboard-us)
  method [telex|vni|toggle|status]
                          View or switch typing method between Telex and VNI
  sim [options] <keys>    Simulate typing through VnEngine (e.g. vnwin-ctl sim "Chaof Arch!")
  restart                 Restart fcitx5 daemon cleanly
EOF
}

CONF_FILE="${XDG_CONFIG_HOME:-$HOME/.config}/fcitx5/conf/vnwin.conf"

get_current_im() {
    if ! command -v fcitx5-remote >/dev/null 2>&1; then
        echo "OFF"
        return
    fi
    local im
    im="$(fcitx5-remote -n 2>/dev/null || true)"
    if [[ -z "${im}" ]]; then
        echo "OFF"
    elif [[ "${im}" == "vnwin" ]]; then
        echo "VN"
    else
        echo "EN"
    fi
}

get_current_method() {
    if [[ -f "${CONF_FILE}" ]] && grep -qi '^InputMethod=VNI' "${CONF_FILE}"; then
        echo "VNI"
    else
        echo "Telex"
    fi
}

set_method() {
    local target="$1"
    mkdir -p "$(dirname "${CONF_FILE}")"
    if [[ -f "${CONF_FILE}" ]]; then
        if grep -q '^InputMethod=' "${CONF_FILE}"; then
            sed -i "s/^InputMethod=.*/InputMethod=${target}/" "${CONF_FILE}"
        else
            printf "InputMethod=%s\n" "${target}" >> "${CONF_FILE}"
        fi
    else
        cat > "${CONF_FILE}" <<EOF
InputMethod=${target}
ModernTone=True
FreeToneMarking=True
SpellCheck=True
AutoRestore=True
EOF
    fi
    if command -v fcitx5-remote >/dev/null 2>&1 && pgrep -x fcitx5 >/dev/null 2>&1; then
        fcitx5-remote -r >/dev/null 2>&1 || true
    fi
    echo "${target}"
}

cmd="${1:-status}"

case "${cmd}" in
    status)
        get_current_im
        ;;
    waybar|--waybar|--json)
        state="$(get_current_im)"
        method="$(get_current_method)"
        case "${state}" in
            VN)
                printf '{"text":"VN","alt":"vn","class":"vn","tooltip":"Tiếng Việt (VNWin - %s)"}\n' "${method}"
                ;;
            EN)
                printf '{"text":"EN","alt":"en","class":"en","tooltip":"English (US)"}\n'
                ;;
            *)
                printf '{"text":"--","alt":"off","class":"off","tooltip":"Fcitx5 chưa chạy"}\n'
                ;;
        esac
        ;;
    toggle)
        state="$(get_current_im)"
        if [[ "${state}" == "VN" ]]; then
            fcitx5-remote -s keyboard-us
        else
            fcitx5-remote -s vnwin
        fi
        ;;
    vn|vi)
        fcitx5-remote -s vnwin
        ;;
    en|us)
        fcitx5-remote -s keyboard-us
        ;;
    method)
        sub="${2:-status}"
        case "${sub,,}" in
            status)
                get_current_method
                ;;
            telex)
                set_method "Telex"
                ;;
            vni)
                set_method "VNI"
                ;;
            toggle)
                if [[ "$(get_current_method)" == "VNI" ]]; then
                    set_method "Telex"
                else
                    set_method "VNI"
                fi
                ;;
            *)
                echo "Unknown method: ${sub} (expected telex|vni|toggle|status)" >&2
                exit 1
                ;;
        esac
        ;;
    sim)
        shift
        if command -v vnwin-sim >/dev/null 2>&1; then
            exec vnwin-sim "$@"
        else
            echo "vnwin-sim binary not found in PATH" >&2
            exit 1
        fi
        ;;
    restart)
        fcitx5 -rd >/dev/null 2>&1 &
        ;;
    -h|--help|help)
        usage
        ;;
    *)
        echo "Unknown command: ${cmd}" >&2
        usage >&2
        exit 1
        ;;
esac
