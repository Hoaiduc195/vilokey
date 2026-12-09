# Contributing to ViloKey (`fcitx5-vilokey`)

Thank you for your interest in contributing to **ViloKey**! Our goal is to make Vietnamese typing on Linux (Wayland & X11) feel every bit as instantaneous, predictable, and effortless as **UniKey / EVKey on Windows** — while adding first-class bilingual ergonomics for software engineers.

---

## Codebase Map

| Path | Responsibility |
| :--- | :--- |
| `src/vn_engine.h`, `src/vn_engine.cpp` | Pure C++20 linguistic & state-machine core (`vilokey::VnEngine`). Zero Fcitx5 / OS dependencies, `constexpr` O(1) vowel decode LUT (`3.34M keys/sec`), RFC 3629 UTF-8 codec, phonology validator, Bilingual Code-Smart Auto-Restore, and Smart-Case `ukmacro.txt` parser. |
| `src/vilokey.h`, `src/vilokey.cpp` | Fcitx5 `InputMethodEngineV2` addon (`libvilokey.so`). Hybrid `SurroundingText` verification + XKB hardware-keycode `22` `FakeBackspace` fallback, JetBrains/Omnibox/Electron quirk handling, per-window `VN`/`EN` sub-modes, `StatusArea` tray menu, and Steam/Proton/Wine `WASD` bypass. |
| `src/vilokey_sim.cpp` | Standalone CLI keystroke simulator (`vilokey-sim`) linked only against `vn_engine`. |
| `scripts/vilokey-ctl.sh` | Runtime controller, Telex/VNI hot-switcher, `ukmacro.txt` manager, Waybar JSON emitter (`RTMIN+8`), and config backup/restore CLI. |
| `scripts/vilokey-doctor.sh` | Automated Arch Linux environment, Wayland/X11, KDE/Hyprland/Electron, macro syntax, and Vietnamese font diagnostics tool. |
| `arch/PKGBUILD`, `arch/.SRCINFO` | Native Arch Linux / AUR package build & metadata. |
| `tests/` | 9 automated test suites covering unit, exhaustive 55,518 syllables, 2M-op differential invariants, 6-domain bilingual prose/code, CLI tools, multi-threading, benchmarks, and live `fcitx::Instance` runtime integration. |

---

## Design Principles

1. **Zero Preedit, Zero Flicker**: Never display an underlined composition preedit string. Every keystroke commits clean NFC UTF-8 directly, replacing prior codepoints only when a Vietnamese modifier or auto-restore triggers.
2. **Never Corrupt Surrounding Text**: Only invoke `deleteSurroundingText` when `SurroundingText` is valid, has no active selection, is not a URL bar or known broken JBR toolkit, and its exact UTF-32 suffix before the cursor matches `EditResult::deleted_text`. Otherwise, fall back seamlessly to XKB keycode `22` `FakeBackspace`.
3. **Bilingual Flow Without Mode-Switching**: Developers write English identifiers (`snake_case`, `CamelCase`, `std::max`, `this->has`, `$VAR`, `--test-dir`, `test.cpp`, `` `inline code` ``) interleaved with Vietnamese prose constantly. New linguistic rules must never regress English or code auto-restoration.
4. **O(1) Bounded Memory & Latency**: All per-keystroke paths must stay allocation-minimal and bounded (64-codepoint word cap) with zero warnings under `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror`.

---

## Local Build & Verification Checklist

Before opening a Pull Request, build and run all 9 test suites locally:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_FCITX5_ADDON=ON -DBUILD_TESTS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -Werror"
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

If you only modified `src/vn_engine.*` and do not have `Fcitx5Core` headers installed on your development machine, you can build and test the standalone engine and CLI suites directly:

```bash
cmake -B build -DBUILD_FCITX5_ADDON=OFF -DBUILD_TESTS=ON
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

If you modify `arch/PKGBUILD` (version, dependencies, conflicts), regenerate `arch/.SRCINFO` on Arch Linux via:

```bash
(cd arch && makepkg --printsrcinfo > .SRCINFO)
```
