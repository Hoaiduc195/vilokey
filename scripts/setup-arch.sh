#!/usr/bin/env bash
# setup-arch.sh: Cấu hình tự động Fcitx5 + ViloKey giống hệt Windows (UniKey/EVKey) trên Arch Linux
set -euo pipefail

HOTKEY_MODE="windows"   # windows (Ctrl+Shift + Alt+Z) | ctrl-shift | alt-z | ctrl-space
INPUT_METHOD="Telex"    # Telex | VNI
MODERN_TONE="True"      # True (hoà, thuỷ) | False (hòa, thủy)
WRITE_ENV="true"
START_DAEMON="true"

usage() {
    cat <<'EOF'
Cách dùng: ./scripts/setup-arch.sh [tùy chọn]

Tùy chọn:
  --hotkey <chế độ>   Phím tắt chuyển Anh/Việt:
                        windows     (Mặc định) Cả Ctrl+Shift VÀ Alt+Z giống Windows, giữ Ctrl+Space cho IDE/VS Code
                        ctrl-shift  Chỉ dùng Ctrl+Shift
                        alt-z       Chỉ dùng Alt+Z
                        ctrl-space  Giữ mặc định Ctrl+Space của Fcitx5
  --method <kiểu>     Kiểu gõ: telex (mặc định) hoặc vni
  --classic-tone      Dùng dấu kiểu cũ (hòa, thủy) thay vì kiểu mới (hoà, thuỷ)
  --no-env            Không ghi file biến môi trường (~/.config/environment.d, ~/.xprofile, *-flags.conf)
  --no-start          Không tự khởi động lại tiến trình fcitx5 sau khi cấu hình
  -h, --help          Hiển thị trợ giúp
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --hotkey)
            HOTKEY_MODE="${2:-windows}"
            shift 2
            ;;
        --method)
            m="${2:-telex}"
            if [[ "${m,,}" == "vni" ]]; then
                INPUT_METHOD="VNI"
            else
                INPUT_METHOD="Telex"
            fi
            shift 2
            ;;
        --classic-tone)
            MODERN_TONE="False"
            shift
            ;;
        --no-env)
            WRITE_ENV="false"
            shift
            ;;
        --no-start)
            START_DAEMON="false"
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Tùy chọn không hợp lệ: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
FCITX_DIR="${CONFIG_HOME}/fcitx5"
FCITX_CONF_DIR="${FCITX_DIR}/conf"
STAMP="$(date +%Y%m%d-%H%M%S)"

mkdir -p "${FCITX_CONF_DIR}"

# Quan trọng: Dừng tạm fcitx5 trước khi ghi profile/config để tránh daemon ghi đè cấu hình cũ khi thoát
if pgrep -x fcitx5 >/dev/null 2>&1; then
    echo "[*] Tạm dừng fcitx5 để cập nhật cấu hình an toàn..."
    if command -v fcitx5-remote >/dev/null 2>&1; then
        fcitx5-remote -e >/dev/null 2>&1 || true
    fi
    pkill -x fcitx5 >/dev/null 2>&1 || true
    for _ in {1..15}; do
        pgrep -x fcitx5 >/dev/null 2>&1 || break
        sleep 0.1
    done
fi

backup_if_exists() {
    local f="$1"
    if [[ -f "$f" ]]; then
        cp -a "$f" "${f}.bak.${STAMP}"
        echo "[*] Đã sao lưu: ${f}.bak.${STAMP}"
    fi
}

# 1. Ghi cấu hình riêng của addon ViloKey (~/.config/fcitx5/conf/vilokey.conf)
backup_if_exists "${FCITX_CONF_DIR}/vilokey.conf"
cat > "${FCITX_CONF_DIR}/vilokey.conf" <<EOF
# ViloKey (Windows-like Vietnamese Input Method)
InputMethod=${INPUT_METHOD}
ModernTone=${MODERN_TONE}
FreeToneMarking=True
SpellCheck=True
AutoRestore=True
StandaloneW=True
BracketShortcut=False
OutputMode=Auto
BackspaceDelayMs=0
EOF
echo "[+] Đã cấu hình ViloKey (${INPUT_METHOD}, ModernTone=${MODERN_TONE})"

