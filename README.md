# fcitx5-vnwin — Bộ gõ Tiếng Việt giống hệt Windows (UniKey / EVKey) cho Arch Linux

**`fcitx5-vnwin`** là addon bộ gõ tiếng Việt tốc độ cao viết bằng C++20 cho **Fcitx5** trên **Arch Linux** (cùng CachyOS, EndeavourOS, Manjaro, Garuda), được thiết kế để mang lại trải nghiệm gõ **giống hệt UniKey / EVKey trên Windows**: **không gạch chân (`no-preedit`)**, không nhảy con trỏ, không nuốt phím, tự khôi phục từ tiếng Anh khi gõ lẫn code/lệnh terminal, và dùng đúng phím tắt `Ctrl + Shift` / `Alt + Z` quen thuộc.

---

## Điểm khác biệt giúp trải nghiệm giống hệt Windows

1. **Không gạch chân (`No-Preedit`) thông minh cho cả Wayland & X11:**
   - Tự động kiểm chứng `SurroundingText` thực tế trước con trỏ (cho GTK3/4, Qt5/6, Firefox, Kate, LibreOffice).
   - Tự động chuyển sang **`FakeBackspace` (gắn mã phím phần cứng XKB keycode `22`)** trên thanh địa chỉ Chrome/Brave Omnibox (`CapabilityFlag::Url`), ứng dụng Electron (VS Code, Discord, Obsidian) khi bộ đệm trễ, và mọi GPU Terminal (Kitty, Alacritty, WezTerm, Foot, Konsole) — triệt tiêu hoàn toàn lỗi nhân đôi chữ (`toatoán`) hay rớt phím xóa trên Wayland.
   - Có hàng đợi FIFO `BackspaceDelayMs` tùy chỉnh cho các ứng dụng Wayland/Electron chậm mà không bao giờ đảo thứ tự ký tự khi gõ nhanh.
2. ** Chuẩn âm vị học Tiếng Việt & Bỏ dấu tự do (Telex & VNI):**
   - Hỗ trợ gõ dấu ở bất kỳ vị trí nào trong âm tiết và tự động dịch chuyển dấu khi thêm nguyên âm/phụ âm cuối (`toans` / `toasn` / `tosan` → `toán`, `hoafn` → `hoàn`).
   - Hỗ trợ đầy đủ mọi cách gõ cụm `ươ` (`thuowng`, `thuongw`, `thuwong`, `thuwowng` → `thương`; `nguowif`, `nguwoif`, `nguoiwf` → `người`; `ruouwj` → `rượu`), chính tả chuẩn `thuở` (`thuowr`), `huơ` (`huow`), `hoặc` (`hoawcj`), `khuếch đại` (`khueechs ddaij`), `giếng` (`gieengs`), `quốc` (`quoocs`), `xoong` (`xooong`).
   - Giữ nguyên viết tắt chat tiếng Việt thông dụng (`ko đc đâu`, `đk`, `đt`, `đh`).
   - Hoàn tác dấu khi gõ phím lặp liên tiếp giống UniKey (`ddd` → `dd`, `aaa` → `aa`, `ass` → `as`, `ww` → `w`, `tesst` → `test`, `toansz` → `toan`) và bảo toàn chữ HOA/thường (`DDi` / `Ddi` → `Đi`).
3. **Kiểm tra chính tả, Ngữ cảnh Lập trình & Tự động khôi phục tiếng Anh (`Auto-Restore` & `CodeSmartContext`):**
   - Đang bật tiếng Việt vẫn gõ mượt hàng trăm từ tiếng Anh, tên hàm **CamelCase / thương hiệu** (`useState`, `isReady`, `isA`, `noOp`, `macOS`, `iOS`, `WayBar`, `GitHub`), **URL** (`www.archlinux.org`, `https://...`), **đường dẫn & file cấu hình Unix** (`/etc/pacman.conf`, `~/.config/fcitx5/conf/vnwin.conf`, `/var/log/pacman.log`, `archive.tar.gz`), và **cờ lệnh CLI `--long-flag`** (`--test-dir`, `--var=car`, vẫn giữ nguyên từ ghép tiếng Việt `ô-tô`, `rơ-moóc`, `quần soóc`).
   - Tự động bỏ qua gõ dấu bên trong cặp **backtick Markdown `` `inline code` `` / ```` ```fenced``` ````** và tự khôi phục lời gọi hàm `max(a, b)`, `cos(x)`, `test()`, chỉ số mảng `var[0]`.
   - Phím nóng **`Shift + Escape`** (tùy chỉnh được) khôi phục tức thì từ đang gõ về nguyên gốc tiếng Anh (vd: `rút` → `rust`, `bể` → `beer`) mà không ảnh hưởng phím `Escape` của Vim/Neovim.
   - Tự phát hiện khi người dùng **click chuột nhảy con trỏ** sang dòng khác để không bao giờ xóa nhầm chữ tại vị trí mới.
