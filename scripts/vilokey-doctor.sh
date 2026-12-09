#!/usr/bin/env bash
# vilokey-doctor: Self-diagnostic & troubleshooting tool for fcitx5-vilokey on Arch Linux
set -u

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
BOLD='\033[1m'
NC='\033[0m'

ok_count=0
warn_count=0
fail_count=0

pass() { printf "${GREEN}[OK]${NC}   %s\n" "$1"; ((ok_count++)) || true; }
warn() { printf "${YELLOW}[WARN]${NC} %s\n" "$1"; ((warn_count++)) || true; }
fail() { printf "${RED}[FAIL]${NC} %s\n" "$1"; ((fail_count++)) || true; }

printf "${BOLD}=== Kiểm tra hệ thống fcitx5-vilokey (ViloKey Doctor) ===${NC}\n\n"

# 1. Check fcitx5 binary
if command -v fcitx5 >/dev/null 2>&1; then
    pass "Fcitx5 đã được cài đặt ($(fcitx5 --version 2>/dev/null || echo 'installed'))"
else
    fail "Chưa cài đặt fcitx5 -> Chạy: sudo pacman -S fcitx5 fcitx5-configtool fcitx5-gtk fcitx5-qt"
fi

# 2. Check libvilokey.so
PREFIX_ROOT="${VILOKEY_PREFIX:-/usr}"
addon_found=""
for p in "${PREFIX_ROOT}/lib/fcitx5/libvilokey.so" "${PREFIX_ROOT}/lib64/fcitx5/libvilokey.so" /usr/lib/fcitx5/libvilokey.so /usr/lib64/fcitx5/libvilokey.so /usr/local/lib/fcitx5/libvilokey.so; do
    if [[ -f "$p" ]]; then
        addon_found="$p"
        break
    fi
done
if [[ -n "${addon_found}" ]]; then
    pass "Thư viện addon ViloKey: ${addon_found}"
else
    fail "Không tìm thấy libvilokey.so trong /usr/lib/fcitx5 -> Hãy chạy ./install-arch.sh"
fi

# 3. Check Fcitx5 addon & inputmethod descriptors
if [[ -f "${PREFIX_ROOT}/share/fcitx5/addon/vilokey.conf" && -f "${PREFIX_ROOT}/share/fcitx5/inputmethod/vilokey.conf" ]]; then
    pass "File cấu hình addon & inputmethod của ViloKey đầy đủ"
else
    fail "Thiếu ${PREFIX_ROOT}/share/fcitx5/{addon,inputmethod}/vilokey.conf"
fi

# 4. Check icons (VN crimson + EN blue badges)
icon_dir="${PREFIX_ROOT}/share/icons/hicolor/scalable/apps"
if [[ -f "${icon_dir}/fcitx-vilokey.svg" && \
      -f "${icon_dir}/org.fcitx.Fcitx5.fcitx-vilokey.svg" && \
      -f "${icon_dir}/fcitx-vilokey-en.svg" && \
      -f "${icon_dir}/org.fcitx.Fcitx5.fcitx-vilokey-en.svg" ]]; then
    pass "Bộ icon khay hệ thống (VN đỏ / EN xanh kiểu UniKey Windows) đã cài đặt"
else
    warn "Chưa đủ bộ icon fcitx-vilokey{,-en}.svg trong ${icon_dir}"
fi

# 5. Check Arch frontend modules (fcitx5-gtk / fcitx5-qt) if pacman exists
if command -v pacman >/dev/null 2>&1; then
    for pkg in fcitx5-gtk fcitx5-qt fcitx5-configtool; do
        if pacman -Qi "${pkg}" >/dev/null 2>&1; then
            pass "Gói hỗ trợ ${pkg} đã cài đặt"
        else
            warn "Nên cài thêm gói '${pkg}': sudo pacman -S --needed ${pkg}"
        fi
    done
fi

# 6. Check conflicting IME daemons (ibus / fcitx4)
if pgrep -x ibus-daemon >/dev/null 2>&1; then
    warn "ibus-daemon đang chạy song song và có thể xung đột với Fcitx5 -> Nên tắt IBus"
