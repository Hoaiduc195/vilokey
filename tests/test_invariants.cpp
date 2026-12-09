#include "vn_engine.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#define VILOKEY_REQUIRE(expr)                                                                        \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            std::cerr << "[INVARIANT FAIL] " << __FILE__ << ":" << __LINE__ << " (" << #expr       \
                      << ")\n";                                                                    \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

namespace {

using namespace vilokey;

bool isStrictRfc3629Utf8(std::string_view s) {
    size_t i = 0;
    const size_t n = s.size();
    while (i < n) {
        unsigned char b0 = static_cast<unsigned char>(s[i]);
        if (b0 < 0x80) {
            ++i;
        } else if ((b0 & 0xE0) == 0xC0) {
            if (b0 < 0xC2 || i + 1 >= n) return false;
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            if ((b1 & 0xC0) != 0x80) return false;
            i += 2;
        } else if ((b0 & 0xF0) == 0xE0) {
            if (i + 2 >= n) return false;
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
            if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) return false;
            uint32_t cp = ((b0 & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
            if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
            i += 3;
        } else if ((b0 & 0xF8) == 0xF0) {
            if (b0 > 0xF4 || i + 3 >= n) return false;
            unsigned char b1 = static_cast<unsigned char>(s[i + 1]);
            unsigned char b2 = static_cast<unsigned char>(s[i + 2]);
            unsigned char b3 = static_cast<unsigned char>(s[i + 3]);
            if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) return false;
            uint32_t cp = ((b0 & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) | ((b2 & 0x3Fu) << 6) |
                          (b3 & 0x3Fu);
            if (cp < 0x10000 || cp > 0x10FFFF) return false;
            i += 4;
        } else {
            return false;
        }
    }
    return true;
}

std::string runKeys(const EngineConfig& cfg, std::string_view keys) {
    VnEngine engine(cfg);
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
            VILOKEY_REQUIRE(res.deleted_text.size() == res.delete_count);
            VILOKEY_REQUIRE(res.delete_count <= screen.size());
            VILOKEY_REQUIRE(screen.substr(screen.size() - res.delete_count) == res.deleted_text);
            screen.resize(screen.size() - res.delete_count);
            VILOKEY_REQUIRE(isStrictRfc3629Utf8(res.commit_text));
            screen.append(utf8ToUtf32(res.commit_text));
        }
    }
    return utf32ToUtf8(screen);
}

void testExhaustiveUnicodeCodecRoundTrip() {
    std::u32string single(1, U'\0');
    size_t tested = 0;
    for (uint32_t cp = 0; cp <= 0x10FFFF; ++cp) {
        if (cp >= 0xD800 && cp <= 0xDFFF) continue;
        single[0] = static_cast<char32_t>(cp);
        std::string u8 = utf32ToUtf8(single);
        VILOKEY_REQUIRE(isStrictRfc3629Utf8(u8));
        std::u32string back = utf8ToUtf32(u8);
        VILOKEY_REQUIRE(back == single);
        ++tested;
    }
    VILOKEY_REQUIRE(tested == 1112064u);
    std::cout << "  [OK] Exhaustive RFC 3629 UTF-8 <-> UTF-32 round-trip (" << tested
              << " scalar values)\n";
}

void testNonModifierPassthroughInvariant() {
    // 1. Telex non-modifier alphabet: letters without {a, e, o, d, w, s, f, r, x, j}
    {
        EngineConfig cfg;
        cfg.method = InputMethod::Telex;
        VnEngine engine(cfg);
        const std::string non_mod_stream =
            "bcghiklmnpqtuvy BCGHIKLMNPQTUVY 0123456789 !@#$%^&*()-_=+;:',.<>/?";
        for (char ch : non_mod_stream) {
            EditResult res = engine.processChar(ch);
            VILOKEY_REQUIRE(!res.handled);
        }
    }

    // 2. VNI non-digit alphabet: ALL ASCII letters + punctuation without digits '0'..'9'
    {
        EngineConfig cfg;
        cfg.method = InputMethod::Vni;
        VnEngine engine(cfg);
        const std::string vni_non_mod_stream =
            "The quick brown fox jumps over the lazy dog! Pack my box with five dozen liquor jugs.";
        for (char ch : vni_non_mod_stream) {
            EditResult res = engine.processChar(ch);
            VILOKEY_REQUIRE(!res.handled);
        }
    }
    std::cout << "  [OK] Pure non-modifier passthrough invariant (Telex & VNI)\n";
}

