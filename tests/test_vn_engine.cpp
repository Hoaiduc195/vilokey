#include "vn_engine.h"

#include <cstdlib>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#define VILOKEY_REQUIRE(expr)                                                  \
    do {                                                                     \
        if (!(expr)) {                                                       \
            std::cerr << "REQUIRE FAILED at " << __FILE__ << ":" << __LINE__ \
                      << ": " << #expr << "\n";                              \
            std::abort();                                                    \
        }                                                                    \
    } while (0)

using namespace vilokey;

static std::string simulateTyping(VnEngine& engine, const std::string& keys) {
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
            if (res.delete_count > screen.size()) {
                std::cerr << "FATAL: delete_count (" << res.delete_count
                          << ") > screen.size() (" << screen.size() << ") on keys=\"" << keys << "\"\n";
                VILOKEY_REQUIRE(false);
            }
            std::u32string actual_suffix = screen.substr(screen.size() - res.delete_count);
            if (actual_suffix != res.deleted_text) {
                std::cerr << "FATAL: deleted_text mismatch on keys=\"" << keys
                          << "\" actual_suffix=\"" << utf32ToUtf8(actual_suffix)
                          << "\" expected_deleted=\"" << utf32ToUtf8(res.deleted_text) << "\"\n";
                VILOKEY_REQUIRE(false);
            }
            screen.resize(screen.size() - res.delete_count);
            std::u32string ins = utf8ToUtf32(res.commit_text);
            screen.append(ins);
        }
    }
    return utf32ToUtf8(screen);
}

static int g_failures = 0;
static int g_checks = 0;

static void check(VnEngine& eng, const std::string& keys, const std::string& expected, const char* ctx = "") {
    ++g_checks;
    std::string got = simulateTyping(eng, keys);
    if (got != expected) {
        std::cerr << "FAIL [" << ctx << "]: keys=\"" << keys << "\" expected=\"" << expected
                  << "\" got=\"" << got << "\"\n";
        ++g_failures;
    }
}

