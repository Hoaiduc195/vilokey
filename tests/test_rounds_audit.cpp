#include "vn_engine.h"

#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace velokey;

#define VELOKEY_REQUIRE(expr)                                                  \
    do {                                                                     \
        if (!(expr)) {                                                       \
            std::cerr << "REQUIRE FAILED at " << __FILE__ << ":" << __LINE__ \
                      << ": " << #expr << "\n";                              \
            std::abort();                                                    \
        }                                                                    \
    } while (0)

namespace {

int g_checks = 0;
int g_failures = 0;

std::string simulate(VnEngine& engine, const std::string& keys) {
    engine.reset();
    std::u32string screen;
    for (char ch : keys) {
        if (ch == '\b') {
            engine.onBackspace();
            if (!screen.empty()) screen.pop_back();
            continue;
        }
        EditResult res = engine.processChar(ch);
        if (!res.handled) {
            screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
        } else {
            VELOKEY_REQUIRE(res.delete_count <= screen.size());
            VELOKEY_REQUIRE(screen.substr(screen.size() - res.delete_count) == res.deleted_text);
            screen.resize(screen.size() - res.delete_count);
            screen.append(utf8ToUtf32(res.commit_text));
        }
    }
    return utf32ToUtf8(screen);
}

void check(VnEngine& eng, const std::string& keys, const std::string& expected, const char* tag) {
    ++g_checks;
    std::string got = simulate(eng, keys);
    if (got != expected) {
        std::cerr << "FAIL [" << tag << "]: keys=\"" << keys
                  << "\" expected=\"" << expected << "\" got=\"" << got << "\"\n";
        ++g_failures;
    }
}

// ============================================================================
// ROUND 1: CamelCase / PascalCase / Brand Names & Complex Vietnamese Casing
// ============================================================================
void runRound1CasingAndIdentifiers() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. ALL-CAPS Vietnamese headers & slogans
    check(telex,
          "COONGJ HOAF XAX HOOIJ CHUR NGHIAX VIEETJ NAM",
          "CỘNG HOÀ XÃ HỘI CHỦ NGHĨA VIỆT NAM",
          "r1-allcaps-1");
    check(telex,
          "DDOOCJ LAAPJ - TUWJ DO - HANHJ PHUCS",
          "ĐỘC LẬP - TỰ DO - HẠNH PHÚC",
          "r1-allcaps-2");
    check(telex,
          "TRUWOWNGF DDAIJ HOCJ BACHS KHOA",
          "TRƯỜNG ĐẠI HỌC BÁCH KHOA",
          "r1-allcaps-3");
    check(telex,
          "NGUOWIF VIEETJ DUNGF ARCH LINUX",
          "NGƯỜI VIỆT DÙNG ARCH LINUX",
          "r1-allcaps-4");
    check(telex, "KHUEECHS DDAIJ", "KHUẾCH ĐẠI", "r1-allcaps-5");
    check(telex, "THUOWR XUWAS", "THUỞ XỨA", "r1-allcaps-6");
    check(telex, "HOAWCJ LAF", "HOẶC LÀ", "r1-allcaps-7");
    check(telex, "TOANSZ", "TOAN", "r1-allcaps-clear-z");
    check(telex, "DDD AAA ASS WW", "DD AA AS W", "r1-allcaps-escapes");

    // 2. TitleCase & Fast-Shift ("DDi", "Ddi", "THuwowng")
    check(telex,
          "DDaf Nawxng, Haf Nooij, Huees, Saif Gofn, Haan Hanhj",
          "Đà Nẵng, Hà Nội, Huế, Sài Gòn, Hân Hạnh",
          "r1-titlecase");
    // Open 'â' with onset ("Hâ ") is invalid complete Vietnamese -> restores cleanly to "Haa "
    check(telex, "Haa ", "Haa ", "r1-invalid-open-circumflex-restore");
    check(telex, "Ddi Dduwowcj", "Đi Được", "r1-titlecase-Dd");
    check(telex, "THuwowng Mair", "THương Mải", "r1-double-shift-onset");

    // 3. CamelCase, PascalCase, and Tech Brand Identifiers (must NOT be mangled!)
    const std::vector<std::string> camel_and_brands = {
        "isA", "hasA", "noOp", "toS", "asI", "taA", "doIt", "goTo", "asIs",
        "useState", "useEffect", "useMemo", "useRef", "useCallback", "useContext",
        "isReady", "isValid", "isEmpty", "isActive", "isOnline", "hasNext", "hasRole",
        "toString", "valueOf", "parseInt", "parseFloat", "forEach", "indexOf",
        "setTimeout", "setInterval", "readFile", "writeFile", "querySelector",
        "getElementById", "addEventListener", "createWindow", "onKeyPress",
        "macOS", "iOS", "iPad", "iPhone", "eBay", "dBus", "xOrg", "vSync",
        "uBlock", "cMake", "WayBar", "HyprLand", "UniKey", "EVKey", "GitHub",
        "GitLab", "TypeScript", "JavaScript", "LibreOffice", "OpenAI", "DeepMind"
    };
    for (const auto& id : camel_and_brands) {
        check(telex, id, id, "r1-camelcase");
    }
}

