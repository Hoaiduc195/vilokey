# Security Policy

## Supported Versions

| Version | Supported |
| :--- | :---: |
| `0.3.x` | Yes |
| `< 0.3.0` | No |

## Built-in Security & Safety Guarantees

Because an Input Method Engine processes every keystroke in a user's desktop session, **VeloKey (`fcitx5-velokey`)** enforces strict defensive boundaries by design:

- **Zero Network & Zero Telemetry**: `libvelokey.so` and `velokey-sim` make zero network calls, spawn zero background processes, and log zero user keystrokes to disk or stdout/stderr.
- **Password Field Bypass**: Whenever an application advertises `fcitx::CapabilityFlag::Password`, `VeloKeyEngine::keyEvent` immediately clears any tracked word state and forwards raw keystrokes untouched without buffering.
- **Bounded O(1) Memory & Backspace Caps**: Active word buffers are hard-capped at 64 Unicode codepoints (`overflow_passthrough_`) and synthetic backspace bursts are hard-capped at 64 keys, preventing memory exhaustion or synthetic key floods on pasted megabyte tokens or held keys.
- **Strict RFC 3629 UTF-8 Codec**: Overlong UTF-8 encodings, UTF-16 surrogate halves (`U+D800..U+DFFF`), truncated multi-byte leads, and out-of-range codepoints (`> U+10FFFF`) are deterministically rejected.
- **Hidden Symbol Visibility**: `libvelokey.so` is compiled with `-fvisibility=hidden` (`CXX_VISIBILITY_PRESET hidden`), exporting solely `fcitx_addon_factory_instance` to prevent symbol interposition inside `fcitx5`.
- **Continuous Sanitizer Verification**: Every commit is tested against `AddressSanitizer`, `UndefinedBehaviorSanitizer`, and `ThreadSanitizer` across > 8.7M fuzzed and concurrent keystrokes.

## Reporting a Vulnerability

If you discover a security vulnerability (such as memory corruption, password-field keystroke leakage, or privilege escalation in packaging scripts), please report it privately via **[GitHub Private Vulnerability Reporting](https://github.com/Hoaiduc195/fcitx5-velokey/security/advisories/new)** rather than opening a public issue. We aim to acknowledge reports within 48 hours and ship a fix promptly.
