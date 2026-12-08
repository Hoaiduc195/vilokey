# fcitx5-vnwin

Bộ gõ tiếng Việt cho **Arch Linux (Fcitx5)** hoạt động theo phong cách **Windows (UniKey / EVKey)**: **không gạch chân (no preedit)**, sửa chữ trực tiếp tại con trỏ bằng `SurroundingText` hoặc `FakeBackspace` fallback.

## Tính năng chính
- **Không preedit:** Gõ tới đâu ra chữ tới đó, không bị gạch chân hay nhảy con trỏ trong Chrome, VS Code, Discord, Terminal.
- **Telex & VNI:** Hỗ trợ bỏ dấu tự do (`toans` / `toasn` -> `toán`), hoàn tác dấu khi gõ lặp (`ddd` -> `dd`, `ass` -> `as`), giữ nguyên chữ hoa/thường (`DDi` -> `Đi`).
- **Kiểm tra chính tả & tự khôi phục (Auto-Restore):** Gõ từ tiếng Anh như `windows`, `software`, `browser`, `testing` tự động khôi phục về ASCII thay vì dính dấu tiếng Việt.
- **Tùy chọn dấu kiểu mới / kiểu cũ:** `hoà, thuỷ` vs `hòa, thủy`.
- **Loại trừ theo ứng dụng (Excluded Apps):** Cấu hình danh sách app tự tắt tiếng Việt trong `fcitx5-configtool`.

## Cài đặt trên Arch Linux

```bash
# 1. Cài Fcitx5 và bộ công cụ build (nếu chưa có)
sudo pacman -S --needed fcitx5 fcitx5-configtool fcitx5-gtk fcitx5-qt cmake extra-cmake-modules base-devel

# 2. Copy thư mục fcitx5-vnwin về máy Arch, rồi build & cài bằng PKGBUILD
cd fcitx5-vnwin/arch
makepkg -si
```

Sau khi cài xong:
1. Mở `fcitx5-configtool` -> nhấn **Add Input Method** -> tìm **VNWin (Windows-like Vietnamese)**.
2. Khởi động lại Fcitx5 (`fcitx5 -r`).

## Chạy Unit Test độc lập (không cần Fcitx5)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/vn_engine.cpp tests/test_vn_engine.cpp -o test_vn_engine
./test_vn_engine
```