// ============================================================================
// ROUND 2: Literary Text, URLs ("www."), Config Paths (.conf/.tar), Emails, Markdown
// ============================================================================
void runRound2LiteratureUrlsPathsAndMarkdown() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. Classical Vietnamese poetry (Truyện Kiều - Nguyễn Du)
    check(telex,
          "Trawm nawm trong coix nguowif ta, chuwx taif chuwx meenhj kheos laf ghets nhau. "
          "Trair qua mootj cuoocj beer daau, nhuwxng ddieeuf troong thaays maf ddau ddowsn lofng.",
          "Trăm năm trong cõi người ta, chữ tài chữ mệnh khéo là ghét nhau. "
          "Trải qua một cuộc bể dâu, những điều trông thấy mà đau đớn lòng.",
          "r2-truyen-kieu");

    // 2. Vietnamese slash pairs & numbered lists without spaces (must STAY Vietnamese!)
    check(telex, "anh/chij, oong/baf, baatj/tawts, xuaats/nhaapj",
          "anh/chị, ông/bà, bật/tắt, xuất/nhập", "r2-vn-slashes");
    check(telex, "1.ddi hocj 2.awn cowm", "1.đi học 2.ăn cơm", "r2-numbered-list-nospace");
    check(telex, "ddi hocj.veef nhaf", "đi học.về nhà", "r2-vn-period-nospace");
    check(telex, "ok.DDi thooi", "ok.Đi thôi", "r2-ascii-period-upper-vn");

    // 3. Smart URL "www." restore vs deliberate "ww " escape
    check(telex, "ww ", "w ", "r2-ww-space");
    check(telex, "www.archlinux.org ", "www.archlinux.org ", "r2-www-url-1");
    check(telex, "www.google.com.vn ", "www.google.com.vn ", "r2-www-url-2");
    check(telex, "WWW.GITHUB.COM ", "WWW.GITHUB.COM ", "r2-WWW-url-upper");
    check(telex, "https://wiki.archlinux.org/title/Fcitx5 ",
          "https://wiki.archlinux.org/title/Fcitx5 ", "r2-https-url");

    // 4. Linux config files (.conf, .tar, .bar, .has), Paths (/var/log, ~/..., ./...) & Emails / Git SSH URLs
    check(telex, "/etc/pacman.conf", "/etc/pacman.conf", "r2-pacman-conf");
    check(telex, "/var/log/pacman.log /etc/conf.d/fcitx5 ./conf/var",
          "/var/log/pacman.log /etc/conf.d/fcitx5 ./conf/var", "r2-unix-paths");
    check(telex, "~/.config/hypr/hyprland.conf", "~/.config/hypr/hyprland.conf", "r2-hypr-conf");
    check(telex, "~/.config/fcitx5/conf/velokey.conf", "~/.config/fcitx5/conf/velokey.conf", "r2-velokey-conf");
    check(telex, "makepkg.conf resolv.conf xorg.conf", "makepkg.conf resolv.conf xorg.conf", "r2-multi-conf");
    check(telex, "backup.tar.gz app.war foo.bar obj.has",
          "backup.tar.gz app.war foo.bar obj.has", "r2-extensions");
    check(telex, "hoaiduc@cor.vn admin@var.org", "hoaiduc@cor.vn admin@var.org", "r2-emails");
    check(telex, "git@github.com:user/fcitx5-velokey.git",
          "git@github.com:user/fcitx5-velokey.git", "r2-git-ssh");

    // 5. Markdown mixed Vietnamese + inline code + links
    check(telex,
          "**Tieengs Vieetj** *muwowtj maf* treen `pacman.conf` vaf [Arch Linux](www.archlinux.org)!",
          "**Tiếng Việt** *mượt mà* trên `pacman.conf` và [Arch Linux](www.archlinux.org)!",
          "r2-markdown");
}

// ============================================================================
// ROUND 3: Human Typo Corrections, Multi-Backspace Mid-Word Edits & VNI Numbers
// ============================================================================
void runRound3TypoFixesBackspaceAndVniNumbers() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});
    VnEngine vni({InputMethod::Vni, true, true, true, true, true, false});

    // 1. Tone & modifier overwrites (fixing wrong tone on the fly without Backspace)
    check(telex, "toanfs", "toán", "r3-tone-overwrite-1");
    check(telex, "toansf", "toàn", "r3-tone-overwrite-2");
    check(telex, "toanszf", "toàn", "r3-tone-clear-then-set");
    check(telex, "hoawcsj", "hoặc", "r3-stop-coda-tone-overwrite");
    check(telex, "taamw", "tăm", "r3-circumflex-to-breve");
    check(telex, "toosw", "tớ", "r3-o-circumflex-to-horn");

    // 2. Realistic mid-word Backspace surgeries
    check(telex, "nguyeexn\b\beenx", "nguyễn", "r3-bs-nguyen");
    check(telex, "truwowngf\b\bng", "trường", "r3-bs-truong");
    check(telex, "dduwowcj\bngf", "đường", "r3-bs-duoc-to-duong");
    check(telex, "windows\b\b\b\b\b\b\btieengs Vieetj", "tiếng Việt", "r3-bs-eng-to-vn");
    check(telex, "tieengs\b\b\b\b\bwindows", "windows", "r3-bs-vn-to-eng");
    check(telex, "tesst\b\b\b\btieengs", "tiếng", "r3-bs-escaped-reset");

    // 3. VNI mode mixed with version strings, IPs, dates, hashes, and Linux packages
    check(vni,
          "Phie6n ba3n v0.2.0 nga2y 2026-12-08 tre6n Arch Linux (aarch64 / x86_64)",
          "Phiên bản v0.2.0 ngày 2026-12-08 trên Arch Linux (aarch64 / x86_64)",
          "r3-vni-versions-dates");
    check(vni,
          "Ca2i fcitx5 gtk4 qt6 x11 wayland tre6n 192.168.1.1:8080",
          "Cài fcitx5 gtk4 qt6 x11 wayland trên 192.168.1.1:8080",
          "r3-vni-linux-pkgs-ip");
    check(vni,
          "Ma4 ba8m sha256 base64 utf8 ipv6 h264 mp3 mp4 win11 i7 i9",
          "Mã băm sha256 base64 utf8 ipv6 h264 mp3 mp4 win11 i7 i9",
          "r3-vni-tech-tokens");
    check(vni, "ta6m8", "tăm", "r3-vni-6-to-8");
    check(vni, "ta8m6", "tâm", "r3-vni-8-to-6");
    check(vni, "to6n7", "tơn", "r3-vni-6-to-7");
    check(vni, "to7n6", "tôn", "r3-vni-7-to-6");
    check(vni, "toan21", "toán", "r3-vni-tone-overwrite");
    check(vni, "toan102", "toàn", "r3-vni-clear-reapply");
}