static void testCoreVietnameseTelex() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Basic Telex vowels & đ
    check(telex, "tieengs Vieetj", "tiếng Việt", "basic");
    check(telex, "ddi hocj", "đi học", "basic");
    check(telex, "DDi", "Đi", "case");
    check(telex, "Ddi", "Đi", "case");
    check(telex, "DDI HOCJ", "ĐI HỌC", "allcaps");
    check(telex, "TIEENGS VIEETJ", "TIẾNG VIỆT", "allcaps");

    // All 4 ways of typing "ươ" words
    check(telex, "thuowng", "thương", "uo-1");
    check(telex, "thuongw", "thương", "uo-2");
    check(telex, "thuwong", "thương", "uo-3");
    check(telex, "thuwowng", "thương", "uo-4");

    check(telex, "truwowngf", "trường", "truong-1");
    check(telex, "truowngf", "trường", "truong-2");
    check(telex, "truwongf", "trường", "truong-3");
    check(telex, "truongwf", "trường", "truong-4");
    check(telex, "truowfng", "trường", "truong-5");

    check(telex, "nuowcs", "nước", "nuoc-1");
    check(telex, "nuwocs", "nước", "nuoc-2");
    check(telex, "nuocws", "nước", "nuoc-3");
    check(telex, "dduowcj", "được", "duoc-1");
    check(telex, "dduwocj", "được", "duoc-2");
    check(telex, "dduocwj", "được", "duoc-3");

    check(telex, "nguowif", "người", "nguoi-1");
    check(telex, "nguwoif", "người", "nguoi-2");
    check(telex, "nguoiwf", "người", "nguoi-3");
    check(telex, "nguwowif", "người", "nguoi-4");
    check(telex, "nguowfi", "người", "nguoi-5");

    check(telex, "huowu", "hươu", "huou-1");
    check(telex, "huouw", "hươu", "huou-2");
    check(telex, "huwou", "hươu", "huou-3");
    check(telex, "ruowuj", "rượu", "ruou-1");
    check(telex, "ruouwj", "rượu", "ruou-2");
    check(telex, "ruwouj", "rượu", "ruou-3");
    check(telex, "buowus", "bướu", "buou-1");
    check(telex, "buouws", "bướu", "buou-2");

    // Special Vietnamese orthography: "thuở" & "huơ" vs "thương" & "hương"
    check(telex, "thuowr", "thuở", "thuo-ortho");
    check(telex, "huow", "huơ", "huo-ortho");
    check(telex, "huowng", "hương", "huong");
    check(telex, "thuowcs", "thước", "thuoc");

    // oa / oă / oe / oo clusters ("hoặc", "xoắn", "ngoằn ngoèo", "xoong")
    check(telex, "hoawcj", "hoặc", "oac-1");
    check(telex, "hoacwj", "hoặc", "oac-2");
    check(telex, "hoajwc", "hoặc", "oac-3");
    check(telex, "xoawsn", "xoắn", "xoan-1");
    check(telex, "xoawns", "xoắn", "xoan-2");
    check(telex, "xoansw", "xoắn", "xoan-3");
    check(telex, "ngoawnf ngoeof", "ngoằn ngoèo", "ngoan-ngoeo");
    check(telex, "bawn khoawn", "băn khoăn", "ban-khoan");
    check(telex, "xooong", "xoong", "xoong");
    check(telex, "booong tauf", "boong tàu", "boong");

    // qu and gi clusters
    check(telex, "quas", "quá", "qu");
    check(telex, "qusa", "quá", "qu-early-tone");
    check(telex, "quys", "quý", "quy");
    check(telex, "quyr", "quỷ", "quy");
    check(telex, "quynhf", "quỳnh", "quynh");
    check(telex, "quyts", "quýt", "quyt");
    check(telex, "quoocs gia", "quốc gia", "quoc-gia");
    check(telex, "quawts", "quắt", "quat");
    check(telex, "quowr", "quở", "quo");
    check(telex, "quais", "quái", "quai");
    check(telex, "queoj", "quẹo", "queo");

    check(telex, "gias", "giá", "gi");
    check(telex, "gifa", "già", "gi-early-tone");
    check(telex, "gif", "gì", "gi");
    check(telex, "ginf", "gìn", "gin");
    check(telex, "gieengs", "giếng", "gieng");
    check(telex, "gienges", "giếng", "gieng-delayed");
    check(telex, "gieets", "giết", "giet");
    check(telex, "gieecs", "giếc", "giec");
    check(telex, "gieeux", "giễu", "gieu");
    check(telex, "giowf", "giờ", "gio");
    check(telex, "thees giowis", "thế giới", "gioi");
    check(telex, "giuwx", "giữ", "giu");
    check(telex, "giuwax", "giữa", "giua-1");
    check(telex, "giuawx", "giữa", "giua-2");
    check(telex, "giuowngf", "giường", "giuong");
    check(telex, "giups ddowx", "giúp đỡ", "giup");
    check(telex, "giauf cos", "giàu có", "giau");

    // Complex 3-vowel & delayed circumflex words
    check(telex, "nghieeng", "nghiêng", "3v");
    check(telex, "nguyeexn", "nguyễn", "3v");
    check(telex, "nguyenex", "nguyễn", "3v-delayed");
    check(telex, "chuyeenj", "chuyện", "3v");
    check(telex, "khuya", "khuya", "3v");
    check(telex, "khuyur", "khuỷu", "3v");
    check(telex, "khuaay", "khuây", "3v");
    check(telex, "khueechs ddaij", "khuếch đại", "uê-ch");
    check(telex, "ngueechj ngoacj", "nguệch ngoạc", "uê-ch-2");
    check(telex, "baang khuaang", "bâng khuâng", "uâ-ng");
    check(telex, "ddieenj", "điện", "ddien-1");
    check(telex, "ddienej", "điện", "ddien-delayed");
    check(telex, "tuaanf", "tuần", "tuan-1");
    check(telex, "tuanaf", "tuần", "tuan-delayed");
    check(telex, "cuoois", "cuối", "cuoi-1");
    check(telex, "cuoios", "cuối", "cuoi-delayed");
    check(telex, "cusooi", "cuối", "cuoi-early-tone");

    // Standalone w & Vietnamese shorthand & chat abbreviations
    check(telex, "tuw", "tư", "w");
    check(telex, "wa", "ưa", "w");
    check(telex, "mawts", "mắt", "w");
    check(telex, "tw ", "tư ", "shorthand-tw");
    check(telex, "nhw ", "như ", "shorthand-nhw");
    check(telex, "ko ddc ddaau", "ko đc đâu", "chat-abbrev");
    check(telex, "ddk hocj owr ddh", "đk học ở đh", "chat-abbrev-2");

    // Dynamic tone shifting: Modern vs Classic tone
    check(telex, "toasn", "toán", "free-tone");
    check(telex, "toans", "toán", "free-tone");
    check(telex, "tosan", "toán", "early-tone");
    check(telex, "hoangf", "hoàng", "free-tone");
    check(telex, "hofang", "hoàng", "early-tone");
    check(telex, "hoaf", "hoà", "modern");
    check(telex, "hofa", "hoà", "modern-early");
    check(telex, "thuyr", "thuỷ", "modern");
    check(telex, "thury", "thuỷ", "modern-early");

    VnEngine classic({InputMethod::Telex, false, true, true, true, true, false});
    check(classic, "hoaf", "hòa", "classic");
    check(classic, "thuyr", "thủy", "classic");
    check(classic, "quys", "quý", "classic-quy");
    check(classic, "hoafn", "hoàn", "classic-shift-coda");
    check(classic, "toafn", "toàn", "classic-shift-coda");
    check(classic, "toasn", "toán", "classic-shift-coda");
    check(classic, "khoasi", "khoái", "classic-shift-3v");
    check(classic, "huyfnh", "huỳnh", "classic-shift-coda");
}