4. **Đầy đủ tính năng nâng cao của UniKey / EVKey & Tối ưu cho Game thủ Arch Linux:**
   - **Bảng Gõ Tắt (Smart-Case Macros):** Tự động đồng bộ chữ thường / Viết Hoa Đầu Từ / IN HOA TOÀN BỘ (`ko` → `không`, `Ko` → `Không`, `KO` → `KHÔNG`; `vn` → `Việt Nam`, `VN` → `VIỆT NAM`).
   - **Gõ tắt tốc ký tùy chọn:** `Quick Telex` (`cc, gg, kk, nn, pp, qq, tt, uu`), phụ âm đầu (`f→ph, j→gi, w→qu`), phụ âm cuối (`g→ng, h→nh, k→c`).
   - **Bảo vệ phím `WASD` khi chơi Game (`BypassWineAndGames`):** Tự động bỏ qua tiếng Việt trong game Steam Proton (`steam_app_*`), Wine (`*.exe`), `gamescope`, `cs2`, `dota2`, `minecraft` (có thể bật/tắt hoặc dùng ký tự đại diện `*` trong `ExcludedApps`).
5. **Phím tắt chuẩn Windows (`Ctrl + Shift` & `Alt + Z`):**
   - Giải phóng hoàn toàn **`Ctrl + Space`** cho tính năng gợi ý code (Autocomplete / IntelliSense) trong VS Code, Neovim, JetBrains IDEs.

---

## Cài đặt trọn gói bằng 1 lệnh trên Arch Linux

Mở terminal trong thư mục `fcitx5-vnwin` (lưu ý **không** thêm `sudo` ở đầu lệnh, script sẽ tự hỏi mật khẩu khi cài gói hệ thống):

```bash
./install-arch.sh
```

Script `./install-arch.sh` sẽ tự động thực hiện toàn bộ quy trình:
1. Cài đặt `fcitx5`, `fcitx5-configtool`, `fcitx5-gtk`, `fcitx5-qt`, `cmake`, `extra-cmake-modules`, `base-devel`.
2. Đóng gói chuẩn Arch Linux bằng `makepkg`, chạy toàn bộ bộ kiểm thử tự động và cài gói `fcitx5-vnwin` qua `pacman`.
3. Kích hoạt cặp bộ gõ **English (US)** + **Tiếng Việt (VNWin)** cùng phím tắt **`Ctrl + Shift`** và **`Alt + Z`**.
4. Thiết lập biến môi trường chuẩn cho Wayland / X11, Kitty terminal, và cờ Wayland IME cho Electron / VS Code / Chrome / Brave.
5. Chạy công cụ tự chẩn đoán `vnwin-doctor`.

> **Sau khi cài lần đầu:** Hãy **Đăng xuất và Đăng nhập lại (Log out / Log in)** để biến môi trường có hiệu lực trên toàn bộ ứng dụng.

### Các tùy chọn cài đặt / cấu hình nhanh

```bash
# Cài đặt với kiểu gõ VNI thay vì Telex:
./install-arch.sh --method vni

# Dùng quy tắc đặt dấu kiểu cũ (hòa, thủy) thay vì kiểu mới (hoà, thuỷ):
./install-arch.sh --classic-tone

# Chọn riêng 1 kiểu phím tắt chuyển Anh/Việt (windows | ctrl-shift | alt-z | ctrl-space):
./scripts/setup-arch.sh --hotkey ctrl-shift

# Gỡ cài đặt sạch sẽ khỏi hệ thống Arch Linux:
./install-arch.sh --uninstall
```

---