// ============================================================================
// ROUND 4: 1,000,000 Multi-Config Adversarial Fuzz Keystrokes
// ============================================================================
void runRound4MillionKeystrokeFuzz() {
    std::mt19937_64 rng(0xFC175BEEFULL);
    const std::string alphabet =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,/@:-_[]{}'\"()\b\b\b\b\b";
    std::uniform_int_distribution<size_t> dist(0, alphabet.size() - 1);

    // 8 distinct configuration profiles × 500 sequences × 250 keys = 1,000,000 keystrokes
    for (int profile = 0; profile < 8; ++profile) {
        EngineConfig cfg;
        cfg.method = (profile & 1) ? InputMethod::Vni : InputMethod::Telex;
        cfg.modern_tone = (profile & 2) != 0;
        cfg.spell_check = (profile & 4) == 0;
        cfg.auto_restore = cfg.spell_check;
        cfg.standalone_w = (profile != 3);
        cfg.bracket_shortcut = (profile == 2);
        cfg.free_tone_marking = (profile != 6);

        VnEngine eng(cfg);
        for (int seq_i = 0; seq_i < 500; ++seq_i) {
            std::string keys;
            keys.reserve(250);
            for (int k = 0; k < 250; ++k) {
                keys.push_back(alphabet[dist(rng)]);
            }
            std::string out = simulate(eng, keys);
            VELOKEY_REQUIRE(utf32ToUtf8(utf8ToUtf32(out)) == out);
        }
    }
}

// ============================================================================
// ROUND 6: ALL-CAPS Backspace Raw Sync & Vietnamese Unicode Case Helpers
// ============================================================================
void runRound6AllCapsBackspaceAndCaseHelpers() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Previously, deleting accented char in ALL-CAPS rebuilt raw_ with lowercase 'w'/'d',
    // falsely triggering CamelCase on the next UPPERCASE letter!
    check(telex, "TRUWOWNGF\b\b\bOWNGF", "TRƯỜNG", "r6-allcaps-bs-truong");
    check(telex, "DDUWOWCJ\bNGF", "ĐƯỜNG", "r6-allcaps-bs-duong");
    check(telex, "DDUWOWCJ\b\bOWCJ", "ĐƯỢC", "r6-allcaps-bs-duoc");
    check(telex, "TIEENGS\b\b\bEES", "TIẾ", "r6-allcaps-bs-tie");
    check(telex, "TRUWOWNGF\b\b\bK", "TRUWK", "r6-allcaps-bs-eng-restore-preserves-caps");
    check(telex, "DDI\bK", "ĐK", "r6-allcaps-abbrev-dk");
    check(telex, "DDI\bF", "DDF", "r6-allcaps-bs-ddf");

    // Verify full 72-vowel + Đ/đ Unicode case round-trip
    VELOKEY_REQUIRE(toUpperVnChar(U'đ') == U'Đ' && toLowerVnChar(U'Đ') == U'đ');
    VELOKEY_REQUIRE(toUpperVnChar(U'ự') == U'Ự' && toLowerVnChar(U'Ự') == U'ự');
    VELOKEY_REQUIRE(toUpperVnChar(U'ẫ') == U'Ẫ' && toLowerVnChar(U'Ẫ') == U'ẫ');
    VELOKEY_REQUIRE(isLowerVnChar(U'ệ') && isUpperVnChar(U'Ệ'));
}

// ============================================================================
// ROUND 7: UniKey/EVKey Smart-Case Text Expansion Macros
// ============================================================================
void runRound7SmartCaseMacros() {
    EngineConfig cfg;
    cfg.method = InputMethod::Telex;
    cfg.enable_macro = true;
    cfg.macros = {
        parseMacroDefinition("ko=không"),
        parseMacroDefinition("dc=được"),
        parseMacroDefinition("đc=được"),
        parseMacroDefinition("vn=Việt Nam"),
        parseMacroDefinition("chxhcnvn=Cộng hoà Xã hội Chủ nghĩa Việt Nam"),
        parseMacroDefinition("btw:by the way"),
    };
    VnEngine eng(cfg);

    // Lowercase, TitleCase, and ALL-CAPS Smart Casing!
    check(eng, "ko ", "không ", "r7-macro-lower");
    check(eng, "Ko ", "Không ", "r7-macro-title");
    check(eng, "KO ", "KHÔNG ", "r7-macro-upper");
    check(eng, "dc ", "được ", "r7-macro-dc-lower");
    check(eng, "Dc ", "Được ", "r7-macro-dc-title");
    check(eng, "DC ", "ĐƯỢC ", "r7-macro-dc-upper");
    check(eng, "ddc ", "được ", "r7-macro-ddc-lower");
    check(eng, "Ddc ", "Được ", "r7-macro-ddc-title");
    check(eng, "DDC ", "ĐƯỢC ", "r7-macro-ddc-upper");
    check(eng, "vn, ", "Việt Nam, ", "r7-macro-vn-comma");
    check(eng, "VN! ", "VIỆT NAM! ", "r7-macro-vn-allcaps");
    check(eng, "CHXHCNVN.", "CỘNG HOÀ XÃ HỘI CHỦ NGHĨA VIỆT NAM.", "r7-macro-long-allcaps");
    check(eng, "Btw ", "By the way ", "r7-macro-colon-spec");

    // Paths must NOT expand macros!
    check(eng, "/etc/vn/ko ", "/etc/vn/ko ", "r7-no-macro-in-unix-path");
}

