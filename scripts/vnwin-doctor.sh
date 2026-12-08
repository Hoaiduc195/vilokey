#!/usr/bin/env bash
# vnwin-doctor: Self-diagnostic & troubleshooting tool for fcitx5-vnwin on Arch Linux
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

printf "${BOLD}=== Kiểm tra hệ thống fcitx5-vnwin (VNWin Doctor) ===${NC}\n\n"

# 1. Check fcitx5 binary
if command -v fcitx5 >/dev/null 2>&1; then
    pass "Fcitx5 đã được cài đặt ($(fcitx5 --version 2>/dev/null || echo 'installed'))"
else
    fail "Chưa cài đặt fcitx5 -> Chạy: sudo pacman -S fcitx5 fcitx5-configtool fcitx5-gtk fcitx5-qt"
fi

# 2. Check libvnwin.so
addon_found=""
for p in /usr/lib/fcitx5/libvnwin.so /usr/lib64/fcitx5/libvnwin.so /usr/local/lib/fcitx5/libvnwin.so; do
    if [[ -f "$p" ]]; then
        addon_found="$p"
        break
    fi
done
if [[ -n "${addon_found}" ]]; then
    pass "Thư viện addon VNWin: ${addon_found}"
else
    fail "Không tìm thấy libvnwin.so trong /usr/lib/fcitx5 -> Hãy chạy ./install-arch.sh"
fi

# 3. Check Fcitx5 addon & inputmethod descriptors
if [[ -f /usr/share/fcitx5/addon/vnwin.conf && -f /usr/share/fcitx5/inputmethod/vnwin.conf ]]; then
    pass "File cấu hình addon & inputmethod của VNWin đầy đủ"
else
    fail "Thiếu /usr/share/fcitx5/{addon,inputmethod}/vnwin.conf"
fi

# 4. Check icons (VN crimson + EN blue badges)
if [[ -f /usr/share/icons/hicolor/scalable/apps/fcitx-vnwin.svg && \
      -f /usr/share/icons/hicolor/scalable/apps/org.fcitx.Fcitx5.fcitx-vnwin.svg && \
      -f /usr/share/icons/hicolor/scalable/apps/fcitx-vnwin-en.svg && \
      -f /usr/share/icons/hicolor/scalable/apps/org.fcitx.Fcitx5.fcitx-vnwin-en.svg ]]; then
    pass "Bộ icon khay hệ thống (VN đỏ / EN xanh kiểu UniKey Windows) đã cài đặt"
else
    warn "Chưa đủ bộ icon fcitx-vnwin{,-en}.svg trong /usr/share/icons/hicolor/scalable/apps"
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
    if grep -q "Name=vnwin" "${profile_file}"; then
        pass "Bộ gõ 'vnwin' đã được kích hoạt trong ${profile_file}"
    else
        warn "Bộ gõ 'vnwin' chưa có trong ${profile_file} -> Chạy scripts/setup-arch.sh hoặc thêm trong fcitx5-configtool"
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
fi

# 9. Live engine self-test via vnwin-sim
if command -v vnwin-sim >/dev/null 2>&1; then
    sim_telex="$(vnwin-sim 'Chaof Arch Linux!')"
    sim_vni="$(vnwin-sim --vni 'Tie6ng1 Vie6t5')"
    if [[ "${sim_telex}" == "Chào Arch Linux!" && "${sim_vni}" == "Tiếng Việt" ]]; then
        pass "Kiểm thử lõi gõ trực tiếp (vnwin-sim): Telex & VNI hoạt động chuẩn xác"
    else
        fail "Kết quả vnwin-sim không khớp (Telex='${sim_telex}', VNI='${sim_vni}')"
    fi
else
    warn "Chưa tìm thấy công cụ vnwin-sim trong PATH"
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