else
    pass "Không có xung đột từ ibus-daemon"
fi

# 7. Check user profile (~/.config/fcitx5/profile)
profile_file="${XDG_CONFIG_HOME:-$HOME/.config}/fcitx5/profile"
if [[ -f "${profile_file}" ]]; then
    if grep -q "Name=vilokey" "${profile_file}"; then
        pass "Bộ gõ 'vilokey' đã được kích hoạt trong ${profile_file}"
    else
        warn "Bộ gõ 'vilokey' chưa có trong ${profile_file} -> Chạy scripts/setup-arch.sh hoặc thêm trong fcitx5-configtool"
    fi
else
    warn "Chưa có file ${profile_file} -> Chạy scripts/setup-arch.sh để cấu hình tự động"
fi

# 8. Check session & environment variables
session_type="${XDG_SESSION_TYPE:-unknown}"
printf "\n${BOLD}Môi trường phiên làm việc:${NC} XDG_SESSION_TYPE=${session_type}, DESKTOP=${XDG_CURRENT_DESKTOP:-unknown}\n"

if [[ "${XMODIFIERS:-}" == *"@im=fcitx"* ]]; then
    pass "XMODIFIERS='${XMODIFIERS}'"
else
    warn "XMODIFIERS chưa đặt '@im=fcitx' (hiện tại: '${XMODIFIERS:-<trống>}') -> Cần đăng xuất/đăng nhập lại sau khi chạy setup-arch.sh"
fi

if [[ "${session_type}" == "wayland" ]]; then
    if [[ "${GTK_IM_MODULE:-}" == "fcitx" ]]; then
        warn "Trên Wayland hiện đại, không nên ép GTK_IM_MODULE=fcitx toàn cục (dùng giao thức Wayland text-input gốc mượt hơn)"
    else
        pass "Cấu hình GTK trên Wayland chuẩn (sử dụng Wayland text-input protocol)"
    fi

    # Electron / Chromium Wayland IME flags check
    cfg_home="${XDG_CONFIG_HOME:-$HOME/.config}"
    electron_ime_ok=0
    for ef in "${cfg_home}/electron-flags.conf" "${cfg_home}/code-flags.conf" "${cfg_home}/chromium-flags.conf"; do
        if [[ -f "${ef}" ]] && grep -qE -- '--enable-wayland-ime|--wayland-text-input-version' "${ef}"; then
            electron_ime_ok=1
            break
        fi
    done
    if [[ "${electron_ime_ok}" -eq 1 ]]; then
        pass "Đã cấu hình cờ Wayland IME cho ứng dụng Electron/VS Code/Chromium"
    else
        warn "Trên Wayland, nên thêm '--ozone-platform-hint=auto' và '--enable-wayland-ime' vào ~/.config/electron-flags.conf để gõ mượt trong VS Code / Discord"
    fi
fi

# 8b. Desktop-specific checks (KDE Plasma 6 Wayland & Hyprland)
cfg_home="${XDG_CONFIG_HOME:-$HOME/.config}"
desktop_lower="${XDG_CURRENT_DESKTOP:-}"
desktop_lower="${desktop_lower,,}"

if [[ "${desktop_lower}" == *"kde"* || -f "${cfg_home}/kwinrc" ]]; then
    if [[ -f "${cfg_home}/kwinrc" ]] && grep -qi "fcitx5" "${cfg_home}/kwinrc"; then
        pass "KDE Plasma (kwinrc): Đã chọn Virtual Keyboard = Fcitx 5"
    elif [[ "${session_type}" == "wayland" && "${desktop_lower}" == *"kde"* ]]; then
        warn "KDE Plasma Wayland: Nên vào System Settings -> Virtual Keyboard -> chọn 'Fcitx 5'"
    fi
fi