static void testUndoAndEscapeSequences() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Double-key undo & multi-repeat lock
    check(telex, "ddd", "dd", "undo-d");
    check(telex, "dddd", "ddd", "undo-d-4");
    check(telex, "Ddd", "Dd", "undo-Dd");
    check(telex, "DDD", "DD", "undo-DD");
    check(telex, "aaa", "aa", "undo-a");
    check(telex, "aaaa", "aaa", "undo-a-4");
    check(telex, "eee", "ee", "undo-e");
    check(telex, "eeee", "eee", "undo-e-4");
    check(telex, "ooo", "oo", "undo-o");
    check(telex, "oooo", "ooo", "undo-o-4");
    check(telex, "ass", "as", "undo-s");
    check(telex, "asss", "ass", "undo-s-3");
    check(telex, "giff", "gif", "undo-f");
    check(telex, "aww", "aw", "undo-aw");
    check(telex, "tuww", "tuw", "undo-uw");
    check(telex, "ww", "w", "undo-standalone-w");
    check(telex, "www", "ww", "undo-standalone-w-3");
    check(telex, "wwww", "www", "undo-standalone-w-4");
    check(telex, "WW", "W", "undo-standalone-W");
    check(telex, "Ww", "W", "undo-standalone-Ww");
    check(telex, "tww", "tw", "undo-onset-w");
    check(telex, "tesst ", "test ", "escape-tesst");
    check(telex, "varr ", "var ", "escape-varr");
    check(telex, "toansz", "toan", "clear-tone-z");

    // Optional bracket shortcuts '[' -> 'ư', ']' -> 'ơ'
    VnEngine bracket_eng({InputMethod::Telex, true, true, true, true, true, true});
    check(bracket_eng, "t[", "tư", "bracket-u");
    check(bracket_eng, "t]", "tơ", "bracket-o");
    check(bracket_eng, "th[]ng", "thương", "bracket-uong");
    check(bracket_eng, "[[", "[", "bracket-escape-u");
    check(bracket_eng, "]]", "]", "bracket-escape-o");
    // Default engine never touches brackets in code!
    check(telex, "items[0]", "items[0]", "default-no-bracket");
    check(telex, "vec[1]", "vec[1]", "default-no-bracket-2");
}