void testTelexVniCanonicalEquivalence() {
    struct PairCase {
        const char* telex;
        const char* vni;
        const char* expected;
    };

    const PairCase cases[] = {
        {"Tieengs Vieetj", "Tie6ng1 Vie6t5", "Tiếng Việt"},
        {"TIEENGS VIEETJ", "TIE6NG1 VIE6T5", "TIẾNG VIỆT"},
        {"Coongj hoaf Xax hooij Chur nghiax Vieetj Nam",
         "Co6ng5 hoa2 Xa4 ho6i5 Chu3 nghia4 Vie6t5 Nam",
         "Cộng hoà Xã hội Chủ nghĩa Việt Nam"},
        {"DDoocj laapj - Tuwj do - Hanhj phucs",
         "D9o6c5 la6p5 - Tu75 do - Hanh5 phuc1",
         "Độc lập - Tự do - Hạnh phúc"},
        {"Truwowngf Sown huwowngs daanx nguwowif thuwowng",
         "Tru7o7ng2 So7n hu7o7ng1 da6n4 ngu7o7i2 thu7o7ng",
         "Trường Sơn hướng dẫn người thương"},
        {"quoocs gia giuwx gifn quyeets taam giuwowngf",
         "quo6c1 gia giu74 gin2 quye6t1 ta6m giu7o7ng2",
         "quốc gia giữ gìn quyết tâm giường"},
        {"DDawks Lawks, DDawk Noong, Bawcs Kanj, Koong Chro",
         "D9a8k1 La8k1, D9a8k No6ng, Ba8c1 Kan5, Ko6ng Chro",
         "Đắk Lắk, Đăk Nông, Bắc Kạn, Kông Chro"},
        {"huwowu cao coor uoongs ruwowuj buwowu",
         "hu7o7u cao co63 uo6ng1 ru7o7u5 bu7o7u",
         "hươu cao cổ uống rượu bươu"},
        {"hoaf binhf, thuyr trieefu, tuyeetj vowif, khuyur tay",
         "hoa2 binh2, thuy3 trie6u2, tuye6t5 vo7i2, khuyu3 tay",
         "hoà bình, thuỷ triều, tuyệt vời, khuỷu tay"},
        {"500dd vaof ngayf 10.000dd",
         "500d9 vao2 ngay2 10.000d9",
         "500đ vào ngày 10.000đ"},
        {"nghieengs nghieeng nghieengf nghieengr nghieengx nghieengj",
         "nghie6ng1 nghie6ng nghie6ng2 nghie6ng3 nghie6ng4 nghie6ng5",
         "nghiếng nghiêng nghiềng nghiểng nghiễng nghiệng"},
        {"khuyeens khichs chuyeenr nhuwowngj thuyeets trinhf",
         "khuye6n1 khich1 chuye6n3 nhu7o7ng5 thuye6t1 trinh2",
         "khuyến khích chuyển nhượng thuyết trình"},
    };

    for (bool modern : {true, false}) {
        EngineConfig telex_cfg;
        telex_cfg.method = InputMethod::Telex;
        telex_cfg.modern_tone = modern;

        EngineConfig vni_cfg;
        vni_cfg.method = InputMethod::Vni;
        vni_cfg.modern_tone = modern;

        for (const auto& c : cases) {
            std::string out_telex = runKeys(telex_cfg, c.telex);
            std::string out_vni = runKeys(vni_cfg, c.vni);
            if (out_telex != out_vni) {
                std::cerr << "Telex vs VNI mismatch:\n  telex: '" << out_telex
                          << "'\n  vni:   '" << out_vni << "'\n";
            }
            VILOKEY_REQUIRE(out_telex == out_vni);
            if (modern) {
                if (out_telex != c.expected) {
                    std::cerr << "Expected mismatch:\n  actual:   '" << out_telex
                              << "'\n  expected: '" << c.expected << "'\n";
                }
                VILOKEY_REQUIRE(out_telex == c.expected);
            }
        }
    }
    std::cout << "  [OK] Telex <-> VNI canonical NFC equivalence (Modern & Classic tone placement)\n";
}

struct XorShift64 {
    uint64_t state = 0x9E3779B97F4A7C15ULL;
    uint64_t next() {
        uint64_t x = state;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        state = x;
        return x;
    }
};

void applyAndVerifyEdit(const EditResult& res, std::u32string& screen, char fallback_ch,
                        bool has_fallback) {
    if (!res.handled) {
        VILOKEY_REQUIRE(res.delete_count == 0);
        VILOKEY_REQUIRE(res.commit_text.empty());
        VILOKEY_REQUIRE(res.deleted_text.empty());
        if (has_fallback) {
            screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(fallback_ch)));
        }
        return;
    }

    VILOKEY_REQUIRE(res.deleted_text.size() == res.delete_count);
    VILOKEY_REQUIRE(res.delete_count <= screen.size());
    std::u32string actual_suffix = screen.substr(screen.size() - res.delete_count);
    if (actual_suffix != res.deleted_text) {
        std::cerr << "Screen suffix mismatch!\n"
                  << "  delete_count  = " << res.delete_count << "\n"
                  << "  actual_suffix = '" << utf32ToUtf8(actual_suffix) << "'\n"
                  << "  deleted_text  = '" << utf32ToUtf8(res.deleted_text) << "'\n"
                  << "  commit_text   = '" << res.commit_text << "'\n";
        VILOKEY_REQUIRE(actual_suffix == res.deleted_text);
    }
    screen.resize(screen.size() - res.delete_count);
    VILOKEY_REQUIRE(isStrictRfc3629Utf8(res.commit_text));
    screen.append(utf8ToUtf32(res.commit_text));
}