if [[ -n "${HYPRLAND_INSTANCE_SIGNATURE:-}" || -f "${cfg_home}/hypr/hyprland.conf" ]]; then
    if { [[ -f "${cfg_home}/hypr/hyprland.conf" ]] && grep -q "fcitx5" "${cfg_home}/hypr/hyprland.conf"; } || \
       [[ -f "${cfg_home}/autostart/org.fcitx.Fcitx5.desktop" ]]; then
        pass "Hyprland: Đã cấu hình tự khởi động fcitx5 (exec-once / autostart)"
    else
        warn "Hyprland: Nên thêm 'exec-once = fcitx5 -d' vào ~/.config/hypr/hyprland.conf"
    fi
fi

# 8c. User macro file syntax validation (~/.config/fcitx5/vilokey-macros.txt)
macro_file="${cfg_home}/fcitx5/vilokey-macros.txt"
if [[ -f "${macro_file}" ]]; then
    valid_macros=0
    bad_lines=""
    line_no=0
    while IFS= read -r raw_line || [[ -n "${raw_line}" ]]; do
        ((line_no++)) || true
        clean_line="${raw_line//$'\r'/}"
        if [[ "${line_no}" -eq 1 ]]; then
            clean_line="${clean_line#$'\xEF\xBB\xBF'}"
        fi
        trimmed="${clean_line#"${clean_line%%[![:space:]]*}"}"
        if [[ -z "${trimmed}" || "${trimmed}" == \;* || "${trimmed}" == \#* ]]; then
            continue
        fi
        if [[ "${trimmed}" =~ ^[^:=]+[[:space:]]*[:=][[:space:]]*.+$ ]]; then
            ((valid_macros++)) || true
        else
            bad_lines="${bad_lines:+${bad_lines}, }${line_no}"
        fi
    done < "${macro_file}"
    if [[ -z "${bad_lines}" ]]; then
        pass "Bảng gõ tắt (${macro_file}): Hợp lệ (${valid_macros} mục)"
    else
        warn "Bảng gõ tắt (${macro_file}) có dòng sai cú pháp (thiếu ':' hoặc '='): dòng ${bad_lines}"
    fi
fi

# 8d. Vietnamese font coverage check (fontconfig)
if command -v fc-list >/dev/null 2>&1; then
    vi_fonts="$(fc-list :lang=vi 2>/dev/null | wc -l || echo 0)"
    if [[ "${vi_fonts}" -gt 0 ]]; then
        pass "Font tiếng Việt (:lang=vi): Đã tìm thấy ${vi_fonts} font hỗ trợ đầy đủ dấu tiếng Việt"
    else
        warn "Chưa tìm thấy font hỗ trợ tiếng Việt đầy đủ -> Nên cài: sudo pacman -S noto-fonts ttf-dejavu"
    fi
fi

# 9. Live engine self-test via vilokey-sim
if command -v vilokey-sim >/dev/null 2>&1; then
    sim_telex="$(vilokey-sim 'Chaof Arch Linux!')"
    sim_vni="$(vilokey-sim --vni 'Tie6ng1 Vie6t5')"
    if [[ "${sim_telex}" == "Chào Arch Linux!" && "${sim_vni}" == "Tiếng Việt" ]]; then
        pass "Kiểm thử lõi gõ trực tiếp (vilokey-sim): Telex & VNI hoạt động chuẩn xác"
    else
        fail "Kết quả vilokey-sim không khớp (Telex='${sim_telex}', VNI='${sim_vni}')"
    fi
else
    warn "Chưa tìm thấy công cụ vilokey-sim trong PATH"
fi

# 10. Check live fcitx5 daemon
if pgrep -x fcitx5 >/dev/null 2>&1; then
    cur_im="$(fcitx5-remote -n 2>/dev/null || echo 'unknown')"
    pass "Tiến trình fcitx5 đang chạy (Bộ gõ hiện tại: ${cur_im})"
else
    warn "Tiến trình fcitx5 hiện chưa chạy (hoặc đang kiểm tra trong môi trường không có GUI). Khởi động bằng: fcitx5 -d"
fi

printf "\n${BOLD}Tổng kết:${NC} ${ok_count} OK, ${warn_count} cảnh báo, ${fail_count} lỗi.\n"
exit $(( fail_count > 0 ? 1 : 0 ))