static void testBackspaceAndEditing() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    check(telex, "tieengs\b\bng", "tiếng", "bs-coda");
    check(telex, "tieeng\bg", "tiêng", "bs-1");
    check(telex, "tieengs\b\b\b\b\bsoftware", "software", "bs-full-clear-raw-sync");
    check(telex, "boo\book", "book", "bs-modified-vowel-raw-sync");
    check(telex, "truwowngf\b\b\bongf", "trường", "bs-partial-cluster");
    check(telex, "ddi\bi", "đi", "bs-keep-d");
    check(telex, "dd\bddi", "đi", "bs-delete-d");
}

static void testEnglishAndLinuxDeveloperCorpus() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // Words that must auto-restore WITHOUT even needing a trailing space
    const std::vector<std::string> immediate_english = {
        "windows", "Windows", "software", "hardware", "firmware", "browser",
        "class", "testing", "tests", "lists", "posts", "hosts", "costs",
        "arch", "Arch", "linux", "Linux", "pacman", "makepkg", "sudo",
        "bash", "zsh", "fish", "systemctl", "journalctl", "hyprland", "wayland",
        "xorg", "sway", "plasma", "gnome", "kitty", "alacritty", "wezterm",
        "konsole", "neovim", "nvim", "vim", "emacs", "tmux", "git", "github",
        "docker", "podman", "cmake", "ninja", "meson", "clang", "rustc", "rustup", "cargo",
        "python", "node", "chrome", "firefox", "discord", "vscode", "electron",
        "kernel", "driver", "network", "wifi", "Wifi", "web", "Web", "win", "Win",
        "with", "will", "work", "word", "world", "week", "wait", "way", "water",
        "window", "aware", "awake", "away", "always", "swap", "swim", "sweet",
        "switch", "twin", "use", "user", "users", "used", "useful",
        "pure", "cure", "sure", "lure", "hire", "tire", "wire", "rise", "wise",
        "core", "more", "bore", "sore", "rose", "nose", "dose", "pose",
        "care", "bare", "dare", "rare", "tomorrow", "coworker", "power", "tower", "lower",
        "our", "hour", "tour", "your", "pour", "sour",
        "four", "course", "source", "force", "service", "version", "person",
        "render", "filter", "folder", "order", "border", "server", "client",
        "book", "look", "took", "hook", "cook", "good", "food", "wood", "need",
        "feed", "seed", "weed", "speed", "feet", "tool", "cool", "pool", "bool",
        "task", "mask", "desk", "disk", "risk", "push", "rush", "bush", "dish",
        "wish", "wash", "cash", "dash", "hash", "mesh", "base", "case", "part",
        "cart", "dart", "mart", "port", "sort", "short", "sport", "start",
        "hurt", "curl", "url", "next", "text", "exit", "return", "struct",
        "const", "static", "void", "switch", "break", "default", "continue",
        "while", "for", "else", "try", "catch", "throw", "new", "delete",
        "true", "false", "null", "nullptr", "import", "export", "from", "async",
        "await", "function", "typeof", "interface", "public", "private",
        "protected", "virtual", "override", "final", "template", "typename",
        "namespace", "using", "include", "define", "pragma",
        "w3c", "web3", "aarch64", "x86_64", "utf8", "base64", "sha256"
    };

    for (const auto& w : immediate_english) {
        check(telex, w, w, "eng-immediate");
    }

    // Words that are valid prefixes mid-word (e.g. "mêt" for "mệt", "ră" for "răm")
    // and auto-restore cleanly on word boundary (Space / punctuation)
    const std::vector<std::string> boundary_english = {
        "meet ", "deep ", "keep ", "root ", "boot ", "loop ",
        "raw ", "saw ", "law ", "two ",
        "meet.", "raw, ", "two/three "
    };
    for (const auto& w : boundary_english) {
        check(telex, w, w, "eng-boundary");
    }
}

