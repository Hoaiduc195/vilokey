#!/usr/bin/env bash
# vilokey-ctl: Quick CLI controller, Telex/VNI switcher, UniKey macro manager, backup & Waybar helper
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: vilokey-ctl <command> [args]

Commands:
  status                         Print current input state ("VN", "EN", or "OFF")
  waybar                         Output JSON status for Waybar / Polybar custom module
  toggle                         Toggle between Vietnamese (vilokey) and English (keyboard-us)
  vn                             Switch to Vietnamese (vilokey)
  en                             Switch to English (keyboard-us)
  method [telex|vni|toggle|status]
                                 View or switch typing method between Telex and VNI
  macro list                     List user macros in ~/.config/fcitx5/vilokey-macros.txt
  macro add <key> <expansion>    Add or update a Smart-Case macro and enable macros
  macro remove <key>             Remove a macro trigger
  macro import <ukmacro.txt>     Import a Windows UniKey / EVKey macro file
  macro enable | disable         Enable or disable macro expansion in vilokey.conf
  backup <archive.tar.gz>        Backup Fcitx5 + ViloKey configuration & macros
  restore <archive.tar.gz>       Restore Fcitx5 + ViloKey configuration & macros
  sim [options] <keys>           Simulate typing through VnEngine (e.g. vilokey-ctl sim "Chaof Arch!")
  restart                        Restart fcitx5 daemon cleanly
EOF
}

CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
FCITX_DIR="${CONFIG_HOME}/fcitx5"
CONF_FILE="${FCITX_DIR}/conf/vilokey.conf"
MACRO_FILE="${FCITX_DIR}/vilokey-macros.txt"

notify_waybar() {
    if command -v pkill >/dev/null 2>&1; then
        pkill -RTMIN+8 waybar >/dev/null 2>&1 || true
    fi
}

reload_fcitx_if_running() {
    if command -v fcitx5-remote >/dev/null 2>&1 && pgrep -x fcitx5 >/dev/null 2>&1; then
        fcitx5-remote -r >/dev/null 2>&1 || true
    fi
    notify_waybar
}