# 2. Ghi danh sách bộ gõ (~/.config/fcitx5/profile): English (US) + ViloKey
backup_if_exists "${FCITX_DIR}/profile"
cat > "${FCITX_DIR}/profile" <<'EOF'
[Groups/0]
# Group Name
Name=Default
# Layout
Default Layout=us
# Default Input Method
DefaultIM=vilokey

[Groups/0/Items/0]
# Name
Name=keyboard-us
# Layout
Layout=

[Groups/0/Items/1]
# Name
Name=vilokey
# Layout
Layout=

[GroupOrder]
0=Default
EOF
echo "[+] Đã kích hoạt bộ gõ English (US) + Tiếng Việt (ViloKey) trong ${FCITX_DIR}/profile"

# 3. Ghi cấu hình phím tắt chuyển bộ gõ kiểu Windows (~/.config/fcitx5/config)
backup_if_exists "${FCITX_DIR}/config"

trigger_block=""
case "${HOTKEY_MODE}" in
    windows)
        trigger_block=$'0=Control+Shift_L\n1=Control+Shift_R\n2=Shift+Control_L\n3=Shift+Control_R\n4=Alt+z\n5=Alt+Z'
        ;;
    ctrl-shift)
        trigger_block=$'0=Control+Shift_L\n1=Control+Shift_R\n2=Shift+Control_L\n3=Shift+Control_R'
        ;;
    alt-z)
        trigger_block=$'0=Alt+z\n1=Alt+Z'
        ;;
    ctrl-space)
        trigger_block=$'0=Control+space'
        ;;
    *)
        echo "Chế độ phím tắt không hợp lệ: ${HOTKEY_MODE}" >&2
        exit 1
        ;;
esac

cat > "${FCITX_DIR}/config" <<EOF
[Hotkey]
# Phím tắt xoay vòng giữa English (US) và Tiếng Việt (ViloKey) giống Windows
EnumerateWithTriggerKeys=True
EnumerateSkipFirst=False
ModifierOnlyKeyTimeout=250

[Hotkey/TriggerKeys]
${trigger_block}

[Hotkey/EnumerateForwardKeys]
${trigger_block}

[Hotkey/ActivateKeys]

[Hotkey/DeactivateKeys]

[Hotkey/PrevPage]
0=Up

[Hotkey/NextPage]
0=Down

[Behavior]
# Mặc định bật sẵn trạng thái gõ hoặc nhớ theo từng cửa sổ giống Windows
ActiveByDefault=True
ShareInputState=No
PreeditEnabledByDefault=False
ShowInputMethodInformation=True
showInputMethodInformationWhenFocusIn=False
CompactInputMethodInformation=True
ShowFirstInputMethodInformation=True
EOF
echo "[+] Đã cấu hình phím tắt chuyển Anh/Việt (${HOTKEY_MODE}) trong ${FCITX_DIR}/config"

# 4. Thiết lập biến môi trường cho Wayland / X11 / Kitty / Electron / Chrome
append_line_if_missing() {
    local file="$1"
    local pattern="$2"
    local line="$3"
    mkdir -p "$(dirname "$file")"
    touch "$file"
    if ! grep -qF "$pattern" "$file" 2>/dev/null; then
        printf "%s\n" "$line" >> "$file"
    fi
}

if [[ "${WRITE_ENV}" == "true" ]]; then
    # 4a. systemd environment.d (chuẩn cho Wayland / KDE Plasma / GNOME / Hyprland / Sway trên Arch)
    ENV_D_FILE="${CONFIG_HOME}/environment.d/fcitx5-vilokey.conf"
    mkdir -p "$(dirname "${ENV_D_FILE}")"
    cat > "${ENV_D_FILE}" <<'EOF'
