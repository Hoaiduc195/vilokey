#!/usr/bin/env bash
# install-arch.sh: Cài đặt trọn gói 1 lệnh bộ gõ tiếng Việt giống Windows (fcitx5-velokey) trên Arch Linux
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ "${EUID}" -eq 0 ]]; then
    echo "[!] Vui lòng KHÔNG chạy ./install-arch.sh bằng sudo/root (makepkg yêu cầu user thường và sẽ tự hỏi sudo khi cần)." >&2
    exit 1
fi

if ! command -v pacman >/dev/null 2>&1 || ! command -v makepkg >/dev/null 2>&1; then
    echo "[!] Script này dành cho Arch Linux (hoặc dẫn xuất dùng pacman/makepkg như EndeavourOS, Manjaro, CachyOS, Garuda)." >&2
    exit 1
fi

if [[ "${1:-}" == "--uninstall" ]]; then
    echo "[*] Đang gỡ cài đặt gói fcitx5-velokey..."
    sudo pacman -Rns fcitx5-velokey
    echo "[+] Đã gỡ cài đặt fcitx5-velokey."
    exit 0
fi

echo "=== [1/3] Cài đặt Fcitx5 và các gói phụ thuộc trên Arch Linux ==="
sudo pacman -S --needed \
    fcitx5 \
    fcitx5-configtool \
    fcitx5-gtk \
    fcitx5-qt \
    hicolor-icon-theme \
    cmake \
    extra-cmake-modules \
    base-devel

echo ""
echo "=== [2/3] Biên dịch, chạy kiểm thử (Unit + Exhaustive Tests) và cài đặt gói fcitx5-velokey ==="
(
    cd "${SCRIPT_DIR}/arch"
    makepkg -sif --needed
)

echo ""
echo "=== [3/3] Cấu hình tự động phím tắt Windows (Ctrl+Shift / Alt+Z) & môi trường ==="
bash "${SCRIPT_DIR}/scripts/setup-arch.sh" "$@"

echo ""
if command -v velokey-doctor >/dev/null 2>&1; then
    velokey-doctor || true
else
    bash "${SCRIPT_DIR}/scripts/velokey-doctor.sh" || true
fi