static void testMixedRealWorldSentences() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    check(
        telex,
        "Chaof muwngf banj ddeens vowis Arch Linux! Booj gox tieengs Vieetj fcitx5-vilokey "
        "hoatj ddoongj muwowtj maf treen Hyprland, Wayland, Chrome, Discord vaf VS Code.",
        "Chào mừng bạn đến với Arch Linux! Bộ gõ tiếng Việt fcitx5-vilokey "
        "hoạt động mượt mà trên Hyprland, Wayland, Chrome, Discord và VS Code.",
        "sentence-1");

    check(
        telex,
        "Thuowr xuwa owr truwowngf ddaij hocj Bachs Khoa, chungs tooi thuwowngf xuyeen "
        "dungf bash, git, pacman, makepkg vaf docker ddeer phats trieenr phaanf meemf.",
        "Thuở xưa ở trường đại học Bách Khoa, chúng tôi thường xuyên "
        "dùng bash, git, pacman, makepkg và docker để phát triển phần mềm.",
        "sentence-2");
}

static void testVniMode() {
    VnEngine vni({InputMethod::Vni, true, true, true, true, true, false});

    check(vni, "tie6ng1 Vie6t5", "tiếng Việt", "vni");
    check(vni, "d9i hoc5", "đi học", "vni");
    check(vni, "D9i", "Đi", "vni-case");
    check(vni, "thu7o7ng", "thương", "vni");
    check(vni, "thu7ong", "thương", "vni-single-7");
    check(vni, "tru7o7ng2", "trường", "vni");
    check(vni, "ngu7o7i2", "người", "vni");
    check(vni, "hoac85", "hoặc", "vni-oac");
    check(vni, "hoa8c5", "hoặc", "vni-oac-2");
    check(vni, "ma8t1", "mắt", "vni");
    check(vni, "toan10", "toan", "vni-clear-tone");
    check(vni, "d99", "d9", "vni-undo-9");
    check(vni, "a66", "a6", "vni-undo-6");
    check(vni, "u77", "u7", "vni-undo-7");
    check(vni, "a88", "a8", "vni-undo-8");
    check(vni, "a11", "a1", "vni-undo-1");
}

static void testFuzzInvariants() {
    std::mt19937 rng(20261208);
    const std::string alphabet =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,/-_[];'()\b\b\b\b";
    std::uniform_int_distribution<size_t> dist(0, alphabet.size() - 1);

    for (int mode = 0; mode < 4; ++mode) {
        EngineConfig cfg;
        cfg.method = (mode % 2 == 0) ? InputMethod::Telex : InputMethod::Vni;
        cfg.spell_check = (mode < 3);
        cfg.auto_restore = (mode < 2);
        cfg.bracket_shortcut = (mode == 0);
        VnEngine eng(cfg);

        for (int trial = 0; trial < 500; ++trial) {
            std::string seq;
            seq.reserve(200);
            for (int k = 0; k < 200; ++k) {
                seq.push_back(alphabet[dist(rng)]);
            }
            std::string out = simulateTyping(eng, seq);
            // Round-trip UTF-8 <-> UTF-32 integrity check
            VILOKEY_REQUIRE(utf32ToUtf8(utf8ToUtf32(out)) == out);
        }
    }
}

int main() {
    testCoreVietnameseTelex();
    testUndoAndEscapeSequences();
    testBackspaceAndEditing();
    testEnglishAndLinuxDeveloperCorpus();
    testMixedRealWorldSentences();
    testVniMode();
    testFuzzInvariants();

    if (g_failures > 0) {
        std::cerr << g_failures << " / " << g_checks << " test checks FAILED!\n";
        return 1;
    }
    std::cout << "All " << g_checks << " Vietnamese/English checks + 400,000 fuzz keystrokes passed!\n";
    return 0;
}
