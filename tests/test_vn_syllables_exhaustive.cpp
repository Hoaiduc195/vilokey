#include "vn_engine.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#define VELOKEY_REQUIRE(expr)                                                  \
    do {                                                                     \
        if (!(expr)) {                                                       \
            std::cerr << "REQUIRE FAILED at " << __FILE__ << ":" << __LINE__ \
                      << ": " << #expr << "\n";                              \
            std::abort();                                                    \
        }                                                                    \
    } while (0)

using namespace velokey;

namespace {

// Base vowels: 0:a, 1:ă, 2:â, 3:e, 4:ê, 5:i, 6:o, 7:ô, 8:ơ, 9:u, 10:ư, 11:y
constexpr char32_t kVowelTable[12][6] = {
    {U'a', U'á', U'à', U'ả', U'ã', U'ạ'},
    {U'ă', U'ắ', U'ằ', U'ẳ', U'ẵ', U'ặ'},
    {U'â', U'ấ', U'ầ', U'ẩ', U'ẫ', U'ậ'},
    {U'e', U'é', U'è', U'ẻ', U'ẽ', U'ẹ'},
    {U'ê', U'ế', U'ề', U'ể', U'ễ', U'ệ'},
    {U'i', U'í', U'ì', U'ỉ', U'ĩ', U'ị'},
    {U'o', U'ó', U'ò', U'ỏ', U'õ', U'ọ'},
    {U'ô', U'ố', U'ồ', U'ổ', U'ỗ', U'ộ'},
    {U'ơ', U'ớ', U'ờ', U'ở', U'ỡ', U'ợ'},
    {U'u', U'ú', U'ù', U'ủ', U'ũ', U'ụ'},
    {U'ư', U'ứ', U'ừ', U'ử', U'ữ', U'ự'},
    {U'y', U'ý', U'ỳ', U'ỷ', U'ỹ', U'ỵ'},
};

int baseIndexOf(char32_t ch) {
    for (int b = 0; b < 12; ++b) {
        if (kVowelTable[b][0] == ch) return b;
    }
    return -1;
}

bool isFrontBase(int b) {
    return b == 3 || b == 4 || b == 5 || b == 11;
}

bool isModifiedBase(int b) {
    return b == 1 || b == 2 || b == 4 || b == 7 || b == 8 || b == 10;
}

bool isStopCoda(const std::string& coda) {
    return coda == "c" || coda == "ch" || coda == "p" || coda == "t";
}

std::string simulate(VnEngine& engine, const std::string& keys) {
    engine.reset();
    std::u32string screen;
    for (char ch : keys) {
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

struct RhymeSpec {
    std::u32string nuc;
    std::vector<std::string> codas;
};

// Compute expected UTF-8 syllable with modern tone placement
std::string buildExpectedSyllable(const std::u32string& onset,
                                  const std::u32string& nuc,
                                  const std::string& coda,
                                  int tone,
                                  bool modern_tone) {
    // Note: "gi" + "ê..." merges 'i' into "giê..." (already onset="gi", nuc="ê...")
    std::u32string w = onset;
    size_t nuc_offset = w.size();
    w.append(nuc);
    for (char c : coda) w.push_back(static_cast<char32_t>(static_cast<unsigned char>(c)));

    // Determine tone target within nuc (indices 0 .. nuc.size()-1)
    size_t target_in_nuc = 0;
    if (nuc.size() == 1) {
        target_in_nuc = 0;
    } else {
        size_t last_mod = std::u32string::npos;
        for (size_t i = 0; i < nuc.size(); ++i) {
            if (isModifiedBase(baseIndexOf(nuc[i]))) last_mod = i;
        }
        if (last_mod != std::u32string::npos) {
            target_in_nuc = last_mod;
        } else if (nuc.size() >= 3) {
            target_in_nuc = 1;
        } else if (!coda.empty()) {
            target_in_nuc = 1;
        } else {
            // 2 plain vowels, open syllable
            if ((nuc == U"oa" || nuc == U"oe" || nuc == U"uy")) {
                target_in_nuc = modern_tone ? 1 : 0;
            } else {
                target_in_nuc = 0;
            }
        }
    }

    size_t target_idx = nuc_offset + target_in_nuc;
    int b = baseIndexOf(w[target_idx]);
    VELOKEY_REQUIRE(b >= 0);
    w[target_idx] = kVowelTable[static_cast<size_t>(b)][static_cast<size_t>(tone)];
    return utf32ToUtf8(w);
}

std::string buildKeystrokes(const std::u32string& onset,
                            const std::u32string& nuc,
                            const std::string& coda,
                            int tone,
                            InputMethod method,
                            bool free_tone_end) {
    std::string keys;
    // Onset
    for (char32_t c : onset) {
        if (c == U'đ') {
            keys += (method == InputMethod::Telex) ? "dd" : "d9";
        } else {
            keys.push_back(static_cast<char>(c));
        }
    }

    auto appendToneKey = [&]() {
        if (tone == 0) return;
        if (method == InputMethod::Telex) {
            constexpr char kT[6] = {'\0', 's', 'f', 'r', 'x', 'j'};
            keys.push_back(kT[tone]);
        } else {
            keys.push_back(static_cast<char>('0' + tone));
        }
    };

    // Nucleus
    if (nuc == U"ươ") {
        keys += (method == InputMethod::Telex) ? "uow" : "u7o7";
    } else if (nuc == U"ươi") {
        keys += (method == InputMethod::Telex) ? "uowi" : "u7o7i";
    } else if (nuc == U"ươu") {
        keys += (method == InputMethod::Telex) ? "uowu" : "u7o7u";
    } else if (nuc == U"oă") {
        keys += (method == InputMethod::Telex) ? "oaw" : "oa8";
    } else if (nuc == U"oo") {
        keys += (method == InputMethod::Telex) ? "ooo" : "oo";
    } else {
        for (char32_t v : nuc) {
            int b = baseIndexOf(v);
            VELOKEY_REQUIRE(b >= 0);
            if (b == 0) keys += "a";
            else if (b == 1) keys += (method == InputMethod::Telex) ? "aw" : "a8";
            else if (b == 2) keys += (method == InputMethod::Telex) ? "aa" : "a6";
            else if (b == 3) keys += "e";
            else if (b == 4) keys += (method == InputMethod::Telex) ? "ee" : "e6";
            else if (b == 5) keys += "i";
            else if (b == 6) keys += "o";
            else if (b == 7) keys += (method == InputMethod::Telex) ? "oo" : "o6";
            else if (b == 8) keys += (method == InputMethod::Telex) ? "ow" : "o7";
            else if (b == 9) keys += "u";
            else if (b == 10) keys += (method == InputMethod::Telex) ? "uw" : "u7";
            else if (b == 11) keys += "y";
        }
    }

    if (!free_tone_end) {
        appendToneKey();
    }
    keys += coda;
    if (free_tone_end) {
        appendToneKey();
    }
    // Trailing space ensures word-boundary commit check does NOT erroneously auto-restore any valid syllable!
    keys.push_back(' ');
    return keys;
}

} // namespace

int main() {
    const std::vector<std::u32string> onsets = {
        U"", U"b", U"c", U"ch", U"d", U"đ", U"g", U"gh", U"gi", U"h", U"k",
        U"kh", U"l", U"m", U"n", U"ng", U"ngh", U"nh", U"p", U"ph", U"qu",
        U"r", U"s", U"t", U"th", U"tr", U"v", U"x"
    };

    const std::vector<RhymeSpec> rhymes = {
        {U"a", {"", "c", "ch", "m", "n", "ng", "nh", "p", "t"}},
        {U"ă", {"c", "m", "n", "ng", "p", "t"}},
        {U"â", {"c", "m", "n", "ng", "p", "t"}},
        {U"e", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"ê", {"", "c", "ch", "m", "n", "ng", "nh", "p", "t"}},
        {U"i", {"", "c", "ch", "m", "n", "nh", "p", "t"}},
        {U"o", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"ô", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"ơ", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"u", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"ư", {"", "c", "m", "n", "ng", "p", "t"}},
        {U"y", {"", "c", "ch", "m", "n", "nh", "p", "t"}},
        {U"ai", {""}}, {U"ao", {""}}, {U"au", {""}}, {U"ay", {""}},
        {U"ây", {""}}, {U"âu", {""}}, {U"eo", {""}}, {U"êu", {""}},
        {U"ia", {""}}, {U"iu", {""}}, {U"oi", {""}}, {U"ôi", {""}},
        {U"ơi", {""}}, {U"ua", {""}}, {U"ui", {""}}, {U"ưa", {""}},
        {U"ưi", {""}}, {U"ưu", {""}},
        {U"iê", {"c", "m", "n", "ng", "p", "t"}},
        {U"yê", {"c", "m", "n", "ng", "p", "t"}},
        {U"uô", {"c", "m", "n", "ng", "p", "t"}},
        {U"ươ", {"c", "m", "n", "ng", "p", "t"}},
        {U"oa", {"", "c", "ch", "m", "n", "ng", "nh", "p", "t"}},
        {U"oă", {"c", "m", "n", "ng", "p", "t"}},
        {U"oe", {"", "m", "n", "t"}},
        {U"uâ", {"c", "n", "ng", "p", "t"}},
        {U"uê", {"", "ch", "n", "nh", "t"}},
        {U"uy", {"", "c", "ch", "m", "n", "nh", "p", "t"}},
        {U"iêu", {""}}, {U"yêu", {""}}, {U"oai", {""}}, {U"oao", {""}},
        {U"oay", {""}}, {U"oeo", {""}}, {U"uây", {""}}, {U"uôi", {""}},
        {U"uya", {""}}, {U"uyu", {""}}, {U"ươi", {""}}, {U"ươu", {""}},
        {U"uyê", {"n", "t"}}
    };

    VnEngine telex_mod({InputMethod::Telex, true, true, true, true, true, false});
    VnEngine telex_cls({InputMethod::Telex, false, true, true, true, true, false});
    VnEngine vni_mod({InputMethod::Vni, true, true, true, true, true, false});

    size_t tested_simulations = 0;
    int failures = 0;

    for (const auto& onset : onsets) {
        for (const auto& r : rhymes) {
            int b0 = baseIndexOf(r.nuc[0]);
            // Apply Vietnamese orthographic compatibility between onset and nucleus
            if (onset == U"c" && isFrontBase(b0)) continue;
            if (onset == U"k" && !isFrontBase(b0)) continue;
            if ((onset == U"gh" || onset == U"ngh") && !(b0 == 3 || b0 == 4 || b0 == 5)) continue;
            if (onset == U"g" && (b0 == 3 || b0 == 4 || b0 == 11)) continue;
            if (onset == U"g" && b0 == 5 && r.nuc.size() >= 2) continue; // represented under onset "gi"
            if (onset == U"ng" && isFrontBase(b0)) continue;
            if (onset == U"gi" && (b0 == 5 || b0 == 11)) continue; // "gi" + "i..." merges into "g" + "i" or "gi" + "ê"
            if (onset == U"qu" && (b0 == 9 || b0 == 10 || r.nuc[0] == U'o')) continue; // no "quu", "quư", "quoa" (qu+ô is single ô)
            if ((r.nuc == U"oe" || r.nuc == U"oeo") &&
                !(onset.empty() || onset == U"h" || onset == U"kh" || onset == U"l" ||
                  onset == U"ng" || onset == U"nh" || onset == U"t" || onset == U"th" || onset == U"x")) {
                continue;
            }
            // 'y' / 'yê' / 'yêu' only stands with empty onset or 'qu' (or 'h'/'k'/'l'/'m'/'n'/'t'/'th'/'v' for single 'y')
            if ((r.nuc == U"yê" || r.nuc == U"yêu") && !onset.empty()) continue;

            for (const auto& coda : r.codas) {
                for (int tone = 0; tone < 6; ++tone) {
                    if (isStopCoda(coda) && tone != 1 && tone != 5) continue;

                    std::string exp_mod = buildExpectedSyllable(onset, r.nuc, coda, tone, true) + " ";
                    std::string exp_cls = buildExpectedSyllable(onset, r.nuc, coda, tone, false) + " ";

                    // 1. Telex free-tone at end (modern)
                    std::string k_telex_end = buildKeystrokes(onset, r.nuc, coda, tone, InputMethod::Telex, true);
                    std::string got1 = simulate(telex_mod, k_telex_end);
                    ++tested_simulations;
                    if (got1 != exp_mod) {
                        if (failures < 20) {
                            std::cerr << "FAIL Telex-End: keys=\"" << k_telex_end
                                      << "\" exp=\"" << exp_mod << "\" got=\"" << got1 << "\"\n";
                        }
                        ++failures;
                    }

                    // 2. Telex tone immediately after vowel (classic tone mode - tests dynamic tone shifting!)
                    std::string k_telex_mid = buildKeystrokes(onset, r.nuc, coda, tone, InputMethod::Telex, false);
                    std::string got2 = simulate(telex_cls, k_telex_mid);
                    ++tested_simulations;
                    if (got2 != exp_cls) {
                        if (failures < 20) {
                            std::cerr << "FAIL Telex-Mid-Classic: keys=\"" << k_telex_mid
                                      << "\" exp=\"" << exp_cls << "\" got=\"" << got2 << "\"\n";
                        }
                        ++failures;
                    }

                    // 3. VNI free-tone at end (modern)
                    std::string k_vni = buildKeystrokes(onset, r.nuc, coda, tone, InputMethod::Vni, true);
                    std::string got3 = simulate(vni_mod, k_vni);
                    ++tested_simulations;
                    if (got3 != exp_mod) {
                        if (failures < 20) {
                            std::cerr << "FAIL VNI: keys=\"" << k_vni
                                      << "\" exp=\"" << exp_mod << "\" got=\"" << got3 << "\"\n";
                        }
                        ++failures;
                    }
                }
            }
        }
    }

    // Extra config mode checks: Simple Telex (standalone_w = false), strict marking, flushWordBreak
    VnEngine simple_telex({InputMethod::Telex, true, true, true, true, false, false});
    VELOKEY_REQUIRE(simulate(simple_telex, "w ") == "w ");
    VELOKEY_REQUIRE(simulate(simple_telex, "www.archlinux.org ") == "www.archlinux.org ");
    VELOKEY_REQUIRE(simulate(simple_telex, "thuowng ") == "thương ");

    telex_mod.reset();
    for (char c : std::string("meet")) telex_mod.processChar(c);
    VELOKEY_REQUIRE(telex_mod.currentWordUtf8() == "mêt");
    EditResult wb = telex_mod.flushWordBreak();
    VELOKEY_REQUIRE(wb.handled && wb.delete_count == 2 && wb.commit_text == "eet");

    if (failures > 0) {
        std::cerr << failures << " failures out of " << tested_simulations << " exhaustive syllable simulations!\n";
        return 1;
    }

    std::cout << "All " << tested_simulations
              << " exhaustive Vietnamese syllable simulations (Telex + Classic + VNI) passed!\n";
    return 0;
}