XMODIFIERS=@im=fcitx
QT_IM_MODULE=fcitx
SDL_IM_MODULE=fcitx
GLFW_IM_MODULE=ibus
EOF
    echo "[+] Đã ghi biến môi trường Wayland/systemd tại ${ENV_D_FILE}"

    # 4b. ~/.xprofile cho phiên X11 (i3, XFCE, Cinnamon, BSPWM, DWM...)
    XPROFILE="$HOME/.xprofile"
    append_line_if_missing "${XPROFILE}" "XMODIFIERS=@im=fcitx" 'export XMODIFIERS="@im=fcitx"'
    append_line_if_missing "${XPROFILE}" "QT_IM_MODULE=fcitx"   'export QT_IM_MODULE="fcitx"'
    append_line_if_missing "${XPROFILE}" "GTK_IM_MODULE=fcitx"  'if [ "${XDG_SESSION_TYPE:-x11}" = "x11" ]; then export GTK_IM_MODULE="fcitx"; fi'
    append_line_if_missing "${XPROFILE}" "GLFW_IM_MODULE=ibus"  'export GLFW_IM_MODULE="ibus"'
    echo "[+] Đã cập nhật ~/.xprofile cho X11 & Kitty terminal"

    # 4c. Hỗ trợ gõ tiếng Việt mượt trên Wayland cho Electron / VS Code / Discord / Chromium / Brave
    if [[ "${XDG_SESSION_TYPE:-}" == "wayland" || -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" || -n "${SWAYSOCK:-}" ]]; then
        for flag_file in \
            "${CONFIG_HOME}/electron-flags.conf" \
            "${CONFIG_HOME}/code-flags.conf" \
            "${CONFIG_HOME}/chromium-flags.conf" \
            "${CONFIG_HOME}/brave-flags.conf" \
            "${CONFIG_HOME}/chrome-flags.conf"; do
            append_line_if_missing "${flag_file}" "--ozone-platform-hint=auto" "--ozone-platform-hint=auto"
            append_line_if_missing "${flag_file}" "--enable-wayland-ime" "--enable-wayland-ime"
        done
        echo "[+] Đã bật cờ Wayland IME cho Electron / VS Code / Chrome / Brave"
    fi

    # 4d. Tự thêm exec-once = fcitx5 -d vào Hyprland nếu đang dùng Hyprland và chưa có
    HYPR_CONF="${CONFIG_HOME}/hypr/hyprland.conf"
    if [[ -f "${HYPR_CONF}" ]] && ! grep -qE 'exec(-once)?\s*=\s*fcitx5' "${HYPR_CONF}"; then
        printf "\n# Bộ gõ tiếng Việt kiểu Windows (fcitx5-vilokey)\nexec-once = fcitx5 -d\n" >> "${HYPR_CONF}"
        echo "[+] Đã thêm 'exec-once = fcitx5 -d' vào ${HYPR_CONF}"
    fi
fi

# 5. Khởi động lại fcitx5 nếu đang trong phiên đồ họa
if [[ "${START_DAEMON}" == "true" ]]; then
    if [[ -n "${DISPLAY:-}" || -n "${WAYLAND_DISPLAY:-}" ]]; then
        echo "[*] Đang khởi động fcitx5..."
        nohup fcitx5 -rd >/dev/null 2>&1 &
        sleep 0.5
        echo "[+] Fcitx5 đã sẵn sàng!"
    else
        echo "[i] Không phát hiện DISPLAY/WAYLAND_DISPLAY (đang ở SSH/TTY/container); fcitx5 sẽ tự chạy khi bạn đăng nhập GUI."
    fi
fi

cat <<EOF

====================================================================
  HOÀN TẤT CẤU HÌNH FCITX5-VILOKEY (GIỐNG HỆT WINDOWS TRÊN ARCH LINUX)
====================================================================
  - Kiểu gõ         : ${INPUT_METHOD} (Không gạch chân / No-Preedit)
  - Phím tắt đổi gõ : ${HOTKEY_MODE} (Mặc định: Ctrl+Shift hoặc Alt+Z)
  - Tự sửa tiếng Anh: BẬT (gõ arch, bash, windows, book, user... tự giữ nguyên)
  - Điều khiển CLI  : vilokey-ctl {status|toggle|vn|en|waybar}
  - Tự chẩn đoán    : vilokey-doctor

  Lưu ý trên KDE Plasma 6 (Wayland):
    Vào System Settings -> Keyboard -> Virtual Keyboard -> chọn "Fcitx 5".
  Lưu ý chung:
    Hãy Đăng xuất & Đăng nhập lại (Log out / Log in) 1 lần đầu tiên để các
    biến môi trường có hiệu lực trên toàn bộ ứng dụng!
====================================================================
EOF
