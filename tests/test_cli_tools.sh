#!/usr/bin/env bash
# End-to-end automated verification for vilokey-sim, vilokey-ctl, and vilokey-doctor
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
SIM_BIN="${1:-${REPO_ROOT}/build/vilokey-sim}"
SIM_BIN="$(cd "$(dirname "${SIM_BIN}")" && pwd)/$(basename "${SIM_BIN}")"
WORK_ROOT="${2:-${REPO_ROOT}/build/cli_test_sandbox}"

CTL_SH="${REPO_ROOT}/scripts/vilokey-ctl.sh"
DOC_SH="${REPO_ROOT}/scripts/vilokey-doctor.sh"

checks=0
assert_eq() {
    local actual="$1"
    local expected="$2"
    local label="$3"
    ((checks++)) || true
    if [[ "${actual}" != "${expected}" ]]; then
        printf "FAIL [%s]: expected '%s', got '%s'\n" "${label}" "${expected}" "${actual}" >&2
        exit 1
    fi
}

assert_contains() {
    local haystack="$1"
    local needle="$2"
    local label="$3"
    ((checks++)) || true
    if [[ "${haystack}" != *"${needle}"* ]]; then
        printf "FAIL [%s]: expected output to contain '%s', got:\n%s\n" "${label}" "${needle}" "${haystack}" >&2
        exit 1
    fi
}

# Prepare clean isolated sandbox inside build dir
rm -rf "${WORK_ROOT}"
mkdir -p "${WORK_ROOT}/bin" "${WORK_ROOT}/xdg" "${WORK_ROOT}/prefix/lib/fcitx5" \
         "${WORK_ROOT}/prefix/share/fcitx5/addon" "${WORK_ROOT}/prefix/share/fcitx5/inputmethod" \
         "${WORK_ROOT}/prefix/share/icons/hicolor/scalable/apps"

ln -sf "${SIM_BIN}" "${WORK_ROOT}/bin/vilokey-sim"

# 1. Verify vilokey-sim CLI flags & stdin mode
assert_eq "$("${SIM_BIN}" "Chaof Arch Linux!")" "Chào Arch Linux!" "sim telex basic"
assert_eq "$("${SIM_BIN}" --vni "Tie6ng1 Vie6t5")" "Tiếng Việt" "sim vni basic"
assert_eq "$("${SIM_BIN}" "hoas")" "hoá" "sim modern tone default"
assert_eq "$("${SIM_BIN}" --classic "hoas")" "hóa" "sim classic tone"
assert_eq "$("${SIM_BIN}" --quick "fari jas was FAIR JAS WAS")" "phải giá quá PHẢI GIÁ QUÁ" "sim quick consonant"
assert_eq "$("${SIM_BIN}" --allow-zfwj "zaayj vui zer")" "zậy vui zẻ" "sim allow-zfwj"
assert_eq "$("${SIM_BIN}" --macro "vn:Việt Nam" --macro "ko:không" "vn VN ko Ko KO!")" \
          "Việt Nam VIỆT NAM không Không KHÔNG!" "sim inline smart-case macro"
assert_eq "$("${SIM_BIN}" --macro-file "${REPO_ROOT}/data/vilokey-macros.sample.txt" "tphcm hn.")" \
          "Thành phố Hồ Chí Minh Hà Nội." "sim sample macro file on boundary"
assert_eq "$("${SIM_BIN}" --macro-file "${REPO_ROOT}/data/vilokey-macros.sample.txt" "hn")" \
          "hn" "sim macro does not expand before word boundary"
assert_eq "$(printf 'DDawks Lawks' | "${SIM_BIN}")" "Đắk Lắk" "sim stdin mode"
assert_eq "$(printf 'Sài Gofn' | "${SIM_BIN}")" "Sài Gòn" "sim stdin UTF-8 passthrough"

# Create a Windows CRLF + UTF-8 BOM ukmacro.txt fixture
UKMACRO_FIXTURE="${WORK_ROOT}/ukmacro_win.txt"
printf '\xEF\xBB\xBF; DO NOT DELETE THIS LINE***\r\nbtw:by the way\r\nurl=https://archlinux.org\r\n' > "${UKMACRO_FIXTURE}"
assert_eq "$("${SIM_BIN}" --macro-file "${UKMACRO_FIXTURE}" "btw BTW url ")" \
          "by the way BY THE WAY https://archlinux.org " "sim windows BOM+CRLF ukmacro"