// ============================================================================
// ROUND 8: UniKey/EVKey Quick Telex & Quick Start/End Consonants
// ============================================================================
void runRound8QuickTelexAndQuickConsonants() {
    // 1. Quick Telex (cc->ch, gg->gi, kk->kh, nn->ng, pp->ph, qq->qu, tt->th, uu->ư)
    EngineConfig qt_cfg;
    qt_cfg.quick_telex = true;
    VnEngine qt(qt_cfg);

    check(qt, "ccao ", "chao ", "r8-qt-cc");
    check(qt, "ggas ", "giá ", "r8-qt-gg");
    check(qt, "kkoong ", "không ", "r8-qt-kk");
    check(qt, "nnuwowif ", "người ", "r8-qt-nn-onset");
    check(qt, "ppair ", "phải ", "r8-qt-pp");
    check(qt, "qqas ", "quá ", "r8-qt-qq");
    check(qt, "ttuwowng ", "thương ", "r8-qt-tt");
    check(qt, "tuu ", "tư ", "r8-qt-uu");
    check(qt, "hannf ", "hàng ", "r8-qt-nn-coda");
    check(qt, "saccj ", "sạch ", "r8-qt-cc-coda");

    // 2. Quick Start Consonant (f->ph, j->gi, w->qu) + Quick End Consonant (g->ng, h->nh, k->c)
    EngineConfig qsc_cfg;
    qsc_cfg.quick_start_consonant = true;
    qsc_cfg.quick_end_consonant = true;
    VnEngine qsc(qsc_cfg);

    check(qsc, "fair ", "phải ", "r8-qsc-f");
    check(qsc, "Fair ", "Phải ", "r8-qsc-F-title");
    check(qsc, "jf ", "gì ", "r8-qsc-jf");
    check(qsc, "jif ", "gì ", "r8-qsc-jif");
    check(qsc, "jas ", "giá ", "r8-qsc-jas");
    check(qsc, "was ", "quá ", "r8-qsc-was");
    check(qsc, "woocs ", "quốc ", "r8-qsc-woocs");
    check(qsc, "truwowfg ", "trường ", "r8-qec-g");
    check(qsc, "mifh ", "mình ", "r8-qec-h");
    check(qsc, "dduwowjk ", "được ", "r8-qec-k");
    // English auto-restore still works seamlessly even when quick consonants are ON!
    check(qsc, "file ", "file ", "r8-qsc-eng-file-restore");
    check(qsc, "windows ", "windows ", "r8-qsc-eng-windows-restore");
}

// ============================================================================
// ROUND 9: EVKey Instant Word-Restore ("tét" -> "test", "bể" -> "beer", "rút" -> "rust")
// ============================================================================
void runRound9ManualWordRestore() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    auto simWithRestoreChar = [&](const std::string& keys) {
        telex.reset();
        std::u32string screen;
        for (char ch : keys) {
            EditResult res = (ch == '\x1B') ? telex.restoreCurrentWord() : telex.processChar(ch);
            if (!res.handled) {
                if (ch != '\x1B') screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
            } else {
                VELOKEY_REQUIRE(res.delete_count <= screen.size());
                VELOKEY_REQUIRE(screen.substr(screen.size() - res.delete_count) == res.deleted_text);
                screen.resize(screen.size() - res.delete_count);
                screen.append(utf8ToUtf32(res.commit_text));
            }
        }
        return utf32ToUtf8(screen);
    };

    // '\x1B' simulates pressing Shift+Escape instant restore hotkey:
    VELOKEY_REQUIRE(simWithRestoreChar("test\x1B ") == "test ");
    VELOKEY_REQUIRE(simWithRestoreChar("beer\x1B ") == "beer ");
    VELOKEY_REQUIRE(simWithRestoreChar("rust\x1B-analyzer ") == "rust-analyzer ");
    VELOKEY_REQUIRE(simWithRestoreChar("car\x1Bs ") == "cars ");
    VELOKEY_REQUIRE(simWithRestoreChar("hair\x1B ") == "hair ");
    // When word is pure ASCII or empty, restoreCurrentWord() returns handled == false
    telex.reset();
    VELOKEY_REQUIRE(!telex.restoreCurrentWord().handled);
    telex.processChar('g');
    telex.processChar('i');
    telex.processChar('t');
    VELOKEY_REQUIRE(!telex.restoreCurrentWord().handled);
    ++g_checks;
}