## Hướng dẫn tối ưu theo từng Môi trường Desktop / WM trên Arch

### 1. KDE Plasma 6 (Wayland)
- Mở **System Settings** → **Keyboard** → **Virtual Keyboard** → chọn **Fcitx 5** → nhấn **Apply**.
- Không cần thêm `fcitx5 -d` vào Autostart khi đã bật qua KWin Virtual Keyboard.

### 2. Hyprland + Waybar
- `setup-arch.sh` tự động thêm `exec-once = fcitx5 -d` vào `~/.config/hypr/hyprland.conf` nếu file đã tồn tại.
- Tích hợp nút hiển thị **`VN` / `EN`** lên thanh **Waybar** (bấm chuột để đổi Anh/Việt):

```jsonc
// Trong ~/.config/waybar/config.jsonc:
"custom/vnwin": {
    "exec": "vnwin-ctl waybar",
    "return-type": "json",
    "interval": 1,
    "on-click": "vnwin-ctl toggle"
}
```

### 3. GNOME (Wayland & X11)
- Fcitx5 tự khởi động qua XDG Autostart. Để hiển thị biểu tượng `VN` trên thanh Top Bar của GNOME, hãy cài extension **Input Method Panel** (`gnome-shell-extension-kimpanel-git` trên AUR hoặc từ GNOME Extensions).

### 4. Sway / i3 / XFCE / X11
- Trên Sway / i3, thêm dòng sau vào config nếu chưa có:
  ```text
  exec --no-startup-id fcitx5 -d
  ```

---

## Tùy chỉnh giao diện đồ họa (`fcitx5-configtool`)

Mở `fcitx5-configtool` → bấm biểu tượng bánh răng cạnh **Tiếng Việt (VNWin - Kiểu Windows)**:

| Tùy chọn | Mặc định | Mô tả |
| :--- | :---: | :--- |
| **Input Method** | `Telex` | Chọn kiểu gõ `Telex` hoặc `VNI`. |
| **Modern Tone Placement** | `Bật` | `Bật`: `hoà, thuỷ`; `Tắt`: `hòa, thủy`. |
| **Free Tone & Modifier Placement** | `Bật` | Cho phép bỏ dấu tự do ở cuối từ (`toans`, `ddienej`). |
| **Vietnamese Spell Check** | `Bật` | Kiểm tra cấu trúc âm vị & chính tả tiếng Việt chuẩn. |
| **Auto-Restore English Words** | `Bật` | Tự động khôi phục từ tiếng Anh về nguyên gốc ASCII. |
| **Smart Code Context** | `Bật` | Tự bỏ qua dấu trong `` `code` `` Markdown & khôi phục lời gọi hàm `func(` / `arr[`. |
| **Telex: Allow Standalone 'w' -> 'ư'** | `Bật` | Tắt nếu bạn muốn kiểu *Simple Telex* (gõ `w` đầu từ giữ nguyên `w`, chỉ `uw` → `ư`). |
| **Telex: Bracket Shortcuts '[' -> 'ư', ']' -> 'ơ'** | `Tắt` | Mặc định tắt để không ảnh hưởng khi gõ mảng/code `[0]`. |
| **Quick Telex / Quick Consonants** | `Tắt` | Gõ tắt `cc→ch, kk→kh, nn→ng...`, đầu từ `f→ph, j→gi, w→qu`, cuối từ `g→ng, h→nh, k→c`. |
| **Enable Text Expansion Macros** | `Tắt` | Bảng gõ tắt thông minh tự đồng bộ chữ HOA/thường (`vn=Việt Nam`, `ko=không`...). |
| **Instant Word-Restore Hotkey** | `Shift+Escape` | Khôi phục tức thì từ đang gõ về tiếng Anh (`rút` → `rust`, `bể` → `beer`). |
| **No-Preedit Output Mode** | `Smart Auto` | `Smart Auto` (khuyên dùng), `FakeBackspace`, hoặc `SurroundingText`. |
| **FakeBackspace Commit Delay (ms)** | `0` | Đặt `5`–`12` ms nếu gặp app Wayland/Electron xử lý phím xóa chậm hơn commit chữ. |
| **Auto-Bypass Steam/Proton, Wine & Games** | `Bật` | Bảo vệ phím di chuyển `WASD` trong Steam Proton (`steam_app_*`), Wine (`*.exe`), `gamescope`. |
| **Excluded Applications** | *(trống)* | Danh sách tên tiến trình (hỗ trợ cả wildcard `*`, vd: `*remmina*`, `blender`) tự tắt tiếng Việt. |