# 2. Verify vilokey-ctl without running fcitx5 (OFF state)
export XDG_CONFIG_HOME="${WORK_ROOT}/xdg"
EMPTY_PATH="/usr/bin:/bin"

assert_eq "$(PATH="${WORK_ROOT}/bin:${EMPTY_PATH}" bash "${CTL_SH}" method status)" "Telex" "ctl default method"
assert_eq "$(PATH="${WORK_ROOT}/bin:${EMPTY_PATH}" bash "${CTL_SH}" method vni)" "VNI" "ctl switch to VNI"
assert_eq "$(PATH="${WORK_ROOT}/bin:${EMPTY_PATH}" bash "${CTL_SH}" method status)" "VNI" "ctl persisted VNI"
assert_eq "$(PATH="${WORK_ROOT}/bin:${EMPTY_PATH}" bash "${CTL_SH}" method toggle)" "Telex" "ctl toggle VNI->Telex"
assert_eq "$(PATH="${WORK_ROOT}/bin:${EMPTY_PATH}" bash "${CTL_SH}" method toggle)" "VNI" "ctl toggle Telex->VNI"

# Mock fcitx5-remote to verify VN / EN / toggle / waybar JSON states
MOCK_STATE_FILE="${WORK_ROOT}/mock_im_state"
printf 'vilokey' > "${MOCK_STATE_FILE}"
cat > "${WORK_ROOT}/bin/fcitx5-remote" <<EOF
#!/usr/bin/env bash
if [[ "\${1:-}" == "-n" ]]; then
    cat "${MOCK_STATE_FILE}"
elif [[ "\${1:-}" == "-s" ]]; then
    printf '%s' "\${2:-}" > "${MOCK_STATE_FILE}"
fi
EOF
chmod +x "${WORK_ROOT}/bin/fcitx5-remote"

export PATH="${WORK_ROOT}/bin:${PATH}"

assert_eq "$(bash "${CTL_SH}" status)" "VN" "ctl status VN"
waybar_vn="$(bash "${CTL_SH}" waybar)"
assert_contains "${waybar_vn}" '"text":"VN"' "waybar VN text"
assert_contains "${waybar_vn}" '"class":"vn"' "waybar VN class"
assert_contains "${waybar_vn}" 'ViloKey - VNI' "waybar VN tooltip method"

bash "${CTL_SH}" toggle
assert_eq "$(bash "${CTL_SH}" status)" "EN" "ctl toggle VN->EN"
waybar_en="$(bash "${CTL_SH}" waybar)"
assert_contains "${waybar_en}" '"text":"EN"' "waybar EN text"
assert_contains "${waybar_en}" '"class":"en"' "waybar EN class"

bash "${CTL_SH}" vn
assert_eq "$(bash "${CTL_SH}" status)" "VN" "ctl switch vn"
bash "${CTL_SH}" en
assert_eq "$(bash "${CTL_SH}" status)" "EN" "ctl switch en"

# Empty state -> OFF
printf '' > "${MOCK_STATE_FILE}"
assert_eq "$(bash "${CTL_SH}" status)" "OFF" "ctl status OFF"
assert_contains "$(bash "${CTL_SH}" waybar)" '"class":"off"' "waybar OFF class"

# 3. Verify vilokey-ctl macro management & backup/restore round-trip
bash "${CTL_SH}" macro add "khtn" "Khoa học Tự nhiên" >/dev/null
bash "${CTL_SH}" macro add "dhqg" "Đại học Quốc gia" >/dev/null
macro_list="$(bash "${CTL_SH}" macro list)"
assert_contains "${macro_list}" "khtn:Khoa học Tự nhiên" "ctl macro add 1"
assert_contains "${macro_list}" "dhqg:Đại học Quốc gia" "ctl macro add 2"

bash "${CTL_SH}" macro remove "khtn" >/dev/null
macro_list_after="$(bash "${CTL_SH}" macro list)"
if [[ "${macro_list_after}" == *"khtn:"* ]]; then
    echo "FAIL: macro khtn was not removed" >&2
    exit 1
fi
((checks++)) || true