// ============================================================================
// ROUND 10: Smart Code Context (`inline code` backticks & func( / arr[ restore)
// ============================================================================
void runRound10MarkdownBackticksAndCodeCalls() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. Inline Markdown backticks `...` auto-bypass Vietnamese inside backticks and resume right after!
    check(telex,
          "Hayx chayj leenhj `cargo test` hoawcj `tar -xvf test.tar` vaf suwar bieens `var` nhes!",
          "Hãy chạy lệnh `cargo test` hoặc `tar -xvf test.tar` và sửa biến `var` nhé!",
          "r10-inline-backticks");

    // 2. Triple fenced backticks ```...```
    check(telex,
          "Code maaux: ```let var = max(car, bar);``` chayj raats nhanh!",
          "Code mẫu: ```let var = max(car, bar);``` chạy rất nhanh!",
          "r10-triple-backticks");

    // 3. Typing '`' accidentally and pressing Backspace cancels backtick mode cleanly
    check(telex, "`\btieengs Vieetj", "tiếng Việt", "r10-backtick-backspace-cancel");

    // 4. Function calls & array subscripts outside backticks ("max(a, b)", "cos(x)", "pow(x, 2)", "now()", "var[0]")
    check(telex,
          "Goi hamf max(a, b) + cos(x) + pow(y, 2) + now() + test() + var[0] + row[i]",
          "Goi hàm max(a, b) + cos(x) + pow(y, 2) + now() + test() + var[0] + row[i]",
          "r10-func-calls-and-arrays");

    // 5. Normal Vietnamese parentheses WITH a space before '(' stay 100% Vietnamese!
    check(telex,
          "Haf Nooij (Vieetj Nam) cos phoos coor (raats ddepj)",
          "Hà Nội (Việt Nam) có phố cổ (rất đẹp)",
          "r10-vn-parens-with-space");
}

// ============================================================================
// ROUND 11: GNU/POSIX CLI '--long-flags' vs Hyphenated Vietnamese Words
// ============================================================================
void runRound11CliFlagsVsVietnameseHyphens() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. CLI double-hyphen long flags stay pure ASCII (even words like test, var, car, has, raw)
    check(telex,
          "ctest --test-dir build --output-on-failure --var=car --test-has",
          "ctest --test-dir build --output-on-failure --var=car --test-has",
          "r11-cli-long-flags");

    // 2. Quoted Vietnamese value after '--flag=' still types full Vietnamese!
    check(telex,
          "git commit --author=\"Nguyeexn Vawn A\" --test",
          "git commit --author=\"Nguyễn Văn A\" --test",
          "r11-cli-flag-quoted-vn");

    // 3. Hyphenated Vietnamese loanwords ("rơ-moóc", "quần soóc", "xoòng") & single-dash dialogue stay 100% Vietnamese!
    check(telex,
          "oo-too, pee-ddan, row-mooocs, quaanf sooocs, xooongf, vi-ruts, a-xits, ca-ra-oo-kee",
          "ô-tô, pê-đan, rơ-moóc, quần soóc, xoòng, vi-rút, a-xít, ca-ra-ô-kê",
          "r11-vn-hyphenated-words");
    check(telex, "-DDi hocj nhes! - DDuwowcj thooi!", "-Đi học nhé! - Được thôi!", "r11-vn-dialogue-dash");
}

// ============================================================================
// ROUND 16: ALL-CAPS QuickStartConsonant Promotion & Quick-Typing Undo Escapes
// ============================================================================
void runRound16QuickConsonantCapsAndUndo() {
    EngineConfig qsc_cfg;
    qsc_cfg.quick_start_consonant = true;
    VnEngine qsc(qsc_cfg);

    // ALL-CAPS vs TitleCase on single-key 2-letter expansions (F->PH/Ph, J->GI/Gi, W->QU/Qu)
    check(qsc, "FAIR ", "PHẢI ", "r16-qsc-FAIR-allcaps");
    check(qsc, "Fair ", "Phải ", "r16-qsc-Fair-title");
    check(qsc, "JAS ", "GIÁ ", "r16-qsc-JAS-allcaps");
    check(qsc, "Jas ", "Giá ", "r16-qsc-Jas-title");
    check(qsc, "WAS ", "QUÁ ", "r16-qsc-WAS-allcaps");
    check(qsc, "Was ", "Quá ", "r16-qsc-Was-title");
    check(qsc, "JIF ", "GÌ ", "r16-qsc-JIF-allcaps");

    // Double-key escape for QuickStartConsonant: ff->f, FF->F, jj->j, ww->w
    check(qsc, "ff ", "f ", "r16-qsc-undo-ff");
    check(qsc, "FF ", "F ", "r16-qsc-undo-FF");
    check(qsc, "jj ", "j ", "r16-qsc-undo-jj");
    check(qsc, "ww ", "w ", "r16-qsc-undo-ww");

    // Triple-key escape for QuickTelex: ccc->cc, kkk->kk, ttt->tt, uuu->uu, hannn->hann
    EngineConfig qt_cfg;
    qt_cfg.quick_telex = true;
    VnEngine qt(qt_cfg);
    check(qt, "ccc ", "cc ", "r16-qt-undo-ccc");
    check(qt, "kkk ", "kk ", "r16-qt-undo-kkk");
    check(qt, "ttt ", "tt ", "r16-qt-undo-ttt");
    check(qt, "tuuu ", "tuu ", "r16-qt-undo-uuu");
    check(qt, "hannn ", "hann ", "r16-qt-undo-coda-nnn");
    check(qt, "saccc ", "sacc ", "r16-qt-undo-coda-ccc");
}