---

## Công cụ dòng lệnh đi kèm (`vnwin-ctl`, `vnwin-sim` & `vnwin-doctor`)

Sau khi cài đặt, các công cụ sau luôn sẵn sàng trong `/usr/bin`:

```bash
vnwin-ctl status              # In trạng thái hiện tại: VN, EN, hoặc OFF
vnwin-ctl toggle              # Chuyển nhanh giữa Tiếng Việt (vnwin) và Tiếng Anh (keyboard-us)
vnwin-ctl vn                  # Chuyển sang Tiếng Việt
vnwin-ctl en                  # Chuyển sang Tiếng Anh
vnwin-ctl method toggle       # Đổi nóng kiểu gõ giữa Telex và VNI (hoặc: telex | vni | status)
vnwin-ctl sim "Chaof Arch!"   # Mô phỏng kết quả gõ trực tiếp trên terminal ("Chào Arch!")
vnwin-ctl waybar              # Xuất JSON cho Waybar / Polybar (hiển thị cả kiểu gõ Telex/VNI)
vnwin-ctl restart             # Khởi động lại tiến trình fcitx5

vnwin-doctor                  # Tự động kiểm tra cài đặt, tự test lõi vnwin-sim và biến môi trường
```

---

## Tự biên dịch & chạy bộ Kiểm thử (Testing)

Dự án đi kèm 6 tầng kiểm thử tự động nghiêm ngặt (đã kiểm chứng với `AddressSanitizer`, `UndefinedBehaviorSanitizer` và `ThreadSanitizer`):
1. **`test_vn_engine`**: Hơn 420 kịch bản từ vựng Tiếng Việt, Tiếng Anh, câu hỗn hợp, viết tắt, xóa sửa Backspace và **400.000 tổ hợp phím ngẫu nhiên (Fuzzing)**.
2. **`test_vn_syllables_exhaustive`**: Mô phỏng vét cạn **55.518 cách gõ âm tiết Tiếng Việt** hợp lệ qua Telex (kiểu mới & kiểu cũ dịch chuyển dấu động) và VNI.
3. **`test_rounds_audit`**: Kiểm thử chuyên sâu 164+ kịch bản (CamelCase/thương hiệu, thơ văn học, URL `www.`, đường dẫn Unix `.conf`/`.tar`, cờ `--long-flag`, gõ tắt Macro Smart-Case, Quick Telex/Consonants, backtick `` `code` ``, `func(`, `Shift+Escape`) và **1.000.000 phím fuzzing đa cấu hình**.
4. **`test_fcitx5_integration`**: Kiểm thử trực tiếp runtime `fcitx::Instance` + `VnWinEngine` qua **10 kịch bản** (GTK/Qt Wayland, Kitty/Alacritty Terminal, Chrome Omnibox, Discord/VS Code Electron, bảo vệ click chuột nhảy con trỏ, cách ly đa cửa sổ, `Shift+Escape` restore, bảo vệ `WASD` Steam Proton/Wine & wildcard `ExcludedApps`, hẹn giờ FIFO, Numpad VNI).
5. **`test_thread_safety`**: Kiểm thử chịu tải đa luồng **> 5.380.000 phím bấm đồng thời trên 8 luồng (`std::thread`)** không tranh chấp dữ liệu.
6. **`test_benchmark`**: Đo hiệu năng thực tế > 1.065.000 phím bấm (~`0.66 µs/phím`, tốc độ **1,5 triệu phím/giây**).

```bash
# Chạy đầy đủ với CMake & CTest (yêu cầu Fcitx5Core):
cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure

# Hoặc chạy riêng bộ kiểm thử lõi ngôn ngữ độc lập (không cần cài Fcitx5):
g++ -std=c++20 -O2 -Wall -Wextra -Isrc src/vn_engine.cpp tests/test_vn_engine.cpp -o build/test_vn_engine
./build/test_vn_engine
```

## Giấy phép

Phát hành theo giấy phép [MIT License](LICENSE).