set_conf_kv() {
    local key="$1"
    local val="$2"
    mkdir -p "$(dirname "${CONF_FILE}")"
    if [[ -f "${CONF_FILE}" ]]; then
        if grep -q "^${key}=" "${CONF_FILE}"; then
            sed -i "s|^${key}=.*|${key}=${val}|" "${CONF_FILE}"
        else
            printf "%s=%s\n" "${key}" "${val}" >> "${CONF_FILE}"
        fi
    else
        cat > "${CONF_FILE}" <<EOF
InputMethod=Telex
ModernTone=True
FreeToneMarking=True
SpellCheck=True
AutoRestore=True
${key}=${val}
EOF
    fi
    reload_fcitx_if_running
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
    elif [[ "${im}" == "vilokey" ]]; then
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
                printf '{"text":"VN","alt":"vn","class":"vn","tooltip":"Tiếng Việt (ViloKey - %s)"}\n' "${method}"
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
            fcitx5-remote -s vilokey
        fi
        notify_waybar
        ;;
    vn|vi)
        fcitx5-remote -s vilokey
        notify_waybar
        ;;
    en|us)
        fcitx5-remote -s keyboard-us
        notify_waybar
        ;;
    method)
        sub="${2:-status}"
        case "${sub,,}" in
            status)
                get_current_method
                ;;
            telex)
                set_conf_kv "InputMethod" "Telex"
                echo "Telex"
                ;;
            vni)
                set_conf_kv "InputMethod" "VNI"
                echo "VNI"
                ;;
            toggle)
                if [[ "$(get_current_method)" == "VNI" ]]; then
                    set_conf_kv "InputMethod" "Telex"
                    echo "Telex"
                else
                    set_conf_kv "InputMethod" "VNI"
                    echo "VNI"
                fi
                ;;
            *)
                echo "Unknown method: ${sub} (expected telex|vni|toggle|status)" >&2
                exit 1
                ;;
        esac
        ;;
    macro)
        sub="${2:-list}"
        mkdir -p "${FCITX_DIR}"
        case "${sub,,}" in
            list)
                if [[ -f "${MACRO_FILE}" ]]; then
                    grep -vE '^\s*([;#]|$)' "${MACRO_FILE}" || true
                fi
                ;;
            add)
                trig="${3:-}"
                shift 3 || true
                exp="$*"
                if [[ -z "${trig}" || -z "${exp}" ]]; then
                    echo "Usage: vilokey-ctl macro add <trigger> <expansion...>" >&2
                    exit 1
                fi
                touch "${MACRO_FILE}"
                # Remove existing trigger line if present
                tmp_f="${MACRO_FILE}.tmp.$$"
                grep -vE "^[[:space:]]*${trig}[[:space:]]*[:=]" "${MACRO_FILE}" > "${tmp_f}" || true
                printf "%s:%s\n" "${trig}" "${exp}" >> "${tmp_f}"
                mv "${tmp_f}" "${MACRO_FILE}"
                set_conf_kv "EnableMacro" "True"
                echo "Added macro: ${trig} -> ${exp}"
                ;;
            remove|rm|del)
                trig="${3:-}"
                if [[ -z "${trig}" ]]; then
                    echo "Usage: vilokey-ctl macro remove <trigger>" >&2
                    exit 1
                fi
                if [[ -f "${MACRO_FILE}" ]]; then
                    tmp_f="${MACRO_FILE}.tmp.$$"
                    grep -vE "^[[:space:]]*${trig}[[:space:]]*[:=]" "${MACRO_FILE}" > "${tmp_f}" || true
                    mv "${tmp_f}" "${MACRO_FILE}"
                    reload_fcitx_if_running
                fi
                echo "Removed macro: ${trig}"
                ;;
            import)
                src_f="${3:-}"
                if [[ -z "${src_f}" || ! -f "${src_f}" ]]; then
                    echo "Usage: vilokey-ctl macro import <ukmacro.txt>" >&2
                    exit 1
                fi
                touch "${MACRO_FILE}"
                # Strip UTF-8 BOM and CRLF, append non-comment macro definitions
                sed '1s/^\xEF\xBB\xBF//; s/\r$//' "${src_f}" | grep -vE '^\s*([;#]|$)' >> "${MACRO_FILE}" || true
                set_conf_kv "EnableMacro" "True"
                echo "Imported macros from ${src_f} into ${MACRO_FILE}"
                ;;
            enable|on)
                set_conf_kv "EnableMacro" "True"
                echo "Macros enabled"
                ;;
            disable|off)
                set_conf_kv "EnableMacro" "False"
                echo "Macros disabled"
                ;;
            *)
                echo "Unknown macro subcommand: ${sub}" >&2
                exit 1
                ;;
        esac
        ;;
    backup)
        out_tar="${2:-}"
        if [[ -z "${out_tar}" ]]; then
            echo "Usage: vilokey-ctl backup <archive.tar.gz>" >&2
            exit 1
        fi
        mkdir -p "${FCITX_DIR}"
        tar -C "${CONFIG_HOME}" -czf "${out_tar}" fcitx5
        echo "Backed up ${FCITX_DIR} to ${out_tar}"
        ;;
    restore)
        in_tar="${2:-}"
        if [[ -z "${in_tar}" || ! -f "${in_tar}" ]]; then
            echo "Usage: vilokey-ctl restore <archive.tar.gz>" >&2
            exit 1
        fi
        mkdir -p "${CONFIG_HOME}"
        tar -C "${CONFIG_HOME}" -xzf "${in_tar}"
        reload_fcitx_if_running
        echo "Restored configuration from ${in_tar}"
        ;;
    sim)
        shift
        if command -v vilokey-sim >/dev/null 2>&1; then
            exec vilokey-sim "$@"
        else
            echo "vilokey-sim binary not found in PATH" >&2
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