// ============================================================================
// ROUND 17: Vietnamese Provinces & Ethnic Proper Nouns ("Đắk Lắk", "Bắc Kạn")
// ============================================================================
void runRound17VietnameseProvincesAndEthnicNames() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    check(telex, "DDawks Lawks ", "Đắk Lắk ", "r17-dak-lak");
    check(telex, "DDAWKS LAWKS ", "ĐẮK LẮK ", "r17-dak-lak-allcaps");
    check(telex, "DDawk Noong ", "Đăk Nông ", "r17-dak-nong-toneless");
    check(telex, "DDawks Noong ", "Đắk Nông ", "r17-dak-nong-toned");
    check(telex, "Pawks Bos ", "Pắk Bó ", "r17-pak-bo");
    check(telex, "Bawcs Kanj ", "Bắc Kạn ", "r17-bac-kan");
    check(telex, "BAWCS KANJ ", "BẮC KẠN ", "r17-bac-kan-allcaps");
    check(telex, "Koong Chro ", "Kông Chro ", "r17-kong-chro");
    check(telex, "Kow-tu ", "Kơ-tu ", "r17-ko-tu");

    // Ensure English '-k' words ("hawk ", "book", "work", "task", "karma", "koala") STILL auto-restore!
    check(telex, "hawk ", "hawk ", "r17-eng-hawk-restore");
    check(telex, "book work week task karma koala", "book work week task karma koala", "r17-eng-k-words");
}

// ============================================================================
// ROUND 18: Split-Circumflex Early Tone ("tieseng"->"tiếng") & Qu/Gi Permutations
// ============================================================================
void runRound18SplitCircumflexAndQuGiPermutations() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});
    VnEngine vni({InputMethod::Vni, true, true, true, true, true, false});

    // Split-circumflex where tone key is pressed between the 1st and 2nd vowel key:
    check(telex, "tieseng ", "tiếng ", "r18-split-circumflex-tieng");
    check(telex, "thuese ", "thuế ", "r18-split-circumflex-thue");
    check(telex, "yeseu ", "yếu ", "r18-split-circumflex-yeu");
    check(telex, "ddiejne ", "điện ", "r18-split-circumflex-dien");
    check(telex, "quosoc ", "quốc ", "r18-split-circumflex-quoc");
    check(telex, "quocos ", "quốc ", "r18-delayed-circumflex-quoc");
    check(telex, "gieseng ", "giếng ", "r18-split-circumflex-gieng");
    check(telex, "giese ", "giế ", "r18-split-circumflex-gie");

    // English words ending in -se / -re ("ties ", "use", "user", "pure", "hire", "rise") STILL restore!
    check(telex, "ties ", "ties ", "r18-eng-ties-boundary-restore");
    check(telex, "use user users pure sure hire tire wire rise wise",
          "use user users pure sure hire tire wire rise wise", "r18-eng-immediate-preserved");

    // VNI permutations on qu/gi/thuở/huơ/khuỷu
    check(vni, "quo6c1 ", "quốc ", "r18-vni-quoc-1");
    check(vni, "quoc61 ", "quốc ", "r18-vni-quoc-2");
    check(vni, "quo73 ", "quở ", "r18-vni-quo-horn");
    check(vni, "thuo73 ", "thuở ", "r18-vni-thuo");
    check(vni, "huo7 ", "huơ ", "r18-vni-huo");
    check(vni, "khuyu3 ", "khuỷu ", "r18-vni-khuyu");
}

// ============================================================================
// ROUND 19: Vietnamese Currency ("500đ", "10.000đ") vs Hex ("0x500dd") & Git Hashes
// ============================================================================
void runRound19VietnameseCurrencyVsHexAndHashes() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});
    VnEngine vni({InputMethod::Vni, true, true, true, true, true, false});

    check(telex, "Gias 500dd, 10.000dd, 1.500.000dd, 25,000DD!",
          "Giá 500đ, 10.000đ, 1.500.000đ, 25,000Đ!", "r19-currency-telex");
    check(vni, "Gia1 500d9, 150.000d9!", "Giá 500đ, 150.000đ!", "r19-currency-vni");

    // Triple 'd' / double '9' escapes back to raw
    check(telex, "500ddd ", "500dd ", "r19-currency-telex-escape");
    check(vni, "500d99 ", "500d9 ", "r19-currency-vni-escape");

    // Hex numbers and git commit hashes / UUIDs are never mangled!
    check(telex, "0x500dd 0X500DD 500dd1f 78aa7d53 deadbeef",
          "0x500dd 0X500DD 500dd1f 78aa7d53 deadbeef", "r19-hex-and-git-hashes");
    check(vni, "0x500d9 500d9a", "0x500d9 500d9a", "r19-vni-hex-and-hashes");
}

// ============================================================================
// ROUND 20: Optional Foreign Initial Consonants (z, f, j, w: "zậy", "vui zẻ")
// ============================================================================
void runRound20AllowForeignConsonantsOption() {
    EngineConfig cfg;
    cfg.allow_foreign_consonants = true;
    VnEngine slang(cfg);

    check(slang, "zaayj har, vui zer, xinh zuwx, banhs zeor, fair, jif!",
          "zậy hả, vui zẻ, xinh zữ, bánh zẻo, fải, jì!", "r20-slang-zfwj");

    // Non-Vietnamese rhymes/codas & non-adjacent tone conflicts STILL auto-restore!
    check(slang, "zeros zebra zone json file fork golf quiz cursor euros heros",
          "zeros zebra zone json file fork golf quiz cursor euros heros", "r20-eng-still-restores");
}

