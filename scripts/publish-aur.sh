#!/usr/bin/env bash
# publish-aur.sh: Interactive 1-command publisher & updater for fcitx5-vilokey on AUR (aur.archlinux.org)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
AUR_SRC_DIR="${REPO_ROOT}/aur"
PKGNAME="fcitx5-vilokey"
AUR_SSH_KEY="${HOME}/.ssh/aur_ed25519"
SSH_CONFIG="${HOME}/.ssh/config"

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
BOLD='\033[1m'
NC='\033[0m'

printf "${BOLD}=== Công cụ Đẩy & Cập nhật '${PKGNAME}' lên Arch AUR (aur.archlinux.org) ===${NC}\n\n"

# Optional version bump: ./scripts/publish-aur.sh [new_pkgver]
if [[ -n "${1:-}" ]]; then
    NEW_VER="${1#v}"
    TARBALL_URL="https://github.com/Hoaiduc195/vilokey/archive/refs/tags/v${NEW_VER}.tar.gz"
    printf "${CYAN}[*] Đang tải và tính SHA-256 cho bản phát hành v%s...${NC}\n" "${NEW_VER}"
    NEW_SHA="$(curl -fsSL "${TARBALL_URL}" | sha256sum | awk '{print $1}')"
    if [[ -z "${NEW_SHA}" ]]; then
        echo "[!] Không tải được ${TARBALL_URL} (hãy chắc chắn bạn đã push tag v${NEW_VER} lên GitHub trước)." >&2
        exit 1
    fi
    sed -i "s/^pkgver=.*/pkgver=${NEW_VER}/" "${AUR_SRC_DIR}/PKGBUILD"
    sed -i "s/^pkgrel=.*/pkgrel=1/" "${AUR_SRC_DIR}/PKGBUILD"
    sed -i "s/^sha256sums=.*/sha256sums=('${NEW_SHA}')/" "${AUR_SRC_DIR}/PKGBUILD"
    if command -v makepkg >/dev/null 2>&1; then
        (cd "${AUR_SRC_DIR}" && makepkg --printsrcinfo > .SRCINFO)
    else
        sed -i "s/^\(\tpkgver = \).*/\1${NEW_VER}/" "${AUR_SRC_DIR}/.SRCINFO"
        sed -i "s/^\(\tpkgrel = \).*/\11/" "${AUR_SRC_DIR}/.SRCINFO"
        sed -i "s|^\(\tsource = \).*|\1${PKGNAME}-${NEW_VER}.tar.gz::https://github.com/Hoaiduc195/vilokey/archive/refs/tags/v${NEW_VER}.tar.gz|" "${AUR_SRC_DIR}/.SRCINFO"
        sed -i "s/^\(\tsha256sums = \).*/\1${NEW_SHA}/" "${AUR_SRC_DIR}/.SRCINFO"
    fi
    printf "${GREEN}[+] Đã cập nhật aur/PKGBUILD & aur/.SRCINFO lên v%s (sha256=%s)${NC}\n\n" "${NEW_VER}" "${NEW_SHA}"
fi

# 1. Ensure ~/.ssh/aur_ed25519 and ~/.ssh/config entry for aur.archlinux.org exist
mkdir -p "${HOME}/.ssh"
chmod 700 "${HOME}/.ssh"

if [[ ! -f "${AUR_SSH_KEY}" ]]; then
    printf "${CYAN}[1/4] Đang tạo khóa SSH Ed25519 dành riêng cho AUR tại %s...${NC}\n" "${AUR_SSH_KEY}"
    ssh-keygen -t ed25519 -C "aur@vilokey" -f "${AUR_SSH_KEY}" -N ""
fi

touch "${SSH_CONFIG}"
chmod 600 "${SSH_CONFIG}"
if ! grep -q "Host aur.archlinux.org" "${SSH_CONFIG}" 2>/dev/null; then
    printf "\nHost aur.archlinux.org\n  IdentityFile %s\n  User aur\n  IdentitiesOnly yes\n" "${AUR_SSH_KEY}" >> "${SSH_CONFIG}"
    printf "${GREEN}[+] Đã cấu hình Host aur.archlinux.org trong %s${NC}\n" "${SSH_CONFIG}"
