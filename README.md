<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="assets/banner-light.svg">
  <img alt="VeloKey — Windows-identical Zero-Preedit Vietnamese Input Method for Fcitx5" src="assets/banner-dark.svg" width="100%">
</picture>

<br>

**Ultra-fast, zero-preedit Windows-style (UniKey / EVKey) Vietnamese Input Method for Fcitx5 on Arch Linux, Wayland & X11.**

Zero underlined preedit · **3.34M keys/sec** `constexpr` O(1) LUT · Bilingual Code-Smart Auto-Restore · Chrome Omnibox, Electron, JetBrains & GPU Terminal safe · Native Windows `ukmacro.txt` import · Steam/Proton `WASD` game guard

[![CI](https://github.com/Hoaiduc195/fcitx5-velokey/actions/workflows/ci.yml/badge.svg)](https://github.com/Hoaiduc195/fcitx5-velokey/actions/workflows/ci.yml)
[![Version](https://img.shields.io/badge/version-v0.3.0-e11d48.svg)](CHANGELOG.md)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg?logo=cplusplus&logoColor=white)](CMakeLists.txt)
[![Arch Linux](https://img.shields.io/badge/Arch%20Linux-Wayland%20%26%20X11-1793D1.svg?logo=archlinux&logoColor=white)](install-arch.sh)
[![Fcitx5](https://img.shields.io/badge/Fcitx5-5.0%2B-2563eb.svg)](src/velokey.h)
[![Throughput](https://img.shields.io/badge/throughput-3.34M%20keys%2Fs-f59e0b.svg)](tests/test_benchmark.cpp)
[![License: MIT](https://img.shields.io/badge/license-MIT-22c55e.svg)](LICENSE)

**English** · **[Tiếng Việt (`README.vi.md`)](README.vi.md)**

[Quickstart](#quickstart) · [Why VeloKey?](#why-velokey) · [Architecture](#how-zero-preedit-works) · [Bilingual Code-Smart Engine](#bilingual-code-smart-engine) · [Desktop & Waybar](#desktop--waybar-integration) · [CLI Power Tools](#cli-power-tools) · [Configuration](#configuration-reference) · [Verification](#verification--benchmarks)

</div>

---

## Why `VeloKey`?

On Windows, **UniKey** and **EVKey** feel invisible: characters appear directly in the application with **no underlined composition buffer (`no-preedit`)**, no cursor jumps, no swallowed spacebars in IDEs, and effortless English auto-restoration.

On Linux, traditional preedit-based IMEs break terminal autocomplete, flicker in Electron/VS Code, or duplicate characters (`toatoán`) in browser URL bars; meanwhile X11 `XTest` tools break on modern **Wayland** compositors (KDE Plasma 6, Hyprland, GNOME, Sway). **VeloKey (`fcitx5-velokey`)** solves both at the Fcitx5 engine level:

| Capability | Preedit IMEs (`unikey` / `bamboo` preedit) | X11-Only `XTest` Tools | **`VeloKey` (`fcitx5-velokey`)** |
| :--- | :---: | :---: | :---: |
| **Zero underlined preedit (`no-preedit`)** | No (underlined buffer) | Yes | **Yes (100% zero-preedit)** |
| **Native Wayland & X11 compatibility** | Yes | Broken on Wayland | **Yes (Hybrid Wayland + X11)** |
| **Chrome/Brave Omnibox & Electron (`VS Code`, `Discord`)** | Duplicates / cursor jump | Partial | **Auto-verified `FakeBackspace` (XKB `22`)** |
| **JetBrains JBR IDEs (`CLion`, `IntelliJ`, `PyCharm`)** | Async delete race | XWayland only | **Built-in JBR quirk routing** |
| **GPU Terminals (`Kitty`, `Alacritty`, `WezTerm`, `Foot`)** | Breaks TUI / readline | X11 only | **Hardware-keycode `FakeBackspace`** |
| **Bilingual code guards (`snake_case`, `::`, `->`, `$VAR`, `.cpp`)** | Manual mode switch | Basic spellcheck | **Deep Code-Smart Context (58 file exts)** |
| **Windows `Ctrl+Shift` / `Alt+Z` (keeps `Ctrl+Space` for IDEs)** | Manual setup | Manual setup | **Configured out-of-the-box** |
| **Direct Windows UniKey `ukmacro.txt` import (BOM + CRLF)** | Incompatible format | No | **`velokey-ctl macro import`** |
| **Steam / Proton / Wine / Gamescope `WASD` protection** | Manual per-app | No | **Automatic (`BypassWineAndGames`)** |
| **Core throughput (`constexpr` O(1) vowel decode LUT)** | ~0.3–1.2M keys/s | ~0.5M keys/s | **3.34M keys/s (`~299 ns/key`)** |

---

## Quickstart

### 1-Command Install on Arch Linux (CachyOS, EndeavourOS, Manjaro, Garuda)

Clone the repository and run `./install-arch.sh` as your **normal user** (do **not** prefix with `sudo`; `makepkg` prompts for `sudo` only when installing packages):

```bash
git clone https://github.com/Hoaiduc195/fcitx5-velokey.git
cd fcitx5-velokey
./install-arch.sh
```

`./install-arch.sh` automates the entire Windows-like setup:
1. Installs `fcitx5`, `fcitx5-configtool`, `fcitx5-gtk`, `fcitx5-qt`, `cmake`, `extra-cmake-modules`, and `base-devel`.
2. Builds `fcitx5-velokey`, runs all **9 automated test suites**, and installs the native Arch package via `makepkg` + `pacman`.
3. Configures **English (US)** + **Vietnamese (VeloKey)** with **`Ctrl + Shift`** and **`Alt + Z`** hotkeys (leaving **`Ctrl + Space`** free for IDE IntelliSense).
4. Writes clean Wayland/X11 session environment rules and Electron/Chromium Wayland IME flags.
5. Runs `velokey-doctor` to verify every component.

> [!IMPORTANT]
> **Log out and log back in once** after your first install so session environment variables take effect across all applications. On **KDE Plasma 6 (Wayland)**, select **System Settings → Keyboard → Virtual Keyboard → Fcitx 5**.

```bash
# Optional installer flags:
./install-arch.sh --method vni             # Default to VNI instead of Telex
./install-arch.sh --classic-tone           # Classic tone placement (hòa, thủy) instead of Modern (hoà, thuỷ)
./scripts/setup-arch.sh --hotkey alt-z     # Customize toggle shortcut (windows | ctrl-shift | alt-z | ctrl-space)
./install-arch.sh --uninstall              # Cleanly remove fcitx5-velokey via pacman
```

### Build from Source on Any Linux Distro (Fedora, Ubuntu/Debian, openSUSE, NixOS)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
sudo cmake --install build
```

---

## How Zero-Preedit Works

Instead of holding an underlined preedit buffer, **VeloKey** commits valid NFC UTF-8 on every keystroke and computes the minimal Longest-Common-Prefix (`LCP`) delta (`EditResult{delete_count, deleted_text, commit_text}`). At commit time, `VeloKeyEngine` dynamically picks the safest atomic replacement path for the focused application:

```mermaid
flowchart LR
    K["Keystroke"] --> G{"Game / Password /<br/>EN Sub-Mode?"}
    G -- "Yes" --> P["Raw Passthrough<br/>(0 overhead)"]
    G -- "No" --> E["VnEngine C++20 Core<br/>constexpr O(1) LUT (299 ns)"]
    E --> D{"Suffix Check:<br/>SurroundingText Valid &<br/>Matches deleted_text?"}
    D -- "Verified Native<br/>(GTK4 / Qt6 / Firefox)" --> S["Atomic deleteSurroundingText<br/>+ commitString"]
    D -- "Omnibox / JetBrains /<br/>Stale Electron / Terminal" --> F["XKB Keycode 22 FakeBackspace<br/>+ Optional FIFO Timer + commitString"]
```

- **Unannounced Mouse-Click Guard**: If you click the mouse onto another line mid-word in an editor, VeloKey detects that `SurroundingText` no longer ends with the tracked word and resets automatically — never deleting characters at your new cursor position.
- **Bounded O(1) Memory**: Active word tracking is capped at 64 Unicode codepoints (`overflow_passthrough_`), guaranteeing flat memory and latency even when pasting megabyte JWTs or holding down keys.

---

## Bilingual Code-Smart Engine

Stay in **Vietnamese (`VN`) mode all day** while writing C++, Rust, Python, TypeScript, Shell, LaTeX, Markdown, and Vietnamese prose side by side:

| Context | Raw Keystrokes (in `VN` Telex Mode) | Committed Output |
| :--- | :--- | :--- |
| **Free-order & split-circumflex Vietnamese** | `Chaof Arch! Gox tieseng Vieetj vaf thuese` | `Chào Arch! Gõ tiếng Việt và thuế` |
| **Central Highlands & ethnic orthography** | `DDawks Lawks, DDawk Noong, Bawcs Kanj, Koong Chro` | `Đắk Lắk, Đăk Nông, Bắc Kạn, Kông Chro` |
| **Currency (`đ`) vs Hex / Git hashes** | `gias 15.000dd (hex 0x500dd, commit 500dd1f)` | `giá 15.000đ (hex 0x500dd, commit 500dd1f)` |
| **`snake_case` & `SCREAMING_SNAKE_CASE`** | `auto has_max = min_var + MAX_VAR;` | `auto has_max = min_var + MAX_VAR;` |
| **`CamelCase`, C++/Rust `::` & `->`** | `useState(); std::max(a, b); this->has(car->move)` | `useState(); std::max(a, b); this->has(car->move)` |
| **58 code/archive/media file extensions** | `vim test.cpp rust.rs config.conf test.tar.gz` | `vim test.cpp rust.rs config.conf test.tar.gz` |
| **Shell `$VAR`, CLI `--flags`, Unix paths** | `echo $VAR_HAS --test-dir ~/.config/velokey.conf` | `echo $VAR_HAS --test-dir ~/.config/velokey.conf` |
| **Regex escapes, LaTeX & CSS selectors** | `\w+\r\n \textbf{DDinhj lys} .row .car` | `\w+\r\n \textbf{Định lý} .row .car` |
| **Markdown `` `inline` `` & ```` ```fenced``` ```` code** | ``Chayj `sudo pacman -S fcitx5` ngay`` | ``Chạy `sudo pacman -S fcitx5` ngay`` |
| **Instant word restore (`Shift+Escape`)** | Type `rust` (`rút`) → press `Shift+Escape` | `rust` *(and locks ASCII for remainder of word)* |

---

## Windows UniKey / EVKey UX Parity

- **Crimson `VN` / Royal-Blue `EN` Tray Badges & Right-Click Menu**: Right-click the tray icon to toggle per-window `VN`/`EN` bypass, switch `Telex` ↔ `VNI`, toggle Modern/Classic tone placement, Auto-Restore, or Macros with one click.
- **Per-Window `DefaultEnglishApps`**: Configure apps like `kitty` or `nvim` to start in `EN` sub-mode (blue badge) by default while still toggling to `VN` (crimson badge) whenever needed.
- **Smart-Case Windows `ukmacro.txt` Macros**: Automatically matches casing (`ko` → `không`, `Ko` → `Không`, `KO` → `KHÔNG`; `vn` → `Việt Nam`, `VN` → `VIỆT NAM`) and loads Windows UniKey macro files directly (UTF-8 BOM + CRLF supported).
- **Steam / Proton / Wine `WASD` Protection**: Automatically bypasses `steam_app_*`, `*.exe`, `gamescope`, `cs2`, `dota2`, and `minecraft` (with wildcard `*` support in `ExcludedApps`).

---

## Desktop & Waybar Integration

### KDE Plasma 6 (Wayland)
Open **System Settings → Keyboard → Virtual Keyboard → Fcitx 5 → Apply**. (Do not add `fcitx5 -d` to autostart when launched by KWin.)

### Hyprland / Sway + Waybar Red/Blue Pill Badge
VeloKey ships ready-to-use Waybar module and stylesheet templates in `/usr/share/doc/fcitx5-velokey/` with instant `SIGRTMIN+8` refresh (zero polling lag):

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

### GNOME (Wayland & X11)
Fcitx5 autostarts via XDG Autostart. Install the **Input Method Panel** GNOME Shell extension (`gnome-shell-extension-kimpanel-git`) to display the crimson `VN` / blue `EN` badge and quick-toggle menu on the GNOME Top Bar.

---

## CLI Power Tools

Three zero-dependency CLI tools are installed to `/usr/bin`:

```bash
velokey-ctl status                        # Print active state: VN, EN, or OFF
velokey-ctl toggle                        # Toggle between Vietnamese (velokey) and English (keyboard-us)
velokey-ctl vn | en                       # Explicitly switch to Vietnamese or English
velokey-ctl method [telex|vni|toggle]     # Hot-switch typing method between Telex and VNI
velokey-ctl macro import ukmacro.txt      # Import a Windows UniKey / EVKey macro file (UTF-8 BOM + CRLF)
velokey-ctl macro add btw "by the way"    # Add a Smart-Case macro and enable macro expansion
velokey-ctl macro list | remove <key>     # List or delete user macros in ~/.config/fcitx5/velokey-macros.txt
velokey-ctl backup velokey-cfg.tar.gz     # Backup Fcitx5 + VeloKey configuration & macros
velokey-ctl restore velokey-cfg.tar.gz    # Restore configuration & macros from archive
velokey-ctl sim "Chaof Arch Linux!"       # Simulate keystrokes through VnEngine -> "Chào Arch Linux!"
velokey-ctl waybar                        # Emit JSON status for Waybar / Polybar

velokey-doctor                            # Deep self-diagnostics: addon, icons, KDE/Hyprland/Electron, macros & vi fonts
```

---

## Configuration Reference

Configure graphically via **`fcitx5-configtool`** (gear icon next to **VeloKey**) or edit `~/.config/fcitx5/conf/velokey.conf`:

| Option | Default | Description |
| :--- | :---: | :--- |
| `InputMethod` | `Telex` | `Telex` or `VNI` (including Numpad `KP_0..KP_9` support). |
| `ModernTone` | `True` | `True`: `hoà, thuỷ`; `False`: `hòa, thủy`. |
| `FreeToneMarking` | `True` | Place tone/modifier keys anywhere in the syllable (`toans` / `toasn` → `toán`). |
| `SpellCheck` | `True` | Vietnamese phonotactic & orthographic validation (including `Đắk Lắk`, `Bắc Kạn`). |
| `AllowForeignConsonants` | `False` | Allow `z, f, j, w` as Vietnamese initial consonants (`zậy`, `vui zẻ`). |
| `AutoRestore` | `True` | Auto-restore non-Vietnamese words to raw ASCII keystrokes. |
| `EnglishWords` | `{}` | Custom case-preserving English dictionary that always restores to raw ASCII. |
| `CodeSmartContext` | `True` | Bypass `` `code` `` spans and protect `snake_case`, `::`, `->`, `$VAR`, `\cmd`, `.conf`, 58 file exts & `func(`. |
| `StandaloneW` | `True` | Telex standalone `w` → `ư` (disable for *Simple Telex* where leading `w` stays `w`). |
| `BracketShortcut` | `False` | Optional `[` → `ư`, `]` → `ơ` shortcuts (off by default to protect array indexing `[0]`). |
| `QuickTelex` / `Quick*Consonant` | `False` | Optional `cc→ch, kk→kh, nn→ng...`, start `f→ph, j→gi, w→qu` (incl. `FAIR→PHẢI`), end `g→ng, h→nh, k→c`. |
| `EnableMacro` / `MacroFilePath` | `False` | Smart-Case macros from GUI list and `~/.config/fcitx5/velokey-macros.txt`. |
| `RestoreWordKeys` | `Shift+Escape` | Instant hotkey to restore the active word back to raw ASCII (`rút` → `rust`). |
| `DefaultEnglishApps` | `{}` | Apps that open in `EN` sub-mode by default (`kitty`, `nvim`) while still toggleable to `VN`. |
| `OutputMode` | `Auto` | `Auto` (recommended), `FakeBackspace`, or `SurroundingText`. |
| `BackspaceDelayMs` | `0` | Optional `5–15` ms FIFO commit timer for slow Wayland/Electron surfaces. |
| `BypassWineAndGames` / `ExcludedApps` | `True` | Auto-bypass Steam/Proton, Wine `.exe`, Gamescope, and custom wildcard (`*`) app patterns. |

---

## Verification & Benchmarks

Every release passes **9 automated CTest suites** under GCC `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror`, **`AddressSanitizer`**, **`UndefinedBehaviorSanitizer`**, and **`ThreadSanitizer`**:

| Suite | Scope & Guarantees |
| :--- | :--- |
| `test_vn_engine` | 422 unit assertions (Telex/VNI, tones, `ươ`, abbreviations, Backspace) + **400,000 fuzz keystrokes**. |
| `test_vn_syllables_exhaustive` | Exhaustive simulation of **55,518 valid Vietnamese syllable typings** across Telex Modern, Telex Classic & VNI. |
| `test_rounds_audit` | 237 regression scenarios across 45 engineering rounds + **1,000,000 multi-config fuzz keystrokes**. |
| `test_invariants` | Exhaustive **1,112,064 RFC 3629 Unicode scalar round-trips**, Telex ↔ VNI equivalence, and **2,000,000 differential screen-buffer operations** (`0` suffix mismatches). |
| `test_bilingual_corpus` | Full-paragraph bilingual prose & code across **6 domains** (Arch guide, C++/Rust/Regex, 63-province geography, e-commerce/`đ`, LaTeX/Markdown, Discord + macros). |
| `test_fcitx5_integration` | **15 live `fcitx::Instance` runtime scenarios** (GTK/Qt Wayland, Kitty/Alacritty, Chrome Omnibox, JetBrains CLion, VS Code/Discord, mouse-jump guard, tray actions, `ukmacro.txt`, Steam/Wine `WASD` guard). |
| `test_cli_tools` | **42 end-to-end CLI checks** for `velokey-sim`, `velokey-ctl` (macros, BOM+CRLF import, Waybar JSON, backup/restore) & `velokey-doctor`. |
| `test_thread_safety` | **5,382,000 concurrent keystrokes across 8 threads** verified race-free under `ThreadSanitizer`. |
| `test_benchmark` | **3.34 million keys/sec** (`~299 ns/key` across > 1,065,000 mixed bilingual keystrokes). |

---

## Contributing, Security & License

- **Contributing**: Contributions, bug reports, and edge-case corpus additions are welcome! See [CONTRIBUTING.md](CONTRIBUTING.md) for architecture notes and the local check command.
- **Security**: Zero network access, zero keystroke logging, automatic `CapabilityFlag::Password` bypass, and bounded 64-codepoint buffers. See [SECURITY.md](SECURITY.md).
- **Changelog**: See [CHANGELOG.md](CHANGELOG.md).
- **License**: Released under the [MIT License](LICENSE).