// ============================================================================
// ROUND 21: Shell Variables ($VAR, ${VAR}), Regex Escapes (\w+, \s+) & LaTeX
// ============================================================================
void runRound21ShellVarsRegexAndLatex() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Shell env vars stay pure ASCII while Vietnamese right after space works normally!
    check(telex,
          "echo $VAR $CAR ${VAR_HAS} $var_test ddi hocj 100$ dduwowcj",
          "echo $VAR $CAR ${VAR_HAS} $var_test đi học 100$ được",
          "r21-shell-env-vars");

    // Regex escapes (\w+, \s*, \d+, \b) & C escapes (\r\n\t) never turn '\w' into '\ư'!
    check(telex,
          "Bieeur thuwcs: \\w+\\s*\\d+\\r\\n\\t ",
          "Biểu thức: \\w+\\s*\\d+\\r\\n\\t ",
          "r21-regex-and-c-escapes");

    // LaTeX commands (\bar{x}, \var, \cos, \max, \textbf{Tiếng Việt}) protect command & keep braces Vietnamese!
    check(telex,
          "\\textbf{Tieengs Vieetj} vowis \\bar{x} + \\cos(x) + \\var",
          "\\textbf{Tiếng Việt} với \\bar{x} + \\cos(x) + \\var",
          "r21-latex-commands");
}

// ============================================================================
// ROUND 22: Linux Dotfiles (.conf, .var), CSS Selectors (.row), Ellipsis & Units
// ============================================================================
void runRound22DotfilesCssClassesEllipsisAndUnits() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});
    VnEngine vni({InputMethod::Vni, true, true, true, true, true, false});

    // 1. Linux dotfiles & CSS class selectors starting with a single dot stay ASCII!
    check(telex, "ls -a .conf .var .bashrc .zshrc .xprofile",
          "ls -a .conf .var .bashrc .zshrc .xprofile", "r22-linux-dotfiles");
    check(telex, ".row .car .bar .has { width: 100vw; }",
          ".row .car .bar .has { width: 100vw; }", "r22-css-selectors");

    // 2. Vietnamese ellipsis ("...đi thôi", "chờ đã...được rồi") stays 100% Vietnamese!
    check(telex, "...ddi thooi! Chowf ddax...dduwowcj rooif!",
          "...đi thôi! Chờ đã...được rồi!", "r22-vn-ellipsis");

    // 3. Numeric literals & CSS/C++/Rust units in both Telex and VNI
    check(telex, "2.5f 1.5s 2.5rem 100vh 100vw 60fps 144hz 0b1010 0o755 1e-5",
          "2.5f 1.5s 2.5rem 100vh 100vw 60fps 144hz 0b1010 0o755 1e-5", "r22-units-telex");
    check(vni, "2.5f 1.5s 2.5rem 100vh 60fps 144hz 0b1010 0o755 1e-5",
          "2.5f 1.5s 2.5rem 100vh 60fps 144hz 0b1010 0o755 1e-5", "r22-units-vni");
}

// ============================================================================
// ROUND 23: C++/Rust Scope '::' & Pointer Arrow '->' vs Vietnamese Arrows
// ============================================================================
void runRound23ScopeAndMemberArrowOperators() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. C++ / Rust scope resolution '::'
    check(telex, "std::max std::cos std::pow crate::var::has Self::car",
          "std::max std::cos std::pow crate::var::has Self::car", "r23-scope-resolution");

    // 2. C / C++ pointer member access '->' without space (restoring both LHS "this" and RHS "has"!)
    check(telex, "ptr->var this->has car->move row->next item->car",
          "ptr->var this->has car->move row->next item->car", "r23-pointer-arrow");

    // 3. Vietnamese single colon & Vietnamese text arrows ("Hà Nội -> Đà Nẵng", "A->Đi") stay Vietnamese!
    check(telex, "Vis duj:ddi hocj! Haf Nooij -> DDaf Nawxng (A->DDi thooi)",
          "Ví dụ:đi học! Hà Nội -> Đà Nẵng (A->Đi thôi)", "r23-vn-colon-and-arrows");
}

// ============================================================================
// ROUND 24: Smart Filename "<stem>.<ext>" Auto-Restore ("test.cpp", "rust.rs")
// ============================================================================
void runRound24SmartFilenameStemRestore() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Transformed stems followed by known code/document/archive/image extensions restore cleanly!
    check(telex,
          "g++ test.cpp && bash test.sh && rustc rust.rs && vim var.json test.conf car.png test.tar.gz ",
          "g++ test.cpp && bash test.sh && rustc rust.rs && vim var.json test.conf car.png test.tar.gz ",
          "r24-smart-filenames");
    check(telex, "test.\b tieengs", "tét tiếng", "r24-dot-backspace-safety");

    // Sloppy Vietnamese sentences without space after '.' ("đi học.về nhà", "ăn cá.rồi ngủ") STAY Vietnamese!
    check(telex, "ddi hocj.veef nhaf, awn cas.rooif ngur",
          "đi học.về nhà, ăn cá.rồi ngủ", "r24-vn-sentences-unharmed");
}

// ============================================================================
// ROUND 25: User-Customizable English Word Exclusion Dictionary
// ============================================================================
void runRound25CustomEnglishWordList() {
    EngineConfig cfg;
    cfg.english_words = {"rust", "test", "beer", "var"};
    VnEngine eng(cfg);

    // Custom dictionary words preserve exact casing while surrounding Vietnamese words work normally!
    check(eng,
          "Laapj trinhf Rust vaf rust chayj test, TEST! Uoongs Beer hay beer vowis bieens Var.",
          "Lập trình Rust và rust chạy test, TEST! Uống Beer hay beer với biến Var.",
          "r25-custom-english-dict");
}