fi

# 2. Verify SSH authentication with aur.archlinux.org
printf "\n${CYAN}[2/4] Đang kiểm tra kết nối SSH tới aur@aur.archlinux.org...${NC}\n"
check_aur_ssh() {
    local out
    out="$(ssh -o StrictHostKeyChecking=accept-new -o ConnectTimeout=10 -T aur@aur.archlinux.org 2>&1 || true)"
    if [[ "${out}" == *"Welcome to AUR"* || "${out}" == *"interactive shell is disabled"* ]]; then
        printf "${GREEN}[+] Xác thực AUR thành công!${NC}\n"
        return 0
    fi
    return 1
}

if ! check_aur_ssh; then
    printf "\n${YELLOW}======================================================================${NC}\n"
    printf "${BOLD}BẠN CẦN DÁN KHÓA SSH NÀY VÀO TÀI KHOẢN AUR (CHỈ LÀM 1 LẦN DUY NHẤT):${NC}\n"
    printf "  1. Đăng ký / Đăng nhập tại: ${CYAN}https://aur.archlinux.org/register${NC}\n"
    printf "  2. Vào mục ${BOLD}My Account${NC} -> ô ${BOLD}SSH Public Key${NC}, dán toàn bộ dòng dưới đây:\n\n"
    printf "${GREEN}%s${NC}\n\n" "$(cat "${AUR_SSH_KEY}.pub")"
    printf "  3. Kéo xuống cuối trang, nhập mật khẩu AUR và bấm ${BOLD}Update${NC}.\n"
    printf "${YELLOW}======================================================================${NC}\n"
    read -r -p "Sau khi đã bấm Update trên web AUR, nhấn [Enter] tại đây để tiếp tục... " _
    if ! check_aur_ssh; then
        echo "[!] Xác thực SSH với aur@aur.archlinux.org vẫn chưa thành công. Vui lòng kiểm tra lại SSH Public Key trên tài khoản AUR." >&2
        exit 1
    fi
fi

# 3. Clone AUR git repository, copy strictly PKGBUILD + .SRCINFO, and push to master
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

printf "\n${CYAN}[3/4] Đang clone ssh://aur@aur.archlinux.org/%s.git...${NC}\n" "${PKGNAME}"
git clone "ssh://aur@aur.archlinux.org/${PKGNAME}.git" "${WORK_DIR}/${PKGNAME}"

cd "${WORK_DIR}/${PKGNAME}"
# AUR uses branch 'master' by convention
git checkout -B master 2>/dev/null || true

cp "${AUR_SRC_DIR}/PKGBUILD" ./PKGBUILD
cp "${AUR_SRC_DIR}/.SRCINFO" ./.SRCINFO

PKGVER="$(awk -F= '/^pkgver=/{print $2}' ./PKGBUILD)"
PKGREL="$(awk -F= '/^pkgrel=/{print $2}' ./PKGBUILD)"

git add PKGBUILD .SRCINFO
if git diff --cached --quiet; then
    printf "${YELLOW}[i] Gói %s %s-%s trên AUR đã ở phiên bản mới nhất, không có thay đổi nào cần push.${NC}\n" "${PKGNAME}" "${PKGVER}" "${PKGREL}"
    exit 0
fi

git commit -m "fcitx5-vilokey ${PKGVER}-${PKGREL}"

printf "\n${CYAN}[4/4] Đang push gói %s (%s-%s) lên AUR...${NC}\n" "${PKGNAME}" "${PKGVER}" "${PKGREL}"
git push -u origin master

printf "\n${GREEN}======================================================================${NC}\n"
printf "${BOLD}🎉 ĐÃ PUSH THÀNH CÔNG LÊN ARCH USER REPOSITORY (AUR)!${NC}\n"
printf "  - Trang gói AUR : https://aur.archlinux.org/packages/%s\n" "${PKGNAME}"
printf "  - Cài bằng yay  : ${BOLD}yay -S %s${NC}\n" "${PKGNAME}"
printf "  - Cài bằng paru : ${BOLD}paru -S %s${NC}\n" "${PKGNAME}"
printf "${GREEN}======================================================================${NC}\n"
