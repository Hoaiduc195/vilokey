#!/usr/bin/env bash
# vnwin-ctl: Quick CLI controller & Waybar/Polybar helper for fcitx5-vnwin
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: vnwin-ctl <command>

Commands:
  status       Print current input state ("VN", "EN", or "OFF")
  waybar       Output JSON status for Waybar custom module
  toggle       Toggle between Vietnamese (vnwin) and English (keyboard-us)
  vn           Switch to Vietnamese (vnwin)
  en           Switch to English (keyboard-us)
  restart      Restart fcitx5 daemon cleanly
EOF
}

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

cmd="${1:-status}"

case "${cmd}" in
    status)
        get_current_im
        ;;
    waybar|--waybar|--json)
        state="$(get_current_im)"
        case "${state}" in
            VN)
                printf '{"text":"VN","alt":"vn","class":"vn","tooltip":"Tiếng Việt (VNWin - Kiểu Windows)"}\n'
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