// ============================================================================
// ROUND 26: Windows UniKey ukmacro.txt File Format Compatibility (BOM + CRLF)
// ============================================================================
void runRound26UnikeyMacroFileCompatibility() {
    // Simulate authentic Windows UniKey ukmacro.txt with UTF-8 BOM, CRLF (\r\n), ';DO NOT DELETE', URLs with '='
    std::string ukmacro_content =
        "\xEF\xBB\xBF;DO NOT DELETE THIS LINE***fv=1***\r\n"
        "# Custom comment line\r\n"
        "arch:https://archlinux.org/packages/?q=fcitx5\r\n"
        "hn:Hà Nội\r\n"
        "sg=Thành phố Hồ Chí Minh\r\n"
        "hn:Thủ đô Hà Nội\r\n"; // Later entry overrides earlier 'hn'

    std::istringstream iss(ukmacro_content);
    EngineConfig cfg;
    cfg.enable_macro = true;
    cfg.macros = parseMacroStream(iss);
    VELOKEY_REQUIRE(cfg.macros.size() == 3);

    VnEngine eng(cfg);
    check(eng, "hn ", "Thủ đô Hà Nội ", "r26-ukmacro-override-crlf");
    check(eng, "HN ", "THỦ ĐÔ HÀ NỘI ", "r26-ukmacro-allcaps");
    check(eng, "sg ", "Thành phố Hồ Chí Minh ", "r26-ukmacro-eq");
    check(eng, "arch ", "https://archlinux.org/packages/?q=fcitx5 ", "r26-ukmacro-colon-with-url-eq");
}

// ============================================================================
// ROUND 31: RFC 3629 Strict UTF-8 Decoder Hardening (Overlong, Surrogates, Truncated)
// ============================================================================
void runRound31Rfc3629Utf8Hardening() {
    // 1. Valid 4-byte emoji + Vietnamese NFC round-trip
    std::string valid = "Tiếng Việt 🚀🔥";
    VELOKEY_REQUIRE(utf32ToUtf8(utf8ToUtf32(valid)) == valid);

    // 2. Truncated lead byte followed by valid ASCII 'a' MUST NOT swallow 'a'!
    std::u32string trunc = utf8ToUtf32(std::string("\xC3" "a"));
    VELOKEY_REQUIRE(trunc.size() == 2 && trunc[0] == 0xFFFD && trunc[1] == U'a');

    // 3. Overlong 2-byte '/' (0xC0 0xAF) must be rejected to U+FFFD, never decoded to '/'!
    std::u32string overlong = utf8ToUtf32(std::string("\xC0\xAF"));
    for (char32_t cp : overlong) {
        VELOKEY_REQUIRE(cp == 0xFFFD);
    }

    // 4. UTF-16 surrogate 0xED 0xA0 0x80 (U+D800) must be rejected to U+FFFD
    std::u32string surr = utf8ToUtf32(std::string("\xED\xA0\x80"));
    for (char32_t cp : surr) {
        VELOKEY_REQUIRE(cp == 0xFFFD);
    }

    // 5. Out-of-range > U+10FFFF in utf32ToUtf8 produces clean valid UTF-8 U+FFFD
    std::u32string bad32 = {0xD800, 0x110000, U'đ'};
    std::u32string round32 = utf8ToUtf32(utf32ToUtf8(bad32));
    VELOKEY_REQUIRE(round32.size() == 3 && round32[0] == 0xFFFD && round32[1] == 0xFFFD && round32[2] == U'đ');
    ++g_checks;
}

// ============================================================================
// ROUND 32: Bounded Word Buffer Cap (50,000 Unspaced Characters O(1) Memory)
// ============================================================================
void runRound32BoundedBufferOverflowProtection() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Simulate holding down keys / pasting a 50,000-char JWT token without spaces, followed by Vietnamese
    std::string giant_token(50000, 'x');
    std::string input = giant_token + " tieengs Vieetj";
    std::string expected = giant_token + " tiếng Việt";
    check(telex, input, expected, "r32-50k-unspaced-cap");
}

} // namespace

int main() {
    runRound1CasingAndIdentifiers();
    runRound2LiteratureUrlsPathsAndMarkdown();
    runRound3TypoFixesBackspaceAndVniNumbers();
    runRound4MillionKeystrokeFuzz();
    runRound6AllCapsBackspaceAndCaseHelpers();
    runRound7SmartCaseMacros();
    runRound8QuickTelexAndQuickConsonants();
    runRound9ManualWordRestore();
    runRound10MarkdownBackticksAndCodeCalls();
    runRound11CliFlagsVsVietnameseHyphens();
    runRound16QuickConsonantCapsAndUndo();
    runRound17VietnameseProvincesAndEthnicNames();
    runRound18SplitCircumflexAndQuGiPermutations();
    runRound19VietnameseCurrencyVsHexAndHashes();
    runRound20AllowForeignConsonantsOption();
    runRound21ShellVarsRegexAndLatex();
    runRound22DotfilesCssClassesEllipsisAndUnits();
    runRound23ScopeAndMemberArrowOperators();
    runRound24SmartFilenameStemRestore();
    runRound25CustomEnglishWordList();
    runRound26UnikeyMacroFileCompatibility();
    runRound31Rfc3629Utf8Hardening();
    runRound32BoundedBufferOverflowProtection();

    if (g_failures > 0) {
        std::cerr << g_failures << " / " << g_checks << " checks FAILED in audit rounds!\n";
        return 1;
    }
    std::cout << "Audit rounds 1-4 passed (" << g_checks << " deterministic checks + 1,000,000 fuzz keystrokes)!\n";
    return 0;
}
