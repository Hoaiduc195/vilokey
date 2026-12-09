<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="assets/banner-light.svg">
  <img alt="VeloKey — Bộ gõ Tiếng Việt không gạch chân kiểu Windows cho Fcitx5" src="assets/banner-dark.svg" width="100%">
</picture>

<br>

**Bộ gõ Tiếng Việt C++20 siêu tốc, không gạch chân (`zero-preedit`) giống hệt UniKey / EVKey trên Windows dành cho Fcitx5 (Arch Linux, Wayland & X11).**

Không gạch chân preedit · **3,34 triệu phím/giây** (`constexpr` O(1) LUT) · Tự khôi phục Tiếng Anh & Code song ngữ · Mượt trên Chrome Omnibox, VS Code/Electron, JetBrains & GPU Terminal · Nhập trực tiếp `ukmacro.txt` từ Windows · Bảo vệ phím `WASD` khi chơi Game Steam/Proton

[![CI](https://github.com/Hoaiduc195/fcitx5-velokey/actions/workflows/ci.yml/badge.svg)](https://github.com/Hoaiduc195/fcitx5-velokey/actions/workflows/ci.yml)
[![Version](https://img.shields.io/badge/version-v0.3.0-e11d48.svg)](CHANGELOG.md)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg?logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Arch Linux](https://img.shields.io/badge/Arch%20Linux-Wayland%20%26%20X11-1793D1.svg?logo=archlinux&logoColor=white)](install-arch.sh)
[![Fcitx5](https://img.shields.io/badge/Fcitx5-5.0%2B-2563eb.svg)](src/velokey.h)
[![Throughput](https://img.shields.io/badge/throughput-3.34M%20keys%2Fs-f59e0b.svg)](tests/test_benchmark.cpp)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e.svg)](LICENSE)

**[English (`README.md`)](README.md)** · **Tiếng Việt**

[Cài đặt 1 lệnh](#cài-đặt-nhanh-bằng-1-lệnh) · [Vì sao chọn VeloKey?](#vì-sao-chọn-velokey) · [Gõ Song ngữ & Lập trình](#gõ-song-ngữ--ngữ-cảnh-lập-trình-thông-minh) · [Desktop & Waybar](#tích-hợp-desktop--waybar) · [Công cụ CLI](#công-cụ-dòng-lệnh-cli) · [Tùy chỉnh](#bảng-tùy-chỉnh-cấu-hình) · [Kiểm thử & Hiệu năng](#kiểm-thử--hiệu-năng)

</div>

---

## Vì sao chọn `VeloKey`?

Trên Windows, **UniKey** và **EVKey** mang lại cảm giác gõ tự nhiên tuyệt đối: chữ hiện trực tiếp vào ứng dụng **không có gạch chân (`no-preedit`)**, không nhảy con trỏ, không nuốt dấu cách trong IDE, và tự trả lại tiếng Anh khi gõ lẫn lệnh/code.

Trên Linux, các bộ gõ dùng `preedit` truyền thống thường làm hỏng gợi ý lệnh Terminal, nhấp nháy trong VS Code/Discord hoặc nhân đôi chữ (`toatoán`) trên thanh địa chỉ Chrome; trong khi các công cụ giả lập phím X11 `XTest` lại tê liệt trên **Wayland** (KDE Plasma 6, Hyprland, GNOME, Sway). **VeloKey (`fcitx5-velokey`)** giải quyết triệt để ngay tại tầng lõi Fcitx5:

| Tính năng | Bộ gõ Preedit truyền thống (`unikey` / `bamboo`) | Công cụ X11 `XTest` | **`VeloKey` (`fcitx5-velokey`)** |
| :--- | :---: | :---: | :---: |
| **Không gạch chân (`Zero-Preedit`)** | Không (có gạch chân) | Có | **Có (100% không gạch chân)** |
| **Chạy mượt trên cả Wayland & X11** | Có | Lỗi trên Wayland | **Có (Kiến trúc lai Wayland + X11)** |
| **Thanh địa chỉ Chrome/Brave & Electron (`VS Code`, `Discord`)** | Lỗi nhân đôi chữ / nhảy trỏ | Một phần | **Tự chuyển `FakeBackspace` (XKB `22`)** |
| **Bộ JetBrains IDEs (`CLion`, `IntelliJ`, `PyCharm`)** | Xung đột xóa bất đồng bộ | Chỉ XWayland | **Tự nhận diện & định tuyến an toàn** |
| **GPU Terminals (`Kitty`, `Alacritty`, `WezTerm`, `Foot`)** | Hỏng TUI / gợi ý lệnh | Chỉ X11 | **`FakeBackspace` gắn mã phím cứng `22`** |
| **Bảo vệ code (`snake_case`, `::`, `->`, `$VAR`, `.cpp`)** | Phải tắt/bật bộ gõ tay | Sửa chính tả cơ bản | **Ngữ cảnh lập trình sâu (58 đuôi file)** |
| **Phím tắt `Ctrl+Shift` / `Alt+Z` (giữ `Ctrl+Space` cho IDE)** | Tự chỉnh thủ công | Tự chỉnh thủ công | **Tự động thiết lập sẵn** |
| **Nhập trực tiếp file `ukmacro.txt` từ Windows (BOM + CRLF)** | Khác định dạng | Không | **`velokey-ctl macro import`** |
| **Tự bảo vệ phím `WASD` khi chơi Game Steam / Proton / Wine** | Chỉnh tay từng game | Không | **Tự động (`BypassWineAndGames`)** |
| **Tốc độ xử lý lõi (`constexpr` O(1) LUT)** | ~0,3–1,2 triệu phím/s | ~0,5 triệu phím/s | **3,34 triệu phím/s (`~299 ns/phím`)** |

---

## Cài đặt nhanh bằng 1 lệnh

### Arch Linux (CachyOS, EndeavourOS, Manjaro, Garuda)

Mở terminal dưới quyền **user thường** (lưu ý **không** thêm `sudo` ở đầu lệnh; `makepkg` sẽ tự hỏi mật khẩu khi cài gói hệ thống):

```bash
git clone https://github.com/Hoaiduc195/fcitx5-velokey.git
cd fcitx5-velokey
./install-arch.sh
```

Script `./install-arch.sh` tự động thực hiện trọn gói:
1. Cài đặt `fcitx5`, `fcitx5-configtool`, `fcitx5-gtk`, `fcitx5-qt`, `cmake`, `extra-cmake-modules`, `base-devel`.
2. Đóng gói bằng `makepkg`, chạy toàn bộ **9 bộ kiểm thử tự động** và cài gói `fcitx5-velokey` qua `pacman`.
3. Kích hoạt cặp bộ gõ **English (US)** + **Tiếng Việt (VeloKey)** với phím tắt **`Ctrl + Shift`** và **`Alt + Z`** (giải phóng `Ctrl + Space` cho VS Code / Neovim / JetBrains).
4. Ghi biến môi trường chuẩn cho Wayland/X11 và cờ Wayland IME cho Electron / VS Code / Chrome / Brave.
5. Chạy công cụ tự chẩn đoán `velokey-doctor`.

> [!IMPORTANT]
> **Hãy Đăng xuất và Đăng nhập lại (Log out / Log in) 1 lần đầu tiên** sau khi cài để toàn bộ ứng dụng nhận biến môi trường. Trên **KDE Plasma 6 (Wayland)**, vào **System Settings → Keyboard → Virtual Keyboard → chọn Fcitx 5**.

```bash
# Các tùy chọn cài đặt nhanh:
./install-arch.sh --method vni             # Cài đặt mặc định kiểu gõ VNI thay vì Telex
./install-arch.sh --classic-tone           # Dùng quy tắc dấu kiểu cũ (hòa, thủy) thay vì kiểu mới (hoà, thuỷ)
./scripts/setup-arch.sh --hotkey alt-z     # Chọn riêng phím tắt (windows | ctrl-shift | alt-z | ctrl-space)
./install-arch.sh --uninstall              # Gỡ cài đặt sạch sẽ qua pacman
```

### Tự biên dịch từ mã nguồn cho mọi bản phân phối Linux khác

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
sudo cmake --install build
```

---

## Gõ Song ngữ & Ngữ cảnh Lập trình Thông minh

Giữ nguyên chế độ **Tiếng Việt (`VN`) cả ngày** khi vừa viết tài liệu/chat tiếng Việt vừa gõ code C++, Rust, Python, TypeScript, lệnh Shell, LaTeX và Markdown:

| Ngữ cảnh | Phím gõ thô (đang bật `VN` Telex) | Kết quả hiển thị |
| :--- | :--- | :--- |
| **Bỏ dấu tự do & gõ tách dấu mũ** | `Chaof Arch! Gox tieseng Vieetj vaf thuese` | `Chào Arch! Gõ tiếng Việt và thuế` |
| **Địa danh Tây Nguyên & tên riêng dân tộc** | `DDawks Lawks, DDawk Noong, Bawcs Kanj, Koong Chro` | `Đắk Lắk, Đăk Nông, Bắc Kạn, Kông Chro` |
| **Tiền tệ (`đ`) vs Mã Hex / Git commit** | `gias 15.000dd (hex 0x500dd, commit 500dd1f)` | `giá 15.000đ (hex 0x500dd, commit 500dd1f)` |
| **Biến `snake_case` & `SCREAMING_SNAKE_CASE`** | `auto has_max = min_var + MAX_VAR;` | `auto has_max = min_var + MAX_VAR;` |
| **`CamelCase`, toán tử C++/Rust `::` & `->`** | `useState(); std::max(a, b); this->has(car->move)` | `useState(); std::max(a, b); this->has(car->move)` |
| **Tự khôi phục trước 58 đuôi tên file** | `vim test.cpp rust.rs config.conf test.tar.gz` | `vim test.cpp rust.rs config.conf test.tar.gz` |
| **Biến môi trường `$VAR`, cờ `--flags`, đường dẫn** | `echo $VAR_HAS --test-dir ~/.config/velokey.conf` | `echo $VAR_HAS --test-dir ~/.config/velokey.conf` |
| **Chuỗi thoát Regex, lệnh LaTeX & CSS** | `\w+\r\n \textbf{DDinhj lys} .row .car` | `\w+\r\n \textbf{Định lý} .row .car` |
| **Khối code Markdown `` `inline` `` & ```` ```fenced``` ````** | ``Chayj `sudo pacman -S fcitx5` ngay`` | ``Chạy `sudo pacman -S fcitx5` ngay`` |
| **Khôi phục tức thì bằng `Shift+Escape`** | Gõ `rust` (`rút`) → nhấn `Shift+Escape` | `rust` *(và khóa ASCII đến hết từ)* |

---

## Trải nghiệm Khay hệ thống & Tính năng chuẩn UniKey / EVKey

- **Icon khay hệ thống `VN` Đỏ / `EN` Xanh & Menu chuột phải**: Nhấp chuột phải vào biểu tượng trên khay hệ thống để bật/tắt nhanh chế độ `VN`/`EN` riêng cho cửa sổ hiện tại, đổi nóng `Telex` ↔ `VNI`, chuyển dấu mới/cũ, bật/tắt Auto-Restore hoặc Gõ tắt.
- **`DefaultEnglishApps` theo từng ứng dụng**: Đặt các app như `kitty` hoặc `nvim` mở mặc định ở chế độ `EN` (icon xanh) nhưng vẫn chuyển sang `VN` (icon đỏ) bất cứ lúc nào.
- **Nhập trực tiếp bảng gõ tắt `ukmacro.txt` từ Windows**: Tự động đồng bộ chữ thường / Viết Hoa Đầu Từ / IN HOA TOÀN BỘ (`ko` → `không`, `Ko` → `Không`, `KO` → `KHÔNG`; `vn` → `Việt Nam`, `VN` → `VIỆT NAM`).
- **Tự bảo vệ chuột nhảy con trỏ & Game `WASD`**: Không bao giờ xóa nhầm chữ khi click chuột sang dòng khác; tự động tắt tiếng Việt trong Steam Proton (`steam_app_*`), Wine (`*.exe`), `gamescope`, `cs2`, `dota2`, `minecraft`.

---

## Tích hợp Desktop & Waybar

### 1. KDE Plasma 6 (Wayland)
Mở **System Settings → Keyboard → Virtual Keyboard → chọn Fcitx 5 → Apply** (không cần thêm `fcitx5 -d` vào Autostart).

### 2. Hyprland / Sway + Huy hiệu Đỏ/Xanh trên Waybar
VeloKey cài sẵn mẫu module và giao diện CSS đỏ/xanh tại `/usr/share/doc/fcitx5-velokey/` với cơ chế cập nhật tức thì qua tín hiệu `RTMIN+8`:

```jsonc
// ~/.config/waybar/config.jsonc
"custom/velokey": {
    "exec": "velokey-ctl waybar",
    "return-type": "json",
    "interval": 2,
    "signal": 8,
    "on-click": "velokey-ctl toggle",
    "on-click-right": "velokey-ctl method toggle",
    "on-click-middle": "fcitx5-configtool"
}
```

```css
/* ~/.config/waybar/style.css */
@import "/usr/share/doc/fcitx5-velokey/waybar-velokey.css";
```

### 3. GNOME (Wayland & X11)
Cài thêm extension **Input Method Panel** (`gnome-shell-extension-kimpanel-git`) để hiển thị huy hiệu `VN` đỏ / `EN` xanh và menu chuột phải ngay trên thanh Top Bar của GNOME.

---

## Công cụ dòng lệnh (CLI)

```bash
velokey-ctl status                        # In trạng thái hiện tại: VN, EN, hoặc OFF
velokey-ctl toggle                        # Đổi nhanh giữa Tiếng Việt (velokey) và Tiếng Anh (keyboard-us)
velokey-ctl vn | en                       # Chuyển sang Tiếng Việt hoặc Tiếng Anh
velokey-ctl method [telex|vni|toggle]     # Đổi nóng kiểu gõ giữa Telex và VNI
velokey-ctl macro import ukmacro.txt      # Nhập trực tiếp file gõ tắt UniKey / EVKey từ Windows
velokey-ctl macro add btw "by the way"    # Thêm mục gõ tắt Smart-Case và tự bật EnableMacro
velokey-ctl macro list | remove <key>     # Xem hoặc xóa mục gõ tắt trong ~/.config/fcitx5/velokey-macros.txt
velokey-ctl backup velokey-cfg.tar.gz     # Sao lưu toàn bộ cấu hình & bảng gõ tắt
velokey-ctl restore velokey-cfg.tar.gz    # Khôi phục cấu hình & bảng gõ tắt từ bản sao lưu
velokey-ctl sim "Chaof Arch Linux!"       # Mô phỏng gõ trực tiếp trên terminal -> "Chào Arch Linux!"
velokey-ctl waybar                        # Xuất JSON trạng thái cho Waybar / Polybar

velokey-doctor                            # Chẩn đoán toàn diện: gói cài, icon, KDE/Hyprland/Electron, macro & font tiếng Việt
```

---

## Bảng tùy chỉnh cấu hình

Mở **`fcitx5-configtool`** → bấm biểu tượng bánh răng cạnh **VeloKey** (hoặc sửa `~/.config/fcitx5/conf/velokey.conf`):

| Tùy chọn | Mặc định | Mô tả |
| :--- | :---: | :--- |
| `InputMethod` | `Telex` | Chọn kiểu gõ `Telex` hoặc `VNI` (hỗ trợ cả cụm phím số Numpad). |
| `ModernTone` | `True` | `True`: `hoà, thuỷ`; `False`: `hòa, thủy`. |
| `FreeToneMarking` | `True` | Cho phép bỏ dấu tự do ở bất kỳ vị trí nào trong âm tiết (`toans` / `toasn`). |
| `SpellCheck` | `True` | Kiểm tra âm vị & chính tả tiếng Việt chuẩn (kể cả `Đắk Lắk`, `Bắc Kạn`). |
| `AllowForeignConsonants` | `False` | Cho phép `z, f, j, w` làm phụ âm đầu tiếng Việt (`zậy`, `vui zẻ`). |
| `AutoRestore` | `True` | Tự động khôi phục từ tiếng Anh về nguyên gốc ASCII. |
| `EnglishWords` | `{}` | Danh sách từ tiếng Anh/thuật ngữ riêng luôn khôi phục về ASCII (giữ nguyên HOA/thường). |
| `CodeSmartContext` | `True` | Bỏ qua dấu trong `` `code` ``, bảo vệ `snake_case`, `::`, `->`, `$VAR`, `\cmd`, `.conf`, 58 đuôi file & `func(`. |
| `StandaloneW` | `True` | Telex `w` độc lập → `ư` (tắt nếu muốn *Simple Telex*: `w` đầu từ giữ nguyên `w`). |
| `BracketShortcut` | `False` | Phím tắt `[` → `ư`, `]` → `ơ` (mặc định tắt để không ảnh hưởng mảng `[0]`). |
| `QuickTelex` / `Quick*Consonant` | `False` | Gõ tắt `cc→ch, kk→kh, nn→ng...`, đầu từ `f→ph, j→gi, w→qu` (`FAIR→PHẢI`), cuối từ `g→ng, h→nh, k→c`. |
| `EnableMacro` / `MacroFilePath` | `False` | Bảng gõ tắt Smart-Case nạp từ giao diện và `~/.config/fcitx5/velokey-macros.txt`. |
| `RestoreWordKeys` | `Shift+Escape` | Phím nóng khôi phục tức thì từ đang gõ về tiếng Anh (`rút` → `rust`). |
| `DefaultEnglishApps` | `{}` | Danh sách app mở mặc định ở chế độ `EN` (`kitty`, `nvim`), vẫn đổi sang `VN` được. |
| `OutputMode` | `Auto` | `Auto` (khuyên dùng), `FakeBackspace`, hoặc `SurroundingText`. |
| `BackspaceDelayMs` | `0` | Hẹn giờ FIFO `5–15` ms cho các ứng dụng Wayland/Electron xử lý xóa chậm. |
| `BypassWineAndGames` / `ExcludedApps` | `True` | Tự động tắt tiếng Việt trong Steam/Proton, Wine `.exe`, Gamescope và app khớp wildcard `*`. |

---

## Kiểm thử & Hiệu năng

Mỗi bản phát hành vượt qua **9 tầng kiểm thử tự động** dưới cờ biên dịch nghiêm ngặt GCC `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror` cùng **`AddressSanitizer`**, **`UndefinedBehaviorSanitizer`** và **`ThreadSanitizer`**:

| Bộ kiểm thử | Phạm vi & Cam kết chất lượng |
| :--- | :--- |
| `test_vn_engine` | 422 kịch bản từ vựng Việt/Anh, viết tắt, xóa sửa Backspace + **400.000 phím Fuzzing**. |
| `test_vn_syllables_exhaustive` | Mô phỏng vét cạn **55.518 cách gõ âm tiết Tiếng Việt** qua Telex (mới & cũ) và VNI. |
| `test_rounds_audit` | 237 kịch bản thực chiến qua 45 vòng tinh chỉnh + **1.000.000 phím Fuzzing đa cấu hình**. |
| `test_invariants` | Kiểm chứng **1.112.064 mã Unicode RFC 3629**, tương đương Telex ↔ VNI, và **2.000.000 thao tác đối chiếu màn hình** (`0` sai lệch). |
| `test_bilingual_corpus` | Văn bản dài song ngữ Việt–Anh qua **6 lĩnh vực** (Arch/Wayland, code C++/Rust/Regex, địa lý 63 tỉnh thành, thương mại/`đ`, LaTeX/Markdown, chat Discord + Macro). |
| `test_fcitx5_integration` | **15 kịch bản runtime `fcitx::Instance`** (GTK/Qt Wayland, Kitty/Alacritty, Chrome Omnibox, JetBrains CLion, VS Code/Discord, chuột nhảy trỏ, menu khay hệ thống, `ukmacro.txt`, bảo vệ `WASD`). |
| `test_cli_tools` | **42 bài kiểm thử dòng lệnh** cho `velokey-sim`, `velokey-ctl` và `velokey-doctor`. |
| `test_thread_safety` | **5.382.000 phím bấm đồng thời trên 8 luồng** không tranh chấp dữ liệu dưới `ThreadSanitizer`. |
| `test_benchmark` | Đạt tốc độ **3,34 triệu phím/giây** (`~299 ns/phím` trên hơn 1.065.000 phím bấm). |

---

## Đóng góp, Bảo mật & Giấy phép

- **Đóng góp**: Xem hướng dẫn kiến trúc và quy trình kiểm thử tại [CONTRIBUTING.md](CONTRIBUTING.md).
- **Bảo mật**: Không kết nối mạng, không ghi nhật ký phím gõ, tự bỏ qua ô mật khẩu (`CapabilityFlag::Password`). Xem [SECURITY.md](SECURITY.md).
- **Lịch sử thay đổi**: Xem [CHANGELOG.md](CHANGELOG.md).
- **Giấy phép**: Phát hành theo giấy phép [MIT License](LICENSE).
