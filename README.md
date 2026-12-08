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
3. **Kiểm tra chính tả & Tự động khôi phục tiếng Anh (`Auto-Restore`):**
   - Đang bật tiếng Việt vẫn gõ mượt hàng trăm từ tiếng Anh, tên hàm **CamelCase / thương hiệu** (`useState`, `isReady`, `isA`, `noOp`, `macOS`, `iOS`, `WayBar`, `GitHub`), **URL** (`www.archlinux.org`, `https://...`), **đường dẫn & file cấu hình Unix** (`/etc/pacman.conf`, `~/.config/fcitx5/conf/vnwin.conf`, `/var/log/pacman.log`, `archive.tar.gz`) và lệnh Linux mà không cần tắt bộ gõ.
   - Tự phát hiện khi người dùng **click chuột nhảy con trỏ** sang dòng khác trong lúc đang gõ dở từ để không bao giờ xóa nhầm chữ tại vị trí con trỏ mới.
4. **Phím tắt chuẩn Windows (`Ctrl + Shift` & `Alt + Z`):**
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
| **Telex: Allow Standalone 'w' -> 'ư'** | `Bật` | Tắt nếu bạn muốn kiểu *Simple Telex* (gõ `w` đầu từ giữ nguyên `w`, chỉ `uw` → `ư`). |
| **Telex: Bracket Shortcuts '[' -> 'ư', ']' -> 'ơ'** | `Tắt` | Mặc định tắt để không ảnh hưởng khi gõ mảng/code `[0]`. |
| **No-Preedit Output Mode** | `Smart Auto` | `Smart Auto` (khuyên dùng), `FakeBackspace`, hoặc `SurroundingText`. |
| **FakeBackspace Commit Delay (ms)** | `0` | Đặt `5`–`12` ms nếu gặp app Wayland/Electron xử lý phím xóa chậm hơn commit chữ. |
| **Excluded Applications** | *(trống)* | Danh sách tên tiến trình (vd: `cs2`, `dota2`, `remmina`) tự động bỏ qua gõ tiếng Việt. |

---

## Công cụ dòng lệnh đi kèm (`vnwin-ctl` & `vnwin-doctor`)

Sau khi cài đặt, hai lệnh sau luôn sẵn sàng trong `/usr/bin`:

```bash
vnwin-ctl status     # In trạng thái hiện tại: VN, EN, hoặc OFF
vnwin-ctl toggle     # Chuyển nhanh giữa Tiếng Việt (vnwin) và Tiếng Anh (keyboard-us)
vnwin-ctl vn         # Chuyển sang Tiếng Việt
vnwin-ctl en         # Chuyển sang Tiếng Anh
vnwin-ctl waybar     # Xuất JSON cho Waybar / Polybar
vnwin-ctl restart    # Khởi động lại tiến trình fcitx5

vnwin-doctor         # Tự động kiểm tra toàn diện cài đặt, biến môi trường và xung đột bộ gõ
```

---

## Tự biên dịch & chạy bộ Kiểm thử (Testing)

Dự án đi kèm 5 tầng kiểm thử tự động nghiêm ngặt (đã kiểm chứng với `AddressSanitizer` + `UndefinedBehaviorSanitizer`):
1. **`test_vn_engine`**: Hơn 420 kịch bản từ vựng Tiếng Việt, Tiếng Anh, câu hỗn hợp, viết tắt, xóa sửa Backspace và **400.000 tổ hợp phím ngẫu nhiên (Fuzzing)**.
2. **`test_vn_syllables_exhaustive`**: Mô phỏng vét cạn **55.518 cách gõ âm tiết Tiếng Việt** hợp lệ qua Telex (kiểu mới & kiểu cũ dịch chuyển dấu động) và VNI.
3. **`test_rounds_audit`**: Kiểm thử chuyên sâu CamelCase/thương hiệu, thơ văn học, URL `www.`, đường dẫn Unix `.conf`/`.tar`, email, sửa lỗi gõ nhầm giữa từ, VNI trộn phiên bản/IP và thêm **1.000.000 phím fuzzing đa cấu hình**.
4. **`test_fcitx5_integration`**: Kiểm thử trực tiếp runtime `fcitx::Instance` + `VnWinEngine` mô phỏng GTK/Qt Wayland, Kitty/Alacritty Terminal, Chrome Omnibox, Discord/VS Code Electron, bảo vệ nhảy con trỏ khi click chuột, cách ly đa cửa sổ, trường mật khẩu, game loại trừ và bộ hẹn giờ FIFO.
5. **`test_benchmark`**: Đo hiệu năng thực tế > 1.065.000 phím bấm (~`0.66 µs/phím`, tốc độ **1,5 triệu phím/giây**).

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
