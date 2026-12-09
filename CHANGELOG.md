# Changelog

All notable changes to **`fcitx5-velokey`** are documented in this file.

## [0.3.0] - 2026-12-08

### Added
- **Windows UniKey-Style Tray UX & Per-Window VN/EN Sub-Modes**:
  - Distinct crimson **`VN`** (`fcitx-velokey.svg`) and royal-blue **`EN`** (`fcitx-velokey-en.svg`) system tray icons.
  - System tray right-click quick-toggle menu (`StatusArea` `SimpleAction` + `Menu`) for instant VN/EN window bypass, Telex/VNI switching, Modern/Classic tone placement, Auto-Restore, and Macro toggling.
  - Per-window `VN`/`EN` sub-mode (`DefaultEnglishApps` & `ToggleVnEnKeys`) allowing terminals/editors (e.g. `kitty`, `nvim`) to start in `EN` mode while still toggling to `VN` on demand.
- **Native Windows UniKey `ukmacro.txt` Compatibility & CLI Management**:
  - `parseMacroStream` / `loadMacroFile` (`MacroFilePath`, default `~/.config/fcitx5/velokey-macros.txt`) supporting Windows CRLF, UTF-8 BOM, `; DO NOT DELETE THIS LINE***` headers, and both `:` and `=` delimiters.
  - Ready-to-import sample macro table installed at `/usr/share/doc/fcitx5-velokey/velokey-macros.sample.txt`.
  - `velokey-ctl macro {list|add|remove|import|enable|disable}` and `velokey-ctl backup` / `restore` commands.
- **Waybar Red/Blue Pill Theme & Instant Signal Refresh**:
  - Installed `/usr/share/doc/fcitx5-velokey/waybar-velokey.jsonc` and `/usr/share/doc/fcitx5-velokey/waybar-velokey.css` with automatic `pkill -RTMIN+8 waybar` notification from `velokey-ctl`.
- **Expanded Vietnamese Orthography & Typing Flexibility**:
  - Central Highlands & ethnic proper-noun orthography (`Đắk Lắk`, `Đăk Nông`, `Pắk Bó`, `Bắc Kạn`, `Kông Chro`, `Kơ-tu`) without regressing English `-k` auto-restore (`book`, `work`, `task`, `hawk`).
  - Split-circumflex typing order (`tieseng` → `tiếng`, `thuese` → `thuế`, `yeseu` → `yếu`, `quosoc` → `quốc`) while keeping English `-se`/`-re` restore (`use`, `user`, `pure`, `sure`).
  - Currency suffix (`500dd` / VNI `500d9` → `500đ`, `10.000dd` → `10.000đ`) while preserving hex literals (`0x500dd`) and git hashes (`500dd1f`).
  - Optional `AllowForeignConsonants` (`z, f, j, w` initial onsets: `zậy`, `vui zẻ`), ALL-CAPS `QuickStartConsonant` (`FAIR` → `PHẢI`, `JAS` → `GIÁ`, `WAS` → `QUÁ`), and double/triple-key undo escapes (`ff→f`, `jj→j`, `ww→w`, `ccc→cc`, `tuuu→tuu`).
- **Deep Developer Code-Smart Guards & Custom English Dictionary**:
  - `snake_case` & `SCREAMING_SNAKE_CASE` protection (`has_max`, `min_var`, `my_row_car`, `MAX_VAR`).
  - C++/Rust `::` scope resolution (`std::max`, `crate::var`) and `->` pointer member operators with LHS restoration (`this->has`, `car->move`) while preserving Vietnamese arrows (`Hà Nội -> Đà Nẵng`).
  - Transformed filename stem auto-restore before 58 code/archive/image/doc extensions (`test.cpp`, `test.conf`, `rust.rs`, `car.png`, `test.tar.gz`).
  - Shell env vars (`$VAR`, `${VAR_HAS}`), regex/C escapes (`\w+`, `\r\n`), LaTeX `\commands` (`\textbf{...}`), Linux dotfiles (`.conf`, `.bashrc`), and CSS class selectors (`.row`, `.car`).
  - User-configurable `EnglishWords` exclusion dictionary with exact case preservation.
- **Diagnostics, Packaging & Verification Suites**:
  - AUR `.SRCINFO` alongside `arch/PKGBUILD` (`provides`/`conflicts`).
  - Deep KDE Plasma 6 (`kwinrc`), Hyprland (`hyprland.conf`), Wayland Electron flags, macro file syntax, and Vietnamese font (`fc-list :lang=vi`) checks in `velokey-doctor`.
  - 3 new automated test suites: `test_cli_tools.sh` (42 CLI checks), `test_invariants` (1.11M Unicode scalar round-trips + 2M differential screen ops), and `test_bilingual_corpus` (6 real-world bilingual domains).

### Changed & Fixed
- **2.2x Engine Throughput Boost**: Replaced 144-branch `decodeVowel` scan with a compile-time `constexpr` O(1) lookup table (`kVowelDecodeLut[0x1F00]`), increasing throughput from `1.50M` to **`3.34M keys/sec`** (~`299 ns/key`).
- **JetBrains IDE Compatibility**: Automatically route `jetbrains-*` JBR IDEs (`CLion`, `IntelliJ`, `PyCharm`, `WebStorm`, `GoLand`, `Android Studio`) to `FakeBackspace` to avoid JBR's asynchronous `deleteSurroundingText` bug.
- **RFC 3629 UTF-8 & Bounded Memory Hardening**: Reject overlong UTF-8 sequences, UTF-16 surrogates, and truncated leads; cap tracked word buffers and synthetic backspace bursts at 64 codepoints for guaranteed O(1) latency/memory.
- **Strict Compiler & Test Isolation**: Eliminated all `-Wpedantic`, `-Wshadow`, `-Wconversion`, and `-Wsign-conversion` warnings under GCC 16, guarded `VeloKeyFactory::create` against standalone `AddonManager`, and isolated `XDG_CONFIG_HOME` in `test_fcitx5_integration`.

## [0.2.0] - 2026-12-08

### Added
- EVKey-style instant word-restore hotkey (`Shift+Escape`), Smart-Case macros, Quick Telex & Quick Start/End Consonants, Markdown `` `inline` `` / ```` ```fenced``` ```` code bypass, `func(` / `arr[` call restoration, unannounced mouse-jump detection, Steam/Proton/Wine `WASD` game bypass, wildcard `ExcludedApps`, FIFO `BackspaceDelayMs`, and 6 CTest suites.

## [0.1.0] - 2026-12-08

### Added
- Initial C++20 zero-preedit Windows-style (UniKey/EVKey) Vietnamese Fcitx5 addon (`libvelokey.so`), linguistic engine (`vn_engine`), Arch Linux installer (`install-arch.sh`, `arch/PKGBUILD`, `scripts/setup-arch.sh`), `velokey-ctl`, `velokey-doctor`, and `velokey-sim`.