bash "${CTL_SH}" macro import "${UKMACRO_FIXTURE}" >/dev/null
macro_list_imported="$(bash "${CTL_SH}" macro list)"
assert_contains "${macro_list_imported}" "btw:by the way" "ctl macro import btw"
assert_contains "${macro_list_imported}" "url=https://archlinux.org" "ctl macro import url"

# Verify vilokey-sim can consume the vilokey-ctl managed macro file directly
assert_eq "$("${SIM_BIN}" --macro-file "${XDG_CONFIG_HOME}/fcitx5/vilokey-macros.txt" "dhqg btw!")" \
          "Đại học Quốc gia by the way!" "ctl macro file consumed by vilokey-sim"

bash "${CTL_SH}" macro disable >/dev/null
assert_contains "$(cat "${XDG_CONFIG_HOME}/fcitx5/conf/vilokey.conf")" "EnableMacro=False" "ctl macro disable"
bash "${CTL_SH}" macro enable >/dev/null
assert_contains "$(cat "${XDG_CONFIG_HOME}/fcitx5/conf/vilokey.conf")" "EnableMacro=True" "ctl macro enable"

# Backup & restore round-trip
BACKUP_TAR="${WORK_ROOT}/vilokey-backup.tar.gz"
bash "${CTL_SH}" backup "${BACKUP_TAR}" >/dev/null
rm -rf "${XDG_CONFIG_HOME}/fcitx5"
if [[ -d "${XDG_CONFIG_HOME}/fcitx5" ]]; then
    echo "FAIL: fcitx5 config dir should be removed before restore" >&2
    exit 1
fi
bash "${CTL_SH}" restore "${BACKUP_TAR}" >/dev/null
assert_eq "$(bash "${CTL_SH}" method status)" "VNI" "ctl restore method VNI"
assert_contains "$(bash "${CTL_SH}" macro list)" "dhqg:Đại học Quốc gia" "ctl restore macros"

# Verify vilokey-ctl sim passthrough
assert_eq "$(bash "${CTL_SH}" sim "Xin chaof!")" "Xin chào!" "ctl sim passthrough"

# 4. Verify vilokey-doctor against staged prefix & macro validation
cat > "${WORK_ROOT}/bin/fcitx5" <<'EOF'
#!/usr/bin/env bash
echo "5.1.25"
EOF
chmod +x "${WORK_ROOT}/bin/fcitx5"

touch "${WORK_ROOT}/prefix/lib/fcitx5/libvilokey.so" \
      "${WORK_ROOT}/prefix/share/fcitx5/addon/vilokey.conf" \
      "${WORK_ROOT}/prefix/share/fcitx5/inputmethod/vilokey.conf" \
      "${WORK_ROOT}/prefix/share/icons/hicolor/scalable/apps/fcitx-vilokey.svg" \
      "${WORK_ROOT}/prefix/share/icons/hicolor/scalable/apps/org.fcitx.Fcitx5.fcitx-vilokey.svg" \
      "${WORK_ROOT}/prefix/share/icons/hicolor/scalable/apps/fcitx-vilokey-en.svg" \
      "${WORK_ROOT}/prefix/share/icons/hicolor/scalable/apps/org.fcitx.Fcitx5.fcitx-vilokey-en.svg"

printf '[Groups/0/Items/1]\nName=vilokey\n' > "${XDG_CONFIG_HOME}/fcitx5/profile"

doc_out="$(VILOKEY_PREFIX="${WORK_ROOT}/prefix" XMODIFIERS="@im=fcitx" XDG_SESSION_TYPE="wayland" bash "${DOC_SH}")"
assert_contains "${doc_out}" "0 lỗi." "doctor clean exit 0"
assert_contains "${doc_out}" "Hợp lệ" "doctor valid macro report"

# Inject malformed macro line and verify doctor warns with line number
printf 'invalid_macro_without_delimiter\n' >> "${XDG_CONFIG_HOME}/fcitx5/vilokey-macros.txt"
doc_warn_out="$(VILOKEY_PREFIX="${WORK_ROOT}/prefix" bash "${DOC_SH}")"
assert_contains "${doc_warn_out}" "có dòng sai cú pháp" "doctor malformed macro warning"

rm -rf "${WORK_ROOT}"
printf "All %d CLI integration checks passed!\n" "${checks}"