void testTwoMillionDifferentialScreenOperations() {
    std::vector<EngineConfig> configs;

    // Config 0: Standard Telex Modern
    {
        EngineConfig c;
        configs.push_back(c);
    }
    // Config 1: Standard VNI Classic
    {
        EngineConfig c;
        c.method = InputMethod::Vni;
        c.modern_tone = false;
        configs.push_back(c);
    }
    // Config 2: Full power user (Quick Telex + Quick Start/End + Brackets + Foreign + Macros + Custom EN)
    {
        EngineConfig c;
        c.bracket_shortcut = true;
        c.quick_telex = true;
        c.quick_start_consonant = true;
        c.quick_end_consonant = true;
        c.allow_foreign_consonants = true;
        c.enable_macro = true;
        c.macros = {{"vn", "Việt Nam"}, {"ko", "không"}, {"tphcm", "TP. Hồ Chí Minh"}};
        c.english_words = {" arch ", "pacman", "systemd", "wayland"};
        configs.push_back(c);
    }
    // Config 3: No spellcheck / raw permissive Telex
    {
        EngineConfig c;
        c.spell_check = false;
        c.auto_restore = false;
        configs.push_back(c);
    }

    // Weighted alphabet emphasizing Vietnamese modifiers, delimiters, code operators, and punctuation
    const std::string weighted_chars =
        "aaeeiioouuyyddssffrrxxjjww"
        "AAEEIIOOUUYYDDSSFFRRXXJJWW"
        "bcghklmnpqtvz0123456789"
        "     ...---:::///@$`\\[](){}!?,;\n";

    XorShift64 rng;
    constexpr size_t kOpsPerConfig = 500000; // 4 * 500,000 = 2,000,000 total operations

    for (size_t ci = 0; ci < configs.size(); ++ci) {
        VnEngine engine(configs[ci]);
        std::u32string screen;
        screen.reserve(256);

        for (size_t step = 0; step < kOpsPerConfig; ++step) {
            uint64_t r = rng.next();
            uint32_t action = static_cast<uint32_t>(r % 100);

            if (action < 84) {
                char ch = weighted_chars[(r >> 8) % weighted_chars.size()];
                EditResult res = engine.processChar(ch);
                applyAndVerifyEdit(res, screen, ch, true);
            } else if (action < 91) {
                // Backspace
                engine.onBackspace();
                if (!screen.empty()) screen.pop_back();
            } else if (action < 95) {
                // EVKey-style manual restoreCurrentWord()
                EditResult res = engine.restoreCurrentWord();
                applyAndVerifyEdit(res, screen, '\0', false);
            } else if (action < 98) {
                // flushWordBreak()
                EditResult res = engine.flushWordBreak();
                applyAndVerifyEdit(res, screen, '\0', false);
            } else {
                // Focus change / navigation reset
                engine.reset();
            }

            // Bounded O(1) buffer invariant
            const auto& cur_w = engine.currentWordUtf32();
            VILOKEY_REQUIRE(cur_w.size() <= 64);
            VILOKEY_REQUIRE(engine.currentRawAscii().size() <= 160);

            // Active word screen suffix invariant: if engine tracks a non-empty word, it MUST match screen suffix!
            if (!cur_w.empty()) {
                VILOKEY_REQUIRE(cur_w.size() <= screen.size());
                VILOKEY_REQUIRE(screen.substr(screen.size() - cur_w.size()) == cur_w);
            }

            // Periodically trim screen prefix (far before any tracked state) so vector stays L1-cache hot
            if (screen.size() > 512 && cur_w.empty()) {
                engine.reset();
                screen.clear();
            }
        }
    }

    std::cout << "  [OK] 2,000,000 differential screen-buffer operations verified with 0 suffix mismatches\n";
}

} // namespace

int main() {
    std::cout << "Running VnEngine algebraic & differential invariant suite...\n";
    testExhaustiveUnicodeCodecRoundTrip();
    testNonModifierPassthroughInvariant();
    testTelexVniCanonicalEquivalence();
    testTwoMillionDifferentialScreenOperations();
    std::cout << "All VnEngine invariant suites passed!\n";
    return 0;
}
