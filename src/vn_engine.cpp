#include "vn_engine.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <initializer_list>
#include <istream>
#include <string_view>

namespace vilokey {

namespace {

// Base vowels: 0:a, 1:ă, 2:â, 3:e, 4:ê, 5:i, 6:o, 7:ô, 8:ơ, 9:u, 10:ư, 11:y
// Tone: 0:none, 1:sắc, 2:huyền, 3:hỏi, 4:ngã, 5:nặng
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

constexpr char32_t kVowelUpperTable[12][6] = {
    {U'A', U'Á', U'À', U'Ả', U'Ã', U'Ạ'},
    {U'Ă', U'Ắ', U'Ằ', U'Ẳ', U'Ẵ', U'Ặ'},
    {U'Â', U'Ấ', U'Ầ', U'Ẩ', U'Ẫ', U'Ậ'},
    {U'E', U'É', U'È', U'Ẻ', U'Ẽ', U'Ẹ'},
    {U'Ê', U'Ế', U'Ề', U'Ể', U'Ễ', U'Ệ'},
    {U'I', U'Í', U'Ì', U'Ỉ', U'Ĩ', U'Ị'},
    {U'O', U'Ó', U'Ò', U'Ỏ', U'Õ', U'Ọ'},
    {U'Ô', U'Ố', U'Ồ', U'Ổ', U'Ỗ', U'Ộ'},
    {U'Ơ', U'Ớ', U'Ờ', U'Ở', U'Ỡ', U'Ợ'},
    {U'U', U'Ú', U'Ù', U'Ủ', U'Ũ', U'Ụ'},
    {U'Ư', U'Ứ', U'Ừ', U'Ử', U'Ữ', U'Ự'},
    {U'Y', U'Ý', U'Ỳ', U'Ỷ', U'Ỹ', U'Ỵ'},
};

struct VowelInfo {
    int base = -1; // 0..11, -1 if not a vowel
    int tone = 0;  // 0..5
    bool upper = false;
};

struct PackedVowelInfo {
    int8_t base = -1;
    uint8_t tone = 0;
    bool upper = false;
};

constexpr size_t kVowelLutSize = 0x1F00; // Covers all Latin + Latin Extended Additional (up to U+1EFF)

constexpr std::array<PackedVowelInfo, kVowelLutSize> buildVowelDecodeLut() {
    std::array<PackedVowelInfo, kVowelLutSize> lut{};
    for (int b = 0; b < 12; ++b) {
        for (int t = 0; t < 6; ++t) {
            char32_t low_cp = kVowelTable[b][t];
            char32_t up_cp = kVowelUpperTable[b][t];
            lut[low_cp] = {static_cast<int8_t>(b), static_cast<uint8_t>(t), false};
            lut[up_cp] = {static_cast<int8_t>(b), static_cast<uint8_t>(t), true};
        }
    }
    return lut;
}

constexpr auto kVowelDecodeLut = buildVowelDecodeLut();

inline VowelInfo decodeVowel(char32_t ch) {
    if (ch >= kVowelLutSize) return {};
    const PackedVowelInfo& p = kVowelDecodeLut[ch];
    return {p.base, p.tone, p.upper};
}

char32_t encodeVowel(int base, int tone, bool upper) {
    return upper ? kVowelUpperTable[base][tone] : kVowelTable[base][tone];
}

char32_t toLowerVn(char32_t ch) {
    if (ch >= U'A' && ch <= U'Z') return ch + 32;
    if (ch == U'Đ') return U'đ';
    VowelInfo vi = decodeVowel(ch);
    if (vi.base >= 0 && vi.upper) return kVowelTable[vi.base][vi.tone];
    return ch;
}

char32_t toUpperVn(char32_t ch) {
    if (ch >= U'a' && ch <= U'z') return ch - 32;
    if (ch == U'đ') return U'Đ';
    VowelInfo vi = decodeVowel(ch);
    if (vi.base >= 0 && !vi.upper) return kVowelUpperTable[vi.base][vi.tone];
    return ch;
}

bool isLowerVn(char32_t ch) {
    if (ch >= U'a' && ch <= U'z') return true;
    if (ch == U'đ') return true;
    VowelInfo vi = decodeVowel(ch);
    return vi.base >= 0 && !vi.upper;
}

bool isUpperVn(char32_t ch) {
    if (ch >= U'A' && ch <= U'Z') return true;
    if (ch == U'Đ') return true;
    VowelInfo vi = decodeVowel(ch);
    return vi.base >= 0 && vi.upper;
}

bool isWordChar(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9');
}

bool isModifiedVowelBase(int base) {
    // ă(1), â(2), ê(4), ô(7), ơ(8), ư(10)
    return base == 1 || base == 2 || base == 4 || base == 7 || base == 8 || base == 10;
}

char32_t plainBaseChar(int base) {
    switch (base) {
        case 0: case 1: case 2: return U'a';
        case 3: case 4: return U'e';
        case 5: return U'i';
        case 6: case 7: case 8: return U'o';
        case 9: case 10: return U'u';
        case 11: return U'y';
        default: return U'\0';
    }
}

char32_t tonelessBaseChar(int base) {
    return (base >= 0 && base < 12) ? kVowelTable[base][0] : U'\0';
}

bool isFrontVowelBase(int base) {
    // e(3), ê(4), i(5), y(11)
    return base == 3 || base == 4 || base == 5 || base == 11;
}

bool isTelexToneKey(char low) {
    return low == 's' || low == 'f' || low == 'r' || low == 'x' || low == 'j' || low == 'z';
}

bool isVniToneKey(char ch) {
    return ch >= '0' && ch <= '5';
}

bool isStopCoda(const std::u32string& coda) {
    return coda == U"c" || coda == U"ch" || coda == U"k" || coda == U"p" || coda == U"t";
}

bool isKnownCodeOrFileExtension(std::string_view ext) {
    static constexpr std::array<std::string_view, 58> kExts = {
        "c", "h", "cc", "hh", "cpp", "hpp", "cxx", "hxx", "rs", "py", "sh", "bash", "zsh", "fish",
        "js", "ts", "jsx", "tsx", "mjs", "cjs", "go", "java", "kt", "zig", "lua", "rb", "php", "pl",
        "css", "scss", "html", "htm", "xml", "json", "jsonc", "yaml", "yml", "toml", "ini", "conf",
        "cfg", "env", "md", "txt", "log", "csv", "tsv", "sql", "tar", "gz", "xz", "zst", "zip",
        "png", "jpg", "jpeg", "svg", "pdf"
    };
    return std::find(kExts.begin(), kExts.end(), ext) != kExts.end();
}

// Check "<1+ decimal digits>[d|D|đ|Đ]" for Vietnamese currency amounts like "500đ", "000đ" in "10.000đ"
bool isDecimalDigitsPlusD(const std::u32string& w, char32_t expected_last_lower) {
    if (w.size() < 2) return false;
    if (toLowerVn(w.back()) != expected_last_lower) return false;
    for (size_t i = 0; i + 1 < w.size(); ++i) {
        if (w[i] < U'0' || w[i] > U'9') return false;
    }
    return true;
}

bool isValidOnset(const std::u32string& onset, bool allow_foreign = false) {
    if (onset.empty()) return true;
    if (allow_foreign && (onset == U"z" || onset == U"f" || onset == U"j" || onset == U"w")) {
        return true;
    }
    static constexpr std::array<std::u32string_view, 27> kValidOnsets = {
        U"b", U"c", U"ch", U"d", U"đ", U"g", U"gh", U"gi", U"h", U"k",
        U"kh", U"l", U"m", U"n", U"ng", U"ngh", U"nh", U"p", U"ph", U"qu",
        U"r", U"s", U"t", U"th", U"tr", U"v", U"x"
    };
    return std::find(kValidOnsets.begin(), kValidOnsets.end(), onset) != kValidOnsets.end();
}

bool isOnsetPrefix(const std::u32string& s, bool allow_foreign = false) {
    if (allow_foreign && (s == U"z" || s == U"f" || s == U"j" || s == U"w")) {
        return true;
    }
    // Valid consonant-only prefixes while typing an onset before any vowel
    static constexpr std::array<std::u32string_view, 28> kPrefixes = {
        U"b", U"c", U"ch", U"d", U"đ", U"g", U"gh", U"gi", U"h", U"k",
        U"kh", U"l", U"m", U"n", U"ng", U"ngh", U"nh", U"p", U"ph", U"q", U"qu",
        U"r", U"s", U"t", U"th", U"tr", U"v", U"x"
    };
    return std::find(kPrefixes.begin(), kPrefixes.end(), s) != kPrefixes.end();
}

bool isValidCoda(const std::u32string& coda) {
    if (coda.empty()) return true;
    static constexpr std::array<std::u32string_view, 9> kValidCodas = {
        U"c", U"ch", U"k", U"m", U"n", U"ng", U"nh", U"p", U"t"
    };
    return std::find(kValidCodas.begin(), kValidCodas.end(), coda) != kValidCodas.end();
}

bool codaInList(const std::u32string& coda, std::initializer_list<std::u32string_view> allowed) {
    for (auto a : allowed) {
        if (coda == a) return true;
    }
    return false;
}

// Exact Vietnamese rhyme validation: toneless nucleus + coda
bool isValidCompleteRhyme(const std::u32string& onset,
                          const std::u32string& nuc,
                          const std::u32string& coda) {
    if (nuc.empty()) return false;

    if (nuc.size() == 1) {
        char32_t v = nuc[0];
        switch (v) {
            case U'a':
                return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"ng", U"nh", U"p", U"t"});
            case U'ă':
                if (coda.empty()) return onset.empty(); // standalone alphabet letter 'ă'
                // Includes '-k' for Vietnamese Central Highlands proper nouns ("Đắk Lắk", "Đăk Nông", "Pắk Bó")
                return codaInList(coda, {U"c", U"k", U"m", U"n", U"ng", U"p", U"t"});
            case U'â':
                if (coda.empty()) return onset.empty(); // standalone alphabet letter 'â'
                return codaInList(coda, {U"c", U"m", U"n", U"ng", U"p", U"t"});
            case U'e':
                return codaInList(coda, {U"", U"c", U"m", U"n", U"ng", U"p", U"t"});
            case U'ê':
                return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"ng", U"nh", U"p", U"t"});
            case U'i':
                return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"nh", U"p", U"t"});
            case U'o':
            case U'ô':
            case U'ơ':
            case U'u':
                return codaInList(coda, {U"", U"c", U"m", U"n", U"ng", U"p", U"t"});
            case U'ư':
                return codaInList(coda, {U"", U"c", U"m", U"n", U"ng", U"p", U"t"});
            case U'y':
                return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"nh", U"p", U"t"});
            default:
                return false;
        }
    }

    if (nuc.size() == 2) {
        // Open-only 2-vowel diphthongs
        static constexpr std::array<std::u32string_view, 18> kOpen2 = {
            U"ai", U"ao", U"au", U"ay", U"ây", U"âu", U"eo", U"êu", U"ia",
            U"iu", U"oi", U"ôi", U"ơi", U"ua", U"ui", U"ưa", U"ưi", U"ưu"
        };
        if (std::find(kOpen2.begin(), kOpen2.end(), nuc) != kOpen2.end()) {
            return coda.empty();
        }
        if (nuc == U"uơ") {
            // "thuở", "huơ"
            return coda.empty() && (onset == U"th" || onset == U"h");
        }
        if (nuc == U"iê" || nuc == U"yê" || nuc == U"uô") {
            return codaInList(coda, {U"c", U"m", U"n", U"ng", U"p", U"t"});
        }
        if (nuc == U"ươ") {
            if (coda.empty()) return onset.empty() || onset == U"h"; // standalone "ươ" or "hươ"
            return codaInList(coda, {U"c", U"m", U"n", U"ng", U"p", U"t"});
        }
        if (nuc == U"oa") {
            return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"ng", U"nh", U"p", U"t"});
        }
        if (nuc == U"oă") {
            return codaInList(coda, {U"c", U"m", U"n", U"ng", U"p", U"t"});
        }
        if (nuc == U"oe") {
            if (!codaInList(onset, {U"", U"h", U"kh", U"l", U"ng", U"nh", U"t", U"th", U"x"})) {
                return false;
            }
            return codaInList(coda, {U"", U"m", U"n", U"t"});
        }
        if (nuc == U"oo") {
            return codaInList(coda, {U"c", U"ng"});
        }
        if (nuc == U"uâ") {
            return codaInList(coda, {U"c", U"n", U"ng", U"p", U"t"});
        }
        if (nuc == U"uê") {
            return codaInList(coda, {U"", U"ch", U"n", U"nh", U"t"});
        }
        if (nuc == U"uy") {
            return codaInList(coda, {U"", U"c", U"ch", U"m", U"n", U"nh", U"p", U"t"});
        }
        return false;
    }

    if (nuc.size() == 3) {
        if (nuc == U"oeo" &&
            !codaInList(onset, {U"", U"h", U"kh", U"l", U"ng", U"nh", U"t", U"th", U"x"})) {
            return false;
        }
        static constexpr std::array<std::u32string_view, 12> kOpen3 = {
            U"iêu", U"yêu", U"oai", U"oao", U"oay", U"oeo",
            U"uây", U"uôi", U"uya", U"uyu", U"ươi", U"ươu"
        };
        if (std::find(kOpen3.begin(), kOpen3.end(), nuc) != kOpen3.end()) {
            return coda.empty();
        }
        if (nuc == U"uyê") {
            return codaInList(coda, {U"n", U"t"});
        }
        return false;
    }

    return false;
}

// Whether (onset, nuc, coda) can still become a valid Vietnamese syllable
// by adding future modifiers (circumflex/horn/breve) or trailing vowels/codas.
bool isValidInProgressRhyme(const std::u32string& onset,
                            const std::u32string& nuc,
                            const std::u32string& coda) {
    if (isValidCompleteRhyme(onset, nuc, coda)) return true;

    // Multi-letter coda prefixes ('c' on the way to 'ch', e.g. "khuếch", "nguệch";
    // 'n' on the way to 'ng'/'nh', e.g. "xoòng")
    if (coda == U"c" && isValidCompleteRhyme(onset, nuc, U"ch")) return true;
    if (coda == U"n" && (isValidCompleteRhyme(onset, nuc, U"ng") ||
                         isValidCompleteRhyme(onset, nuc, U"nh"))) {
        return true;
    }

    // Open incomplete prefixes of valid rhymes (before coda or final semivowel is typed)
    if (coda.empty()) {
        if (nuc == U"ă" || nuc == U"â" ||
            nuc == U"iê" || nuc == U"yê" || nuc == U"uô" || nuc == U"ươ" ||
            nuc == U"uơ" || nuc == U"ưo" || nuc == U"oă" || nuc == U"uâ" ||
            nuc == U"uyê" || nuc == U"oo") {
            return true;
        }
    }

    // Incomplete plain-vowel clusters waiting for delayed circumflex/horn/breve
    // e.g. "đien" -> "điên", "đuoc" -> "được"/"đuốc", "đuan" -> "đuân",
    //      "hoac" -> "hoặc", "thưon" -> "thương", "thuơn" -> "thương",
    //      "đuye" / "đuyen" / "đuyet" -> "đuyệt", "úe" -> "uế", "uay" -> "uây", "uoi" -> "uôi"/"ươi", "uou" -> "ươu"
    auto tryUpgraded = [&](const std::u32string& upgraded_nuc) {
        if (isValidCompleteRhyme(onset, upgraded_nuc, coda)) return true;
        if (coda.empty() && (upgraded_nuc == U"iê" || upgraded_nuc == U"yê" ||
                             upgraded_nuc == U"uô" || upgraded_nuc == U"ươ" ||
                             upgraded_nuc == U"oă" || upgraded_nuc == U"uâ" ||
                             upgraded_nuc == U"uyê")) {
            return true;
        }
        return false;
    };

    if (nuc == U"ie") return tryUpgraded(U"iê");
    if (nuc == U"ye") return tryUpgraded(U"yê");
    if (nuc == U"uo") return tryUpgraded(U"uô") || tryUpgraded(U"ươ");
    if (nuc == U"ưo" || nuc == U"uơ") return tryUpgraded(U"ươ");
    if (nuc == U"ua") return tryUpgraded(U"uâ") || tryUpgraded(U"ưa");
    if (nuc == U"ue") return tryUpgraded(U"uê");
    if (nuc == U"oa") return tryUpgraded(U"oă");
    if (nuc == U"uye") return tryUpgraded(U"uyê");
    if (nuc == U"uay") return tryUpgraded(U"uây");
    if (nuc == U"uoi" || nuc == U"ưoi" || nuc == U"uơi") return tryUpgraded(U"uôi") || tryUpgraded(U"ươi");
    if (nuc == U"uou" || nuc == U"ưou" || nuc == U"uơu") return tryUpgraded(U"ươu");
    if (nuc == U"ieu") return tryUpgraded(U"iêu");
    if (nuc == U"yeu") return tryUpgraded(U"yêu");

    return false;
}

bool checkOrthographicOnsetVowel(const std::u32string& onset,
                                 int first_nucleus_base,
                                 bool initial_upper) {
    if (first_nucleus_base < 0) return true;
    bool front = isFrontVowelBase(first_nucleus_base);
    if (onset == U"c") {
        // In Vietnamese, 'c' never precedes e, ê, i, y
        return !front;
    }
    if (onset == U"k") {
        // 'k' precedes e, ê, i, y in common words, and also back vowels in capitalized Vietnamese
        // proper nouns ("Bắc Kạn", "Kông Chro", "Kơ-tu")
        return front || initial_upper;
    }
    if (onset == U"gh" || onset == U"ngh") {
        // 'gh' and 'ngh' only precede e, ê, i
        return first_nucleus_base == 3 || first_nucleus_base == 4 || first_nucleus_base == 5;
    }
    if (onset == U"g") {
        // Plain 'g' (not 'gh', not 'gi') can precede a, ă, â, o, ô, ơ, u, ư, or single 'i' ("gì", "gìn"),
        // never e, ê, y
        return first_nucleus_base != 3 && first_nucleus_base != 4 && first_nucleus_base != 11;
    }
    if (onset == U"ng") {
        // Plain 'ng' never precedes e, ê, i, y
        return !front;
    }
    return true;
}

struct ParsedSyllable {
    bool structurally_parsed = false;
    bool is_d_abbreviation = false; // e.g., "đ", "đc", "đk", "đt", "đh"
    bool is_onset_only = false;     // consonant-only prefix like "th", "ng", "ngh"
    bool is_bare_qu = false;        // "qu" waiting for main vowel
    std::u32string onset;
    std::u32string toneless_nucleus;
    std::u32string coda;
    int first_nucleus_base = -1;
    int tone = 0;
    bool glide_has_stray_tone = false;
};

ParsedSyllable parseSyllable(const std::u32string& w, bool allow_foreign = false) {
    ParsedSyllable ps;
    if (w.empty()) return ps;

    std::u32string lw;
    lw.reserve(w.size());
    for (char32_t c : w) lw.push_back(toLowerVn(c));

    // Reject digits or non-letters (f/j/w/z only allowed at index 0 when allow_foreign is enabled)
    for (size_t idx = 0; idx < lw.size(); ++idx) {
        char32_t c = lw[idx];
        if (c >= U'a' && c <= U'z') {
            if (c == U'f' || c == U'j' || c == U'w' || c == U'z') {
                if (!(allow_foreign && idx == 0)) return ps;
            }
            continue;
        }
        if (c == U'đ' || decodeVowel(c).base >= 0) continue;
        return ps;
    }

    size_t first_v = std::u32string::npos;
    size_t last_v = 0;
    for (size_t i = 0; i < lw.size(); ++i) {
        if (decodeVowel(lw[i]).base >= 0) {
            if (first_v == std::u32string::npos) first_v = i;
            last_v = i;
        }
    }

    if (first_v == std::u32string::npos) {
        // No vowels at all
        if (lw[0] == U'đ') {
            // Intentional Vietnamese abbreviation starting with 'đ' ("đ", "đc", "đk", "đt", "đh", "đn"...)
            ps.structurally_parsed = true;
            ps.is_d_abbreviation = true;
            return ps;
        }
        if (isOnsetPrefix(lw, allow_foreign)) {
            ps.structurally_parsed = true;
            ps.is_onset_only = true;
            return ps;
        }
        return ps;
    }

    // Vowels must be contiguous
    for (size_t i = first_v; i <= last_v; ++i) {
        if (decodeVowel(lw[i]).base < 0) return ps;
    }

    ps.onset = lw.substr(0, first_v);
    ps.coda = lw.substr(last_v + 1);
    size_t nuc_start = first_v;

    // Handle 'qu'
    if (ps.onset == U"q") {
        VowelInfo u_vi = decodeVowel(lw[nuc_start]);
        if (u_vi.base != 9) return ps; // 'q' must be followed by plain 'u' (never 'ư')
        ps.onset = U"qu";
        ++nuc_start;
        if (nuc_start > last_v) {
            // Bare "qu" (e.g. while typing "quá")
            if (!ps.coda.empty()) return ps;
            ps.structurally_parsed = true;
            ps.is_bare_qu = true;
            ps.tone = u_vi.tone;
            return ps;
        }
        if (u_vi.tone != 0) ps.glide_has_stray_tone = true;
    } else if (ps.onset == U"g" && (last_v - nuc_start + 1) >= 2) {
        VowelInfo i_vi = decodeVowel(lw[nuc_start]);
        if (i_vi.base == 5) {
            ps.onset = U"gi";
            ++nuc_start;
            if (i_vi.tone != 0) ps.glide_has_stray_tone = true;
        }
    }

    if (!isValidOnset(ps.onset, allow_foreign)) return ps;
    if (!isValidCoda(ps.coda)) return ps;

    size_t nuc_len = last_v - nuc_start + 1;
    if (nuc_len < 1 || nuc_len > 3) return ps;

    ps.first_nucleus_base = decodeVowel(lw[nuc_start]).base;
    for (size_t i = nuc_start; i <= last_v; ++i) {
        VowelInfo vi = decodeVowel(lw[i]);
        ps.toneless_nucleus.push_back(tonelessBaseChar(vi.base));
        if (vi.tone != 0) ps.tone = vi.tone;
    }

    ps.structurally_parsed = true;
    return ps;
}

void appendUtf8(std::string& out, char32_t cp) {
    // Replace invalid Unicode scalar values (UTF-16 surrogates or > U+10FFFF) with U+FFFD
    if ((cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) {
        cp = 0xFFFD;
    }
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

std::string rebuildCanonicalRaw(const std::u32string& word,
                                InputMethod method,
                                bool first_char_standalone_w) {
    bool all_upper = !word.empty();
    for (char32_t cp : word) {
        if (isLowerVn(cp)) {
            all_upper = false;
            break;
        }
    }

    auto modChar = [all_upper](char lower_c) -> char {
        return all_upper ? static_cast<char>(std::toupper(static_cast<unsigned char>(lower_c))) : lower_c;
    };

    std::string out;
    int saved_tone = 0;
    for (size_t i = 0; i < word.size(); ++i) {
        char32_t cp = word[i];
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
            continue;
        }
        if (cp == U'đ') {
            out += (method == InputMethod::Telex) ? "dd" : "d9";
            continue;
        }
        if (cp == U'Đ') {
            if (method == InputMethod::Telex) {
                out.push_back('D');
                out.push_back(modChar('d'));
            } else {
                out += "D9";
            }
            continue;
        }
        VowelInfo vi = decodeVowel(cp);
        if (vi.base < 0) continue;
        if (vi.tone != 0) saved_tone = vi.tone;

        if (i == 0 && first_char_standalone_w && vi.base == 10 && method == InputMethod::Telex) {
            out.push_back(vi.upper ? 'W' : 'w');
            continue;
        }

        char p = static_cast<char>(plainBaseChar(vi.base));
        if (vi.upper) p = static_cast<char>(std::toupper(static_cast<unsigned char>(p)));
        out.push_back(p);

        if (method == InputMethod::Telex) {
            if (vi.base == 1 || vi.base == 8 || vi.base == 10) out.push_back(modChar('w'));
            else if (vi.base == 2) out.push_back(modChar('a'));
            else if (vi.base == 4) out.push_back(modChar('e'));
            else if (vi.base == 7) out.push_back(modChar('o'));
        } else {
            if (vi.base == 1) out.push_back('8');
            else if (vi.base == 2 || vi.base == 4 || vi.base == 7) out.push_back('6');
            else if (vi.base == 8 || vi.base == 10) out.push_back('7');
        }
    }
    if (saved_tone != 0) {
        if (method == InputMethod::Telex) {
            constexpr char kToneKeys[6] = {'\0', 's', 'f', 'r', 'x', 'j'};
            out.push_back(modChar(kToneKeys[saved_tone]));
        } else {
            out.push_back(static_cast<char>('0' + saved_tone));
        }
    }
    return out;
}

} // namespace

char32_t toLowerVnChar(char32_t ch) { return toLowerVn(ch); }
char32_t toUpperVnChar(char32_t ch) { return toUpperVn(ch); }
bool isLowerVnChar(char32_t ch) { return isLowerVn(ch); }
bool isUpperVnChar(char32_t ch) { return isUpperVn(ch); }

MacroEntry parseMacroDefinition(const std::string& spec_raw) {
    std::string_view spec(spec_raw);
    // Strip UTF-8 BOM if present at start of file/line
    if (spec.size() >= 3 &&
        static_cast<unsigned char>(spec[0]) == 0xEF &&
        static_cast<unsigned char>(spec[1]) == 0xBB &&
        static_cast<unsigned char>(spec[2]) == 0xBF) {
        spec.remove_prefix(3);
    }
    // Strip trailing '\r' from Windows CRLF files (ukmacro.txt)
    while (!spec.empty() && spec.back() == '\r') {
        spec.remove_suffix(1);
    }
    // Trim leading spaces before comment check
    size_t lead = 0;
    while (lead < spec.size() && (spec[lead] == ' ' || spec[lead] == '\t')) ++lead;
    if (lead >= spec.size() || spec[lead] == ';' || spec[lead] == '#') {
        return {};
    }

    size_t pos_eq = spec.find('=', lead);
    size_t pos_col = spec.find(':', lead);
    size_t pos = std::min(pos_eq, pos_col);
    if (pos == std::string_view::npos || pos <= lead) {
        return {};
    }

    std::string trig(spec.substr(lead, pos - lead));
    while (!trig.empty() && (trig.back() == ' ' || trig.back() == '\t')) trig.pop_back();
    std::string exp(spec.substr(pos + 1));
    if (trig.empty() || exp.empty()) return {};
    return {std::move(trig), std::move(exp)};
}

std::vector<MacroEntry> parseMacroStream(std::istream& in) {
    std::vector<MacroEntry> result;
    std::string line;
    while (std::getline(in, line)) {
        MacroEntry me = parseMacroDefinition(line);
        if (me.trigger.empty()) continue;
        // Overwrite existing entry if trigger already defined
        bool updated = false;
        for (auto& existing : result) {
            if (existing.trigger == me.trigger) {
                existing.expansion = std::move(me.expansion);
                updated = true;
                break;
            }
        }
        if (!updated) {
            result.push_back(std::move(me));
        }
    }
    return result;
}

std::vector<MacroEntry> loadMacroFile(const std::string& filepath) {
    if (filepath.empty()) return {};
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return {};
    return parseMacroStream(ifs);
}

bool hasVietnameseChars(const std::u32string& w) {
    for (char32_t cp : w) {
        if (cp > 0x7F) return true;
    }
    return false;
}

std::string utf32ToUtf8(const std::u32string& s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (char32_t cp : s) {
        appendUtf8(out, cp);
    }
    return out;
}

std::u32string utf8ToUtf32(const std::string& s) {
    std::u32string out;
    out.reserve(s.size());
    size_t i = 0;
    auto isCont = [&](size_t idx) -> bool {
        return idx < s.size() && (static_cast<uint8_t>(s[idx]) & 0xC0) == 0x80;
    };
    while (i < s.size()) {
        uint8_t b0 = static_cast<uint8_t>(s[i]);
        if (b0 < 0x80) {
            out.push_back(b0);
            i += 1;
        } else if ((b0 & 0xE0) == 0xC0) {
            if (isCont(i + 1)) {
                char32_t cp = (static_cast<char32_t>(b0 & 0x1F) << 6) |
                              static_cast<char32_t>(static_cast<uint8_t>(s[i + 1]) & 0x3F);
                if (cp >= 0x80) { // Reject 2-byte overlong (< 0x80)
                    out.push_back(cp);
                    i += 2;
                    continue;
                }
            }
            out.push_back(0xFFFD);
            i += 1;
        } else if ((b0 & 0xF0) == 0xE0) {
            if (isCont(i + 1) && isCont(i + 2)) {
                char32_t cp = (static_cast<char32_t>(b0 & 0x0F) << 12) |
                              (static_cast<char32_t>(static_cast<uint8_t>(s[i + 1]) & 0x3F) << 6) |
                              static_cast<char32_t>(static_cast<uint8_t>(s[i + 2]) & 0x3F);
                // Reject 3-byte overlong (< 0x800) and UTF-16 surrogates (0xD800..0xDFFF)
                if (cp >= 0x800 && (cp < 0xD800 || cp > 0xDFFF)) {
                    out.push_back(cp);
                    i += 3;
                    continue;
                }
            }
            out.push_back(0xFFFD);
            i += 1;
        } else if ((b0 & 0xF8) == 0xF0) {
            if (isCont(i + 1) && isCont(i + 2) && isCont(i + 3)) {
                char32_t cp = (static_cast<char32_t>(b0 & 0x07) << 18) |
                              (static_cast<char32_t>(static_cast<uint8_t>(s[i + 1]) & 0x3F) << 12) |
                              (static_cast<char32_t>(static_cast<uint8_t>(s[i + 2]) & 0x3F) << 6) |
                              static_cast<char32_t>(static_cast<uint8_t>(s[i + 3]) & 0x3F);
                // Reject 4-byte overlong (< 0x10000) and > U+10FFFF
                if (cp >= 0x10000 && cp <= 0x10FFFF) {
                    out.push_back(cp);
                    i += 4;
                    continue;
                }
            }
            out.push_back(0xFFFD);
            i += 1;
        } else {
            out.push_back(0xFFFD);
            i += 1;
        }
    }
    return out;
}

VnEngine::VnEngine(EngineConfig cfg) : cfg_(cfg) {}

void VnEngine::setConfig(const EngineConfig& cfg) {
    cfg_ = cfg;
}

void VnEngine::clearWordStateOnly() {
    word_.clear();
    raw_.clear();
    standalone_w_active_ = false;
    escape_locked_ = false;
    circumflex_o_escaped_ = false;
    overflow_passthrough_ = false;
    next_dot_ascii_candidate_ = false;
    force_ascii_after_at_ = false;
    in_path_or_url_ = false;
    quick_consonant_used_ = false;
}

void VnEngine::reset() {
    clearWordStateOnly();
    in_backtick_code_ = false;
    backtick_fence_len_ = 0;
    backtick_closing_run_ = 0;
    in_opening_backticks_ = false;
    last_char_toggled_backtick_ = false;
    consecutive_hyphens_ = 0;
    in_cli_long_flag_ = false;
    in_shell_var_ = false;
    force_ascii_after_backslash_ = false;
    consecutive_dots_ = 0;
    consecutive_colons_ = 0;
    force_ascii_after_scope_ = false;
    force_ascii_after_underscore_ = false;
    next_arrow_ascii_candidate_ = false;
    pending_arrow_word_.clear();
    pending_arrow_raw_.clear();
    pending_dot_stem_word_.clear();
    pending_dot_stem_raw_.clear();
}

std::string VnEngine::currentWordUtf8() const {
    return utf32ToUtf8(word_);
}

void VnEngine::syncRawAfterBackspace(char32_t deleted_cp) {
    if (word_.empty()) {
        clearWordStateOnly();
        return;
    }

    // If remaining word is pure ASCII, its raw representation is simply itself
    if (!hasVietnameseChars(word_)) {
        raw_ = utf32ToUtf8(word_);
        standalone_w_active_ = false;
        return;
    }

    // If the deleted character was a plain ASCII letter (e.g. coda consonant 'g' in "tiếng"),
    // remove its last matching occurrence from raw_ to preserve exact original casing.
    if (deleted_cp <= 0x7F) {
        char target = static_cast<char>(std::tolower(static_cast<unsigned char>(deleted_cp)));
        for (size_t i = raw_.size(); i > 0; --i) {
            if (static_cast<char>(std::tolower(static_cast<unsigned char>(raw_[i - 1]))) == target) {
                raw_.erase(i - 1, 1);
                return;
            }
        }
    }

    // Deleted character was a modified/accented character while other Vietnamese chars remain:
    // rebuild clean canonical raw string for the remaining word.
    raw_ = rebuildCanonicalRaw(word_, cfg_.method, standalone_w_active_);
}

void VnEngine::onBackspace() {
    if (overflow_passthrough_) {
        return;
    }
    if (word_.empty()) {
        force_ascii_after_underscore_ = false;
        pending_arrow_word_.clear();
        pending_arrow_raw_.clear();
        pending_dot_stem_word_.clear();
        pending_dot_stem_raw_.clear();
        if (last_char_toggled_backtick_) {
            in_backtick_code_ = !in_backtick_code_;
            backtick_fence_len_ = in_backtick_code_ ? 1 : 0;
            backtick_closing_run_ = 0;
            in_opening_backticks_ = false;
            last_char_toggled_backtick_ = false;
        }
        clearWordStateOnly();
        return;
    }
    last_char_toggled_backtick_ = false;
    char32_t deleted = word_.back();
    word_.pop_back();
    syncRawAfterBackspace(deleted);
}

EditResult VnEngine::makeDiffResult(const std::u32string& old_word, const std::u32string& new_word) {
    size_t lcp = 0;
    size_t min_len = std::min(old_word.size(), new_word.size());
    while (lcp < min_len && old_word[lcp] == new_word[lcp]) {
        ++lcp;
    }
    EditResult res;
    res.handled = true;
    res.delete_count = old_word.size() - lcp;
    res.deleted_text = old_word.substr(lcp);
    res.commit_text = utf32ToUtf8(new_word.substr(lcp));
    return res;
}

bool VnEngine::isCompleteVietnameseSyllable(const std::u32string& w) const {
    if (isDecimalDigitsPlusD(w, U'đ')) return true;
    ParsedSyllable ps = parseSyllable(w, cfg_.allow_foreign_consonants);
    if (!ps.structurally_parsed) return false;
    if (ps.is_d_abbreviation) return true;
    if (ps.is_onset_only || ps.is_bare_qu) return false;
    if (ps.glide_has_stray_tone) return false;

    bool initial_upper = !w.empty() && isUpperVn(w[0]);
    if (!checkOrthographicOnsetVowel(ps.onset, ps.first_nucleus_base, initial_upper)) {
        return false;
    }

    if (!isValidCompleteRhyme(ps.onset, ps.toneless_nucleus, ps.coda)) {
        return false;
    }

    // Stop codas (-c, -ch, -k, -p, -t) strictly require sắc (1) or nặng (5) when complete,
    // except Central Highlands "Đăk" ("Đăk Nông", "Đăk Glei") starting with 'đ' + "ăk"!
    if (isStopCoda(ps.coda) && ps.tone != 1 && ps.tone != 5) {
        if (!(ps.onset == U"đ" && ps.toneless_nucleus == U"ă" && ps.coda == U"k" && ps.tone == 0)) {
            return false;
        }
    }

    return true;
}

bool VnEngine::canRemainVietnameseInProgress(const std::u32string& w) const {
    if (isDecimalDigitsPlusD(w, U'đ')) return true;
    ParsedSyllable ps = parseSyllable(w, cfg_.allow_foreign_consonants);
    if (!ps.structurally_parsed) return false;
    if (ps.is_d_abbreviation || ps.is_onset_only || ps.is_bare_qu) return true;

    bool initial_upper = !w.empty() && isUpperVn(w[0]);
    if (!checkOrthographicOnsetVowel(ps.onset, ps.first_nucleus_base, initial_upper)) {
        return false;
    }

    if (!isValidInProgressRhyme(ps.onset, ps.toneless_nucleus, ps.coda)) {
        return false;
    }

    // Every coda starting with c/p/t is a stop coda; tones huyền (2), hỏi (3), ngã (4)
    // can NEVER be valid on a stop coda (whereas tone 0 is allowed mid-word before typing s/j).
    if (isStopCoda(ps.coda) && (ps.tone == 2 || ps.tone == 3 || ps.tone == 4)) {
        return false;
    }

    return true;
}

int VnEngine::findToneTargetIndex(const std::u32string& w) const {
    std::vector<size_t> v_idx;
    for (size_t i = 0; i < w.size(); ++i) {
        if (decodeVowel(w[i]).base >= 0) {
            v_idx.push_back(i);
        }
    }
    if (v_idx.empty()) return -1;

    // Handle 'qu' and 'gi' where u/i acts as consonant glide when followed by another vowel
    if (v_idx.size() >= 2) {
        size_t i0 = v_idx[0];
        if (i0 > 0) {
            char32_t prev = toLowerVn(w[i0 - 1]);
            int b0 = decodeVowel(w[i0]).base;
            if ((prev == U'q' && b0 == 9) || (prev == U'g' && b0 == 5)) {
                v_idx.erase(v_idx.begin());
            }
        }
    }

    if (v_idx.size() == 1) return static_cast<int>(v_idx[0]);

    // Priority 1: modified vowel (ă, â, ê, ô, ơ, ư)
    // Special case: "ươ" -> tone goes on 'ơ' (the second modified vowel)
    size_t last_mod = 0;
    int mod_count = 0;
    for (size_t idx : v_idx) {
        if (isModifiedVowelBase(decodeVowel(w[idx]).base)) {
            last_mod = idx;
            ++mod_count;
        }
    }
    if (mod_count > 0) return static_cast<int>(last_mod);

    bool has_coda = (v_idx.back() + 1 < w.size());

    if (v_idx.size() >= 3) {
        return static_cast<int>(v_idx[1]);
    }

    // Exactly 2 plain vowels
    if (has_coda) {
        return static_cast<int>(v_idx[1]);
    }

    // Open syllable with 2 plain vowels
    char32_t c0 = plainBaseChar(decodeVowel(w[v_idx[0]]).base);
    char32_t c1 = plainBaseChar(decodeVowel(w[v_idx[1]]).base);

    // oa, oe, uy
    if ((c0 == U'o' && (c1 == U'a' || c1 == U'e')) || (c0 == U'u' && c1 == U'y')) {
        return static_cast<int>(cfg_.modern_tone ? v_idx[1] : v_idx[0]);
    }

    // ia, ua, ai, ao, au, ay, eo, iu, oi, ui, ...
    return static_cast<int>(v_idx[0]);
}

void VnEngine::normalizeUoCluster() {
    // Auto-complete "ưo" -> "ươ" and "uơ" -> "ươ" whenever followed by a coda or 3rd vowel
    for (size_t i = 0; i + 2 < word_.size(); ++i) {
        VowelInfo v0 = decodeVowel(word_[i]);
        VowelInfo v1 = decodeVowel(word_[i + 1]);
        if (v0.base < 0 || v1.base < 0) continue;
        // Skip 'u' in 'qu'
        if (i > 0 && toLowerVn(word_[i - 1]) == U'q') continue;

        if (v0.base == 10 && v1.base == 6) {
            // "ưo" + char -> "ươ" + char
            word_[i + 1] = encodeVowel(8, v1.tone, v1.upper);
        } else if (v0.base == 9 && v1.base == 8) {
            // "uơ" + char (e.g. "thuơ" + 'n' -> "thươn", "huơ" + 'u' -> "hươu")
            word_[i] = encodeVowel(10, v0.tone, v0.upper);
        }
    }
}

void VnEngine::repositionExistingTone() {
    int existing_tone = 0;
    int tone_count = 0;
    for (char32_t c : word_) {
        VowelInfo vi = decodeVowel(c);
        if (vi.base >= 0 && vi.tone != 0) {
            existing_tone = vi.tone;
            ++tone_count;
        }
    }
    if (existing_tone == 0) return;

    int target = findToneTargetIndex(word_);
    if (target < 0) return;

    if (tone_count == 1 && decodeVowel(word_[static_cast<size_t>(target)]).tone == existing_tone) {
        return; // Already at the optimal position
    }

    for (size_t i = 0; i < word_.size(); ++i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base >= 0) {
            int new_t = (static_cast<int>(i) == target) ? existing_tone : 0;
            word_[i] = encodeVowel(vi.base, new_t, vi.upper);
        }
    }
}

bool VnEngine::tryApplyTone(int tone, bool consecutive_same_key, bool& out_non_consec_conflict) {
    out_non_consec_conflict = false;
    if (!cfg_.free_tone_marking && !word_.empty() && decodeVowel(word_.back()).base < 0) {
        return false;
    }

    int target = findToneTargetIndex(word_);
    if (target < 0) return false;

    int current_tone = 0;
    for (char32_t c : word_) {
        VowelInfo vi = decodeVowel(c);
        if (vi.base >= 0 && vi.tone != 0) {
            current_tone = vi.tone;
        }
    }

    if (tone == 0) {
        if (current_tone == 0) return false;
        for (char32_t& c : word_) {
            VowelInfo vi = decodeVowel(c);
            if (vi.base >= 0 && vi.tone != 0) {
                c = encodeVowel(vi.base, 0, vi.upper);
            }
        }
        return true;
    }

    if (current_tone != 0 && current_tone != tone) {
        bool prev_was_tone = false;
        if (!raw_.empty()) {
            char prev = raw_.back();
            prev_was_tone = (cfg_.method == InputMethod::Telex)
                                ? isTelexToneKey(static_cast<char>(std::tolower(static_cast<unsigned char>(prev))))
                                : isVniToneKey(prev);
        }
        bool has_explicit_vn_letter = false;
        for (char32_t wc : word_) {
            if (wc == U'đ' || wc == U'Đ' || isModifiedVowelBase(decodeVowel(wc).base)) {
                has_explicit_vn_letter = true;
                break;
            }
        }
        if (!prev_was_tone && !has_explicit_vn_letter && cfg_.spell_check && cfg_.auto_restore) {
            out_non_consec_conflict = true;
            return false;
        }
    }

    if (current_tone == tone) {
        if (consecutive_same_key) {
            // Deliberate double-key undo (e.g. "ass" -> "as", "giff" -> "gif")
            for (char32_t& c : word_) {
                VowelInfo vi = decodeVowel(c);
                if (vi.base >= 0 && vi.tone != 0) {
                    c = encodeVowel(vi.base, 0, vi.upper);
                }
            }
            return false; // Caller detects word_ != saved -> undid = true
        }
        // Non-consecutive duplicate tone key (e.g. "tests", "lists", "posts", "hosts")
        out_non_consec_conflict = true;
        return false;
    }

    for (size_t i = 0; i < word_.size(); ++i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base >= 0) {
            int new_t = (static_cast<int>(i) == target) ? tone : 0;
            word_[i] = encodeVowel(vi.base, new_t, vi.upper);
        }
    }
    return true;
}

bool VnEngine::tryApplyCircumflex(char32_t target, bool consecutive_same_key) {
    if (!cfg_.free_tone_marking && !word_.empty() && decodeVowel(word_.back()).base < 0) {
        return false;
    }

    // Only examine vowels within the contiguous vowel cluster
    size_t first_v = std::u32string::npos;
    size_t last_v = 0;
    for (size_t i = 0; i < word_.size(); ++i) {
        if (decodeVowel(word_[i]).base >= 0) {
            if (first_v == std::u32string::npos) first_v = i;
            last_v = i;
        } else if (first_v != std::u32string::npos) {
            break;
        }
    }
    if (first_v == std::u32string::npos) return false;

    for (size_t it = last_v + 1; it > first_v; --it) {
        size_t i = it - 1;
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base < 0) continue;
        char32_t plain = plainBaseChar(vi.base);
        if (target != 0 && plain != target) continue;

        int circum_base = -1;
        int plain_base = -1;
        if (plain == U'a') { circum_base = 2; plain_base = 0; }
        else if (plain == U'e') { circum_base = 4; plain_base = 3; }
        else if (plain == U'o') { circum_base = 7; plain_base = 6; }

        if (circum_base < 0) continue;

        if (vi.base == circum_base) {
            if (!consecutive_same_key) return false;
            word_[i] = encodeVowel(plain_base, vi.tone, vi.upper);
            return false; // Undo: caller appends literal key
        }

        // In Telex (target != 0), 'a' only circumflexes plain 'a' (not 'ă', preserving "away", "awake", "aware")
        // and 'o' only circumflexes plain 'o' (not 'ơ', preserving "coworker").
        if (target != 0 && vi.base != plain_base) {
            continue;
        }

        word_[i] = encodeVowel(circum_base, vi.tone, vi.upper);
        repositionExistingTone();
        return true;
    }
    return false;
}

bool VnEngine::tryApplyBreve(bool consecutive_same_key) {
    if (!cfg_.free_tone_marking && !word_.empty() && decodeVowel(word_.back()).base < 0) {
        return false;
    }

    for (size_t it = word_.size(); it > 0; --it) {
        size_t i = it - 1;
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base == 0 || vi.base == 1 || vi.base == 2) {
            if (vi.base == 1) {
                if (!consecutive_same_key) return false;
                word_[i] = encodeVowel(0, vi.tone, vi.upper);
                return false; // Undo
            }
            word_[i] = encodeVowel(1, vi.tone, vi.upper);
            repositionExistingTone();
            return true;
        }
    }
    return false;
}

bool VnEngine::tryApplyHorn(char32_t target, bool consecutive_same_key, char /*raw_ch*/) {
    if (!cfg_.free_tone_marking && !word_.empty() && decodeVowel(word_.back()).base < 0) {
        return false;
    }

    // Collect active vowel indices (excluding 'u' of 'qu' and 'i' of 'gi'+vowel)
    std::vector<size_t> v_idx;
    for (size_t i = 0; i < word_.size(); ++i) {
        if (decodeVowel(word_[i]).base >= 0) {
            v_idx.push_back(i);
        }
    }
    if (v_idx.empty()) return false;

    if (v_idx.size() >= 2) {
        size_t i0 = v_idx[0];
        if (i0 > 0) {
            char32_t prev = toLowerVn(word_[i0 - 1]);
            int b0 = decodeVowel(word_[i0]).base;
            if ((prev == U'q' && b0 == 9) || (prev == U'g' && b0 == 5)) {
                v_idx.erase(v_idx.begin());
            }
        }
    }
    if (v_idx.empty()) return false;

    // 1. In Telex ('w', target == 0): "oa" / "oă" / "oâ" must fall through to breve ("hoặc", "xoắn"), never "*ơa"
    if (target == 0 && v_idx.size() >= 2) {
        char32_t p0 = plainBaseChar(decodeVowel(word_[v_idx[0]]).base);
        char32_t p1 = plainBaseChar(decodeVowel(word_[v_idx[1]]).base);
        if (p0 == U'o' && (p1 == U'a' || p1 == U'e')) {
            return false;
        }
    }

    // 2. Check "uo" / "ưo" / "uơ" / "ươ" cluster at the start of active vowels
    //    (covers "thuowng", "truongw", "truwowngf", "nguoiw", "huouw", "ruouw", "thuowr", "huow")
    if (v_idx.size() >= 2) {
        size_t idx0 = v_idx[0];
        size_t idx1 = v_idx[1];
        VowelInfo v0 = decodeVowel(word_[idx0]);
        VowelInfo v1 = decodeVowel(word_[idx1]);
        if (plainBaseChar(v0.base) == U'u' && plainBaseChar(v1.base) == U'o') {
            std::u32string onset;
            for (size_t k = 0; k < idx0; ++k) onset.push_back(toLowerVn(word_[k]));
            bool has_after_o = (idx1 + 1 < word_.size());
            bool is_thuo_huo_open = !has_after_o && (onset == U"th" || onset == U"h");

            // Already fully horned ("ươ", or open "thuơ"/"huơ")
            if ((v0.base == 10 && v1.base == 8) || (is_thuo_huo_open && v0.base == 9 && v1.base == 8)) {
                if (!consecutive_same_key) return false;
                word_[idx0] = encodeVowel(9, v0.tone, v0.upper);
                word_[idx1] = encodeVowel(6, v1.tone, v1.upper);
                repositionExistingTone();
                return false; // Undo -> caller appends 'w'/'7'
            }

            // Partial "ưo" (e.g. "trưo" + 'w' -> "trươ")
            if (v0.base == 10 && v1.base != 8) {
                word_[idx1] = encodeVowel(8, v1.tone, v1.upper);
                repositionExistingTone();
                return true;
            }

            // Plain "uo" -> "thuơ"/"huơ" (if open th/h) or "ươ" (otherwise)
            if (!is_thuo_huo_open) {
                word_[idx0] = encodeVowel(10, v0.tone, v0.upper);
            }
            word_[idx1] = encodeVowel(8, v1.tone, v1.upper);
            repositionExistingTone();
            return true;
        }
    }

    // 3. Check "ua" / "ưa" (non-qu, since 'qu' was already stripped above): target 'u' <-> 'ư' ("mưa", "giữa")
    if (v_idx.size() == 2) {
        size_t idx0 = v_idx[0];
        size_t idx1 = v_idx[1];
        VowelInfo v0 = decodeVowel(word_[idx0]);
        VowelInfo v1 = decodeVowel(word_[idx1]);
        if (plainBaseChar(v0.base) == U'u' && plainBaseChar(v1.base) == U'a') {
            if (v0.base == 10) {
                if (!consecutive_same_key) return false;
                word_[idx0] = encodeVowel(9, v0.tone, v0.upper);
                repositionExistingTone();
                return false; // Undo
            }
            word_[idx0] = encodeVowel(10, v0.tone, v0.upper);
            repositionExistingTone();
            return true;
        }
    }

    // 4. Single target vowel ('o'/'ô'/'ơ' or 'u'/'ư') from right to left among active vowels
    for (size_t kt = v_idx.size(); kt > 0; --kt) {
        size_t i = v_idx[kt - 1];
        VowelInfo vi = decodeVowel(word_[i]);
        char32_t plain = plainBaseChar(vi.base);
        if (target != 0 && plain != target) continue;

        if (plain == U'o') {
            if (vi.base == 8) {
                if (!consecutive_same_key) return false;
                word_[i] = encodeVowel(6, vi.tone, vi.upper);
                repositionExistingTone();
                return false; // Undo
            }
            word_[i] = encodeVowel(8, vi.tone, vi.upper);
            repositionExistingTone();
            return true;
        }
        if (plain == U'u') {
            if (vi.base == 10) {
                if (!consecutive_same_key) return false;
                word_[i] = encodeVowel(9, vi.tone, vi.upper);
                repositionExistingTone();
                return false; // Undo
            }
            word_[i] = encodeVowel(10, vi.tone, vi.upper);
            repositionExistingTone();
            return true;
        }
    }

    return false;
}

bool VnEngine::tryApplyDStroke(bool consecutive_same_key) {
    if (word_.empty()) return false;
    if (!cfg_.free_tone_marking && word_.size() > 1) return false;

    // In Vietnamese, 'đ'/'Đ' only ever occurs at the initial position (index 0)
    if (word_[0] == U'd' || word_[0] == U'D') {
        bool upper = (word_[0] == U'D');
        word_[0] = upper ? U'Đ' : U'đ';
        return true;
    }
    if (word_[0] == U'đ' || word_[0] == U'Đ') {
        if (!consecutive_same_key) return false;
        bool upper = (word_[0] == U'Đ');
        word_[0] = upper ? U'D' : U'd';
        return false; // Undo: append literal 'd'/'D'
    }
    return false;
}

bool VnEngine::tryStandaloneW(bool is_upper) {
    if (!cfg_.standalone_w) return false;

    // Convert 'w' -> 'ư' if word is empty or consists of a valid Vietnamese consonant onset (except 'q')
    if (word_.empty()) {
        word_.push_back(is_upper ? U'Ư' : U'ư');
        standalone_w_active_ = true;
        return true;
    }

    std::u32string lw;
    for (char32_t c : word_) {
        if (decodeVowel(c).base >= 0) return false;
        lw.push_back(toLowerVn(c));
    }
    if (lw != U"q" && isValidOnset(lw)) {
        word_.push_back(is_upper ? U'Ư' : U'ư');
        return true;
    }
    return false;
}

bool VnEngine::tryQuickStartConsonant(char ch) {
    if (!cfg_.quick_start_consonant || !word_.empty()) return false;
    char low = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    bool upper = (ch >= 'A' && ch <= 'Z');
    if (low == 'f') {
        word_.push_back(upper ? U'P' : U'p');
        word_.push_back(U'h');
        quick_consonant_used_ = true;
        return true;
    }
    if (low == 'j') {
        word_.push_back(upper ? U'G' : U'g');
        word_.push_back(U'i');
        quick_consonant_used_ = true;
        return true;
    }
    if (low == 'w') {
        word_.push_back(upper ? U'Q' : U'q');
        word_.push_back(U'u');
        quick_consonant_used_ = true;
        return true;
    }
    return false;
}

bool VnEngine::tryQuickTelex(char ch) {
    if (!cfg_.quick_telex || cfg_.method != InputMethod::Telex || word_.empty()) return false;
    char low = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    bool is_upper = (ch >= 'A' && ch <= 'Z');

    // 1. Double initial consonant at index 0: cc->ch, gg->gi, kk->kh, nn->ng, pp->ph, qq->qu, tt->th
    if (word_.size() == 1 && toLowerVn(word_[0]) == static_cast<char32_t>(low)) {
        char32_t second = U'\0';
        if (low == 'c' || low == 'k' || low == 'p' || low == 't') second = is_upper ? U'H' : U'h';
        else if (low == 'g') second = is_upper ? U'I' : U'i';
        else if (low == 'n') second = is_upper ? U'G' : U'g';
        else if (low == 'q') second = is_upper ? U'U' : U'u';
        if (second != U'\0') {
            word_.push_back(second);
            quick_consonant_used_ = true;
            return true;
        }
    }

    // 2. Double vowel 'uu' -> 'ư' (when 'u' is not preceded by 'q')
    if (low == 'u') {
        VowelInfo last_vi = decodeVowel(word_.back());
        bool after_q = (word_.size() >= 2 && toLowerVn(word_[word_.size() - 2]) == U'q');
        if (!after_q && last_vi.base == 9) {
            word_.back() = encodeVowel(10, last_vi.tone, last_vi.upper);
            normalizeUoCluster();
            repositionExistingTone();
            return true;
        }
    }

    // 3. Double final consonant after vowel: nn->ng, cc->ch
    if (word_.size() >= 2 && (low == 'n' || low == 'c')) {
        bool has_vowel = false;
        for (size_t i = 0; i + 1 < word_.size(); ++i) {
            if (decodeVowel(word_[i]).base >= 0) {
                has_vowel = true;
                break;
            }
        }
        if (has_vowel && toLowerVn(word_.back()) == static_cast<char32_t>(low)) {
            word_.push_back(low == 'n' ? (is_upper ? U'G' : U'g') : (is_upper ? U'H' : U'h'));
            quick_consonant_used_ = true;
            repositionExistingTone();
            return true;
        }
    }
    return false;
}

bool VnEngine::tryQuickEndConsonant(char ch) {
    if (!cfg_.quick_end_consonant || word_.empty()) return false;
    char low = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (low != 'g' && low != 'h' && low != 'k') return false;

    // Must immediately follow a vowel (and not be onset 'g'/'gh'/'gi'/'kh' before any vowel!)
    VowelInfo last_vi = decodeVowel(word_.back());
    if (last_vi.base < 0) return false;
    // Don't trigger on bare 'gi' where 'i' was from quick_start 'j' with no main vowel?
    // Wait: "mìh" -> last is 'ì' (vowel) -> "mình"! "jìh" -> "gình"!

    bool upper = (ch >= 'A' && ch <= 'Z');
    if (low == 'g') {
        word_.push_back(upper ? U'N' : U'n');
        word_.push_back(upper ? U'G' : U'g');
    } else if (low == 'h') {
        word_.push_back(upper ? U'N' : U'n');
        word_.push_back(upper ? U'H' : U'h');
    } else if (low == 'k') {
        word_.push_back(upper ? U'C' : U'c');
    }
    quick_consonant_used_ = true;
    normalizeUoCluster();
    repositionExistingTone();
    if (cfg_.spell_check && !canRemainVietnameseInProgress(word_)) {
        return false;
    }
    return true;
}

bool VnEngine::tryBracketShortcut(char ch) {
    if (!cfg_.bracket_shortcut || cfg_.method != InputMethod::Telex) return false;
    if (ch != '[' && ch != ']' && ch != '{' && ch != '}') return false;

    // Consecutive double bracket escapes to literal single bracket: "[[" -> "[", "]]" -> "]"
    if (!raw_.empty() && raw_.back() == ch && !word_.empty()) {
        char32_t last = word_.back();
        if ((ch == '[' && last == U'ư') || (ch == ']' && last == U'ơ') ||
            (ch == '{' && last == U'Ư') || (ch == '}' && last == U'Ơ')) {
            word_.back() = static_cast<char32_t>(ch);
            escape_locked_ = true;
            return true;
        }
    }

    if (ch == '[') word_.push_back(U'ư');
    else if (ch == ']') word_.push_back(U'ơ');
    else if (ch == '{') word_.push_back(U'Ư');
    else if (ch == '}') word_.push_back(U'Ơ');

    normalizeUoCluster();
    repositionExistingTone();
    return true;
}

bool VnEngine::tryExpandMacro(std::u32string& out_expanded) const {
    if (!cfg_.enable_macro || cfg_.macros.empty() || word_.empty() || in_path_or_url_) {
        return false;
    }

    auto toLowerStr = [](const std::u32string& s) {
        std::u32string res;
        res.reserve(s.size());
        for (char32_t c : s) res.push_back(toLowerVn(c));
        return res;
    };

    std::u32string word_low = toLowerStr(word_);
    std::u32string raw32 = utf8ToUtf32(raw_);
    std::u32string raw_low = toLowerStr(raw32);

    for (const auto& m : cfg_.macros) {
        if (m.trigger.empty() || m.expansion.empty()) continue;
        std::u32string trig_low = toLowerStr(utf8ToUtf32(m.trigger));
        bool matched_word = (word_low == trig_low);
        bool matched_raw = (raw_low == trig_low);
        if (!matched_word && !matched_raw) continue;

        const std::u32string& ref = matched_word ? word_ : raw32;
        bool first_upper = !ref.empty() && isUpperVn(ref[0]);
        bool all_upper = (ref.size() >= 2);
        size_t alpha_count = 0;
        for (char32_t c : ref) {
            if (isUpperVn(c)) {
                ++alpha_count;
            } else if (isLowerVn(c)) {
                ++alpha_count;
                all_upper = false;
            }
        }
        if (alpha_count < 2) all_upper = false;

        out_expanded = utf8ToUtf32(m.expansion);
        if (all_upper) {
            for (char32_t& c : out_expanded) c = toUpperVn(c);
        } else if (first_upper && !out_expanded.empty()) {
            out_expanded[0] = toUpperVn(out_expanded[0]);
        }
        return true;
    }
    return false;
}

bool VnEngine::isCustomEnglishWord() const {
    if (cfg_.english_words.empty() || raw_.empty()) return false;
    auto eqIgnoreCase = [](std::string_view a, std::string_view b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) {
            if (std::tolower(static_cast<unsigned char>(a[i])) !=
                std::tolower(static_cast<unsigned char>(b[i]))) {
                return false;
            }
        }
        return true;
    };
    for (const auto& ew : cfg_.english_words) {
        if (!ew.empty() && eqIgnoreCase(raw_, ew)) {
            return true;
        }
    }
    return false;
}

EditResult VnEngine::flushWordBreak() {
    std::u32string macro_exp;
    if (tryExpandMacro(macro_exp)) {
        std::u32string old_word = word_;
        reset();
        return makeDiffResult(old_word, macro_exp);
    }
    if (cfg_.auto_restore && !word_.empty() && hasActiveTransform() &&
        (isCustomEnglishWord() || (cfg_.spell_check && !isCompleteVietnameseSyllable(word_)))) {
        std::u32string old_word = word_;
        std::u32string raw32 = utf8ToUtf32(raw_);
        reset();
        return makeDiffResult(old_word, raw32);
    }
    reset();
    return {};
}

EditResult VnEngine::restoreCurrentWord() {
    if (word_.empty() || !hasActiveTransform()) {
        return {};
    }
    std::u32string old_word = word_;
    std::u32string raw32 = utf8ToUtf32(raw_);
    if (old_word == raw32) {
        return {};
    }
    word_ = raw32;
    quick_consonant_used_ = false;
    standalone_w_active_ = false;
    escape_locked_ = true;
    return makeDiffResult(old_word, word_);
}

EditResult VnEngine::processChar(char ch) {
    // Track Markdown backtick code spans (`inline code` or ```fenced```) when code_smart_context is enabled
    if (cfg_.code_smart_context) {
        if (ch == '`') {
            EditResult pending_res;
            if (cfg_.spell_check && cfg_.auto_restore && !word_.empty() &&
                hasActiveTransform() && !isCompleteVietnameseSyllable(word_)) {
                std::u32string old_word = word_;
                std::u32string target = utf8ToUtf32(raw_);
                target.push_back(U'`');
                pending_res = makeDiffResult(old_word, target);
            }
            clearWordStateOnly();

            if (!in_backtick_code_) {
                in_backtick_code_ = true;
                in_opening_backticks_ = true;
                backtick_fence_len_ = 1;
                backtick_closing_run_ = 0;
                last_char_toggled_backtick_ = true;
            } else if (in_opening_backticks_) {
                ++backtick_fence_len_;
                last_char_toggled_backtick_ = false;
            } else {
                ++backtick_closing_run_;
                if (backtick_closing_run_ >= backtick_fence_len_) {
                    in_backtick_code_ = false;
                    backtick_fence_len_ = 0;
                    backtick_closing_run_ = 0;
                    last_char_toggled_backtick_ = true;
                } else {
                    last_char_toggled_backtick_ = false;
                }
            }
            return pending_res;
        }

        last_char_toggled_backtick_ = false;
        if (in_backtick_code_) {
            in_opening_backticks_ = false;
            backtick_closing_run_ = 0;
            // Bypass all Vietnamese transformations inside `...` code spans!
            clearWordStateOnly();
            return {};
        }
    }

    // Optional bracket shortcut ('[' -> 'ư', ']' -> 'ơ') in Telex mode
    if (cfg_.bracket_shortcut && cfg_.method == InputMethod::Telex &&
        (ch == '[' || ch == ']' || ch == '{' || ch == '}')) {
        std::u32string old_word = word_;
        if (!escape_locked_ && tryBracketShortcut(ch)) {
            raw_.push_back(ch);
            return makeDiffResult(old_word, word_);
        }
    }

    // Word boundary (space, punctuation, symbols): validate complete syllable & auto-restore if needed
    if (!isWordChar(ch)) {
        // Smart filename "<stem>.<known_ext>" restore (e.g. "test.cpp", "test.sh", "rust.rs", "car.png"):
        if (!pending_dot_stem_word_.empty() && cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore) {
            std::string ext_low;
            ext_low.reserve(raw_.size());
            for (char rc : raw_) ext_low.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(rc))));
            if (isKnownCodeOrFileExtension(ext_low)) {
                std::u32string old_screen = pending_dot_stem_word_;
                old_screen.push_back(U'.');
                old_screen.append(word_);

                std::u32string restored = utf8ToUtf32(pending_dot_stem_raw_);
                restored.push_back(U'.');
                restored.append(utf8ToUtf32(raw_));
                restored.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));

                pending_dot_stem_word_.clear();
                pending_dot_stem_raw_.clear();
                clearWordStateOnly();
                if (ch == '.') next_dot_ascii_candidate_ = true;
                return makeDiffResult(old_screen, restored);
            }
            pending_dot_stem_word_.clear();
            pending_dot_stem_raw_.clear();
        }

        std::u32string next_pending_dot_w;
        std::string next_pending_dot_r;
        if (ch == '.' && !word_.empty() && hasActiveTransform() &&
            isCompleteVietnameseSyllable(word_) &&
            cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore) {
            next_pending_dot_w = word_;
            next_pending_dot_r = raw_;
        }

        // Function-call / array-subscript code context ("max(", "cos(", "pow(", "now(", "test(", "var[0]"):
        // In Vietnamese prose, '(' and '[' are preceded by a space, never glued directly onto an accented word.
        if (cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore &&
            (ch == '(' || (ch == '[' && !cfg_.bracket_shortcut)) &&
            !word_.empty() && hasActiveTransform()) {
            std::u32string old_word = word_;
            std::u32string target = utf8ToUtf32(raw_);
            target.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
            clearWordStateOnly();
            force_ascii_after_underscore_ = false;
            return makeDiffResult(old_word, target);
        }

        // snake_case / SCREAMING_SNAKE_CASE identifier ("max_v", "has_value", "my_max_var", "MAX_VAR"):
        // In Vietnamese prose, '_' is never attached to a Vietnamese word.
        if (cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore && ch == '_' &&
            !word_.empty() && hasActiveTransform()) {
            std::u32string old_word = word_;
            std::u32string target = utf8ToUtf32(raw_);
            target.push_back(U'_');
            clearWordStateOnly();
            force_ascii_after_underscore_ = true;
            pending_arrow_word_.clear();
            pending_arrow_raw_.clear();
            pending_dot_stem_word_.clear();
            pending_dot_stem_raw_.clear();
            return makeDiffResult(old_word, target);
        }

        // Smart-case macro expansion on whitespace / sentence punctuation (never on '/' or '.' in paths/domains)
        if (static_cast<unsigned char>(ch) <= ' ' || ch == ',' || ch == ';' || ch == ':' ||
            ch == '!' || ch == '?' || ch == ')' || ch == ']' || ch == '}' ||
            (ch == '.' && raw_ != "www" && raw_ != "WWW")) {
            std::u32string macro_exp;
            if (tryExpandMacro(macro_exp)) {
                std::u32string old_word = word_;
                macro_exp.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
                clearWordStateOnly();
                return makeDiffResult(old_word, macro_exp);
            }
        }

        // Smart URL "www." restore: typing 3 'w's followed by '.' ("www.archlinux.org", "www.google.com")
        if (ch == '.' && cfg_.spell_check && cfg_.auto_restore &&
            (raw_ == "www" || raw_ == "WWW") && word_.size() == 2) {
            std::u32string old_word = word_;
            std::u32string target = utf8ToUtf32(raw_);
            target.push_back(U'.');
            clearWordStateOnly();
            next_dot_ascii_candidate_ = true;
            return makeDiffResult(old_word, target);
        }

        // Check if preceding token was >= 2 pure ASCII letters followed by '.' (e.g. "pacman.conf", "archive.tar")
        bool prev_was_pure_ascii_ident = false;
        if (ch == '.' && cfg_.spell_check && cfg_.auto_restore &&
            word_.size() >= 2 && !hasVietnameseChars(word_)) {
            size_t alpha_cnt = 0;
            for (char32_t c : word_) {
                if ((c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z')) ++alpha_cnt;
            }
            prev_was_pure_ascii_ident = (alpha_cnt >= 2);
        }

        bool was_empty_word = word_.empty();
        int next_dots = (ch == '.') ? (was_empty_word ? (consecutive_dots_ + 1) : 1) : 0;
        int next_colons = (ch == ':') ? (was_empty_word ? (consecutive_colons_ + 1) : 1) : 0;
        bool is_scope_op = (ch == ':' && next_colons >= 2 &&
                            cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore);
        bool is_member_arrow = (ch == '>' && consecutive_hyphens_ == 1 && was_empty_word &&
                                cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore);
        // If '->' immediately followed a transformed identifier ("this->has", "car->move", "row->next"),
        // restore the identifier before '->' back to raw ASCII as well!
        if (is_member_arrow && !pending_arrow_word_.empty()) {
            std::u32string old_screen = pending_arrow_word_;
            old_screen.push_back(U'-');
            std::u32string restored = utf8ToUtf32(pending_arrow_raw_);
            restored.push_back(U'-');
            restored.push_back(U'>');
            pending_arrow_word_.clear();
            pending_arrow_raw_.clear();
            clearWordStateOnly();
            next_arrow_ascii_candidate_ = true;
            consecutive_hyphens_ = 0;
            return makeDiffResult(old_screen, restored);
        }

        std::u32string next_pending_arrow_w;
        std::string next_pending_arrow_r;
        if (ch == '-' && !was_empty_word && hasActiveTransform() &&
            cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore) {
            next_pending_arrow_w = word_;
            next_pending_arrow_r = raw_;
        }
        // Single leading dot (".conf", ".var", ".row", ".bashrc") is a Linux dotfile or CSS class selector,
        // whereas 2+ dots ("...đi thôi") is an ellipsis in Vietnamese prose!
        bool single_leading_dot = (ch == '.' && was_empty_word && next_dots == 1 &&
                                   cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore);
        bool keep_path_mode = in_path_or_url_;
        bool keep_cli_flag = in_cli_long_flag_;
        bool keep_shell_var = in_shell_var_;
        int next_hyphens = 0;

        if (ch == '$') {
            if (cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore) {
                keep_shell_var = true;
            }
        } else if (keep_shell_var && !(ch == '{' || ch == '_')) {
            keep_shell_var = false;
        }

        if (static_cast<unsigned char>(ch) <= ' ' || ch == ',' || ch == ';' || ch == '"' ||
            ch == '\'' || ch == '`' || ch == ')' || ch == ']' || ch == '}' || ch == '>') {
            keep_path_mode = false;
            keep_cli_flag = false;
        } else {
            if (ch == '/' && was_empty_word) {
                // Leading '/', '~/', './', '../', 'https://' enters path/URL mode until whitespace
                keep_path_mode = true;
            }
            if (ch == '-') {
                next_hyphens = was_empty_word ? (consecutive_hyphens_ + 1) : 1;
                if (was_empty_word && next_hyphens >= 2 && cfg_.spell_check && cfg_.auto_restore) {
                    keep_cli_flag = true;
                }
            } else if (ch != '=') {
                keep_cli_flag = false;
            }
        }

        bool after_bs = (ch == '\\' && cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore);
        bool after_us = (ch == '_' && cfg_.code_smart_context && cfg_.spell_check && cfg_.auto_restore);

        if (cfg_.auto_restore && !word_.empty() && hasActiveTransform() &&
            (isCustomEnglishWord() || (cfg_.spell_check && !isCompleteVietnameseSyllable(word_)))) {
            std::u32string old_word = word_;
            std::u32string target = utf8ToUtf32(raw_);
            target.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
            clearWordStateOnly();
            if (ch == '.' && next_dots == 1) next_dot_ascii_candidate_ = true;
            if (ch == '@') force_ascii_after_at_ = true;
            in_path_or_url_ = keep_path_mode;
            in_cli_long_flag_ = keep_cli_flag;
            in_shell_var_ = keep_shell_var;
            force_ascii_after_backslash_ = after_bs;
            force_ascii_after_scope_ = is_scope_op;
            force_ascii_after_underscore_ = after_us;
            next_arrow_ascii_candidate_ = is_member_arrow;
            consecutive_hyphens_ = next_hyphens;
            consecutive_dots_ = next_dots;
            consecutive_colons_ = next_colons;
            pending_arrow_word_.clear();
            pending_arrow_raw_.clear();
            pending_dot_stem_word_.clear();
            pending_dot_stem_raw_.clear();
            return makeDiffResult(old_word, target);
        }
        clearWordStateOnly();
        if ((prev_was_pure_ascii_ident || single_leading_dot) && next_dots == 1) {
            next_dot_ascii_candidate_ = true;
        }
        if (ch == '@') force_ascii_after_at_ = true;
        in_path_or_url_ = keep_path_mode;
        in_cli_long_flag_ = keep_cli_flag;
        in_shell_var_ = keep_shell_var;
        force_ascii_after_backslash_ = after_bs;
        force_ascii_after_scope_ = is_scope_op;
        force_ascii_after_underscore_ = after_us;
        next_arrow_ascii_candidate_ = is_member_arrow;
        consecutive_hyphens_ = next_hyphens;
        consecutive_dots_ = next_dots;
        consecutive_colons_ = next_colons;
        pending_arrow_word_ = std::move(next_pending_arrow_w);
        pending_arrow_raw_ = std::move(next_pending_arrow_r);
        pending_dot_stem_word_ = std::move(next_pending_dot_w);
        pending_dot_stem_raw_ = std::move(next_pending_dot_r);
        return {};
    }

    pending_arrow_word_.clear();
    pending_arrow_raw_.clear();
    consecutive_dots_ = 0;
    consecutive_colons_ = 0;
    consecutive_hyphens_ = 0;

    if (overflow_passthrough_) {
        return {};
    }

    constexpr size_t kMaxTrackedWordLen = 64;
    if (word_.size() >= kMaxTrackedWordLen || raw_.size() >= kMaxTrackedWordLen * 2) {
        std::u32string old_word = word_;
        bool need_restore = cfg_.spell_check && cfg_.auto_restore && hasActiveTransform() &&
                            !isCompleteVietnameseSyllable(word_);
        std::u32string restored;
        if (need_restore) {
            restored = utf8ToUtf32(raw_);
            restored.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
        }
        word_.clear();
        raw_.clear();
        quick_consonant_used_ = false;
        overflow_passthrough_ = true;
        if (need_restore) {
            return makeDiffResult(old_word, restored);
        }
        return {};
    }

    std::u32string old_word = word_;
    char low = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    bool is_upper = (ch >= 'A' && ch <= 'Z');
    bool is_digit = (ch >= '0' && ch <= '9');

    // File extension / property / domain after '<2+ ASCII letters>.' starting with lowercase,
    // email domain after '@', filesystem path / URL segment, '--long-flag', '$SHELL_VAR', '\escape', '::scope', 'snake_case', or '->member':
    if (word_.empty()) {
        if (in_path_or_url_ || in_cli_long_flag_ || in_shell_var_ ||
            force_ascii_after_backslash_ || force_ascii_after_scope_ ||
            force_ascii_after_underscore_ || force_ascii_after_at_ ||
            ((next_dot_ascii_candidate_ || next_arrow_ascii_candidate_) && (ch >= 'a' && ch <= 'z'))) {
            escape_locked_ = true;
        }
        next_dot_ascii_candidate_ = false;
        next_arrow_ascii_candidate_ = false;
        force_ascii_after_at_ = false;
        force_ascii_after_backslash_ = false;
        force_ascii_after_scope_ = false;
        force_ascii_after_underscore_ = false;
    }

    // Once user explicitly escaped a Telex/VNI sequence in this word, pass remaining chars literally
    if (escape_locked_) {
        word_.push_back(static_cast<char32_t>(ch));
        raw_.push_back(ch);
        return {};
    }

    // CamelCase / mid-word uppercase transition (lower -> UPPER, e.g. "isA", "hasA", "noOp",
    // "toS", "useState", "isReady", "macOS", "iOS", "dBus", "WayBar"):
    // Check displayed word_ for lowercase letters so ALL-CAPS words after Backspace ("TRƯ" + 'O') stay Vietnamese.
    if (cfg_.spell_check && cfg_.auto_restore && is_upper && !word_.empty()) {
        bool has_word_lower = false;
        for (char32_t wc : word_) {
            if (isLowerVn(wc)) {
                has_word_lower = true;
                break;
            }
        }
        bool has_raw_lower = false;
        for (char rc : raw_) {
            if (rc >= 'a' && rc <= 'z') {
                has_raw_lower = true;
                break;
            }
        }
        bool has_prior_lower = has_word_lower && has_raw_lower;
        if (has_prior_lower) {
            raw_.push_back(ch);
            escape_locked_ = true;
            if (hasVietnameseChars(word_)) {
                word_ = utf8ToUtf32(raw_);
                return makeDiffResult(old_word, word_);
            }
            word_.push_back(static_cast<char32_t>(ch));
            return {};
        }
    }

    // Digits inside a word:
    // - In Telex mode, digits never represent tones/modifiers; if word already has Vietnamese chars
    //   (e.g. "w3c", "web3", "aa1"), auto-restore to raw ASCII immediately.
    if (cfg_.method == InputMethod::Telex && is_digit) {
        raw_.push_back(ch);
        if (cfg_.spell_check && cfg_.auto_restore && hasVietnameseChars(word_)) {
            word_ = utf8ToUtf32(raw_);
            escape_locked_ = true;
            return makeDiffResult(old_word, word_);
        }
        word_.push_back(static_cast<char32_t>(ch));
        return {};
    }

    for (char32_t c : word_) {
        if (c >= U'0' && c <= U'9') {
            // Support Vietnamese currency "<decimal digits>dd" -> "<digits>đ" (Telex) & "<digits>d9" -> "<digits>đ" (VNI)
            // without affecting hex literals ("0x500dd") or git commit hashes ("500dd1f")!
            if (isDecimalDigitsPlusD(word_, U'd')) {
                if ((cfg_.method == InputMethod::Telex && low == 'd') ||
                    (cfg_.method == InputMethod::Vni && ch == '9')) {
                    bool upper_d = (word_.back() == U'D');
                    word_.back() = upper_d ? U'Đ' : U'đ';
                    raw_.push_back(ch);
                    return makeDiffResult(old_word, word_);
                }
            } else if (isDecimalDigitsPlusD(word_, U'đ')) {
                bool is_undo_key = (cfg_.method == InputMethod::Telex && low == 'd') ||
                                   (cfg_.method == InputMethod::Vni && ch == '9');
                if (is_undo_key) {
                    // Escape "<digits>ddd" -> "<digits>dd" or "<digits>d99" -> "<digits>d9"
                    word_ = utf8ToUtf32(raw_);
                    raw_.push_back(ch);
                    escape_locked_ = true;
                    return makeDiffResult(old_word, word_);
                }
                // Trailing char after "<digits>đ" means it's an identifier/git hash ("500dd1f") -> auto-restore!
                raw_.push_back(ch);
                word_ = utf8ToUtf32(raw_);
                escape_locked_ = true;
                return makeDiffResult(old_word, word_);
            }

            word_.push_back(static_cast<char32_t>(ch));
            raw_.push_back(ch);
            return {};
        }
    }

    // If word is already known non-Vietnamese before this keystroke, skip transformations
    if (cfg_.spell_check && !word_.empty() && !canRemainVietnameseInProgress(word_)) {
        raw_.push_back(ch);
        if (cfg_.auto_restore && hasActiveTransform()) {
            word_ = utf8ToUtf32(raw_);
            return makeDiffResult(old_word, word_);
        }
        word_.push_back(static_cast<char32_t>(ch));
        return {};
    }

    bool consecutive_same_key = !raw_.empty() &&
        static_cast<char>(std::tolower(static_cast<unsigned char>(raw_.back()))) == low;

    // Quick Start Consonant: f->ph, j->gi, w->qu at index 0 (with ff->f, jj->j, ww->w escape & ALL-CAPS promotion!)
    if (cfg_.quick_start_consonant && quick_consonant_used_ && raw_.size() == 1 && word_.size() == 2) {
        char r0_low = static_cast<char>(std::tolower(static_cast<unsigned char>(raw_[0])));
        if ((r0_low == 'f' || r0_low == 'j' || r0_low == 'w') && low == r0_low) {
            // Double-key escape: "ff" -> "f", "FF" -> "F", "jj" -> "j", "ww" -> "w"
            word_.clear();
            word_.push_back(static_cast<char32_t>(raw_[0]));
            raw_.push_back(ch);
            quick_consonant_used_ = false;
            escape_locked_ = true;
            return makeDiffResult(old_word, word_);
        }
        // ALL-CAPS promotion: "F" -> "Ph", then 'A' (uppercase) -> promote "Ph" to "PH" ("FAIR" -> "PHẢI")
        if (raw_[0] >= 'A' && raw_[0] <= 'Z' && is_upper) {
            word_[1] = toUpperVn(word_[1]);
        }
    }
    if (tryQuickStartConsonant(ch)) {
        raw_.push_back(ch);
        return makeDiffResult(old_word, word_);
    }
    // If quick_start_consonant expanded 'j' -> "gi" and the user next types 'i' (e.g. "jif" -> "gì"),
    // absorb the redundant 'i' so both "jf" and "jif" produce "gì"!
    if (cfg_.quick_start_consonant && quick_consonant_used_ && raw_.size() == 1 &&
        (raw_[0] == 'j' || raw_[0] == 'J') && low == 'i' && word_.size() == 2) {
        raw_.push_back(ch);
        return makeDiffResult(old_word, word_);
    }

    // Quick Telex triple-key undo: ccc->cc, ggg->gg, kkk->kk, nnn->nn, ppp->pp, qqq->qq, ttt->tt, uuu->uu
    if (cfg_.quick_telex && cfg_.method == InputMethod::Telex && consecutive_same_key && raw_.size() >= 2) {
        char prev2_low = static_cast<char>(std::tolower(static_cast<unsigned char>(raw_[raw_.size() - 2])));
        if (prev2_low == low) {
            if (raw_.size() == 2 && word_.size() == 2 &&
                (low == 'c' || low == 'g' || low == 'k' || low == 'n' || low == 'p' || low == 'q' || low == 't')) {
                word_ = utf8ToUtf32(raw_);
                raw_.push_back(ch);
                quick_consonant_used_ = false;
                escape_locked_ = true;
                return makeDiffResult(old_word, word_);
            }
            if ((low == 'n' || low == 'c') && word_.size() >= 3 &&
                ((low == 'n' && toLowerVn(word_.back()) == U'g' && toLowerVn(word_[word_.size() - 2]) == U'n') ||
                 (low == 'c' && toLowerVn(word_.back()) == U'h' && toLowerVn(word_[word_.size() - 2]) == U'c'))) {
                word_.pop_back();
                word_.push_back(static_cast<char32_t>(raw_.back()));
                raw_.push_back(ch);
                quick_consonant_used_ = false;
                escape_locked_ = true;
                return makeDiffResult(old_word, word_);
            }
            if (low == 'u' && !word_.empty() && decodeVowel(word_.back()).base == 10) {
                VowelInfo vi = decodeVowel(word_.back());
                word_.back() = encodeVowel(9, vi.tone, vi.upper);
                word_.push_back(static_cast<char32_t>(ch));
                raw_.push_back(ch);
                escape_locked_ = true;
                return makeDiffResult(old_word, word_);
            }
        }
    }

    // Quick Telex: cc->ch, gg->gi, kk->kh, nn->ng, pp->ph, qq->qu, tt->th, uu->ư
    if (tryQuickTelex(ch)) {
        raw_.push_back(ch);
        return makeDiffResult(old_word, word_);
    }

    // Quick End Consonant: g->ng, h->nh, k->c right after vowel
    {
        std::u32string saved_qe = word_;
        bool saved_qflag = quick_consonant_used_;
        if (tryQuickEndConsonant(ch)) {
            raw_.push_back(ch);
            return makeDiffResult(old_word, word_);
        }
        word_ = saved_qe;
        quick_consonant_used_ = saved_qflag;
    }

    // Special undo for standalone 'w'/'W' ("ww" -> "w", "WW" -> "W", "Ww" -> "W", "tww" -> "tw")
    if (cfg_.method == InputMethod::Telex && low == 'w' && consecutive_same_key && !word_.empty()) {
        VowelInfo last_vi = decodeVowel(word_.back());
        // Check if the trailing 'ư'/'Ư' was created by standalone 'w' (raw_.back() == 'w'/'W' and no 'u' before it)
        bool was_standalone = (word_.size() == 1 && standalone_w_active_) ||
                              (word_.size() >= 2 && last_vi.base == 10 &&
                               decodeVowel(word_[word_.size() - 2]).base < 0 &&
                               raw_.size() >= 2 &&
                               std::tolower(static_cast<unsigned char>(raw_[raw_.size() - 2])) != 'u');
        if (was_standalone && last_vi.base == 10) {
            char orig_w = raw_.back();
            word_.back() = static_cast<char32_t>(orig_w);
            raw_.push_back(ch);
            standalone_w_active_ = false;
            escape_locked_ = true;
            return makeDiffResult(old_word, word_);
        }
    }

    bool transformed = false;
    bool undid = false;
    bool non_consec_tone_conflict = false;
    std::u32string candidate = word_;

    if (cfg_.method == InputMethod::Telex) {
        if (low == 's' || low == 'f' || low == 'r' || low == 'x' || low == 'j' || low == 'z') {
            int tone = 0;
            if (low == 's') tone = 1;
            else if (low == 'f') tone = 2;
            else if (low == 'r') tone = 3;
            else if (low == 'x') tone = 4;
            else if (low == 'j') tone = 5;
            else tone = 0;

            std::u32string saved = word_;
            if (tryApplyTone(tone, consecutive_same_key, non_consec_tone_conflict)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            }
        } else if (low == 'a' || low == 'e' || low == 'o') {
            if (!(low == 'o' && circumflex_o_escaped_)) {
                std::u32string saved = word_;
                if (tryApplyCircumflex(static_cast<char32_t>(low), consecutive_same_key)) {
                    transformed = true;
                } else if (word_ != saved) {
                    undid = true;
                }
            }
        } else if (low == 'd') {
            std::u32string saved = word_;
            if (tryApplyDStroke(consecutive_same_key)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            }
        } else if (low == 'w') {
            std::u32string saved = word_;
            if (tryApplyHorn(0, consecutive_same_key, ch)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            } else if (tryApplyBreve(consecutive_same_key)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            } else if (tryStandaloneW(is_upper)) {
                transformed = true;
            }
        }
    } else {
        // VNI
        bool vni_consec = !raw_.empty() && raw_.back() == ch;
        if (ch >= '1' && ch <= '5') {
            std::u32string saved = word_;
            if (tryApplyTone(ch - '0', vni_consec, non_consec_tone_conflict)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '0') {
            bool dummy = false;
            if (tryApplyTone(0, vni_consec, dummy)) transformed = true;
        } else if (ch == '6') {
            std::u32string saved = word_;
            if (tryApplyCircumflex(0, vni_consec)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '7') {
            std::u32string saved = word_;
            if (tryApplyHorn(0, vni_consec, ch)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '8') {
            std::u32string saved = word_;
            if (tryApplyBreve(vni_consec)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '9') {
            std::u32string saved = word_;
            if (tryApplyDStroke(vni_consec)) transformed = true;
            else if (word_ != saved) undid = true;
        }
    }

    if (undid) {
        // Deliberate double-key escape: revert transformation, append literal key, and lock further transforms.
        // Special Vietnamese case: "ooo" -> "oo" is a real Vietnamese vowel nucleus ("xoong", "quần soóc", "rơ-moóc"),
        // so only lock 'o' circumflex rather than locking tones on the whole word!
        word_.push_back(static_cast<char32_t>(ch));
        raw_.push_back(ch);
        if (cfg_.spell_check && cfg_.auto_restore &&
            hasVietnameseChars(word_) && !canRemainVietnameseInProgress(word_)) {
            word_ = utf8ToUtf32(raw_);
            escape_locked_ = true;
        } else if (cfg_.method == InputMethod::Telex && low == 'o') {
            circumflex_o_escaped_ = true;
        } else {
            escape_locked_ = true;
        }
        return makeDiffResult(old_word, word_);
    }

    // Non-consecutive duplicate tone key (e.g. "tests", "lists", "posts", "hosts"):
    // restore raw English word immediately if auto_restore is active.
    if (non_consec_tone_conflict && cfg_.spell_check && cfg_.auto_restore && hasVietnameseChars(word_)) {
        raw_.push_back(ch);
        word_ = utf8ToUtf32(raw_);
        escape_locked_ = true;
        return makeDiffResult(old_word, word_);
    }

    if (transformed) {
        if (cfg_.spell_check && !canRemainVietnameseInProgress(word_)) {
            // Transformation produced an impossible Vietnamese structure (e.g. "hour", "hypr"):
            // revert transformation and fall through to normal character append + auto-restore check.
            word_ = candidate;
            transformed = false;
        } else {
            raw_.push_back(ch);
            return makeDiffResult(old_word, word_);
        }
    }

    // Normal character append: normalize "ưo"/"uơ" + coda/glide -> "ươ" and dynamically reposition tone!
    // Check if appending plain 'e' onto an already-toned 'i'/'y'/non-qu-'u' ("use", "pure", "hire", "rise"):
    bool english_toned_before_e = false;
    if (cfg_.spell_check && low == 'e' && !old_word.empty()) {
        VowelInfo last_old = decodeVowel(old_word.back());
        bool is_qu = (old_word.size() >= 2 && last_old.base == 9 &&
                      toLowerVn(old_word[old_word.size() - 2]) == U'q');
        bool is_gi = (old_word.size() == 2 && last_old.base == 5 &&
                      toLowerVn(old_word[0]) == U'g');
        if (!is_qu && !is_gi && last_old.tone != 0 &&
            (last_old.base == 5 || last_old.base == 9 || last_old.base == 11)) {
            english_toned_before_e = true;
        }
    }

    word_.push_back(static_cast<char32_t>(ch));
    raw_.push_back(ch);

    if (!english_toned_before_e && (!cfg_.spell_check || canRemainVietnameseInProgress(word_))) {
        normalizeUoCluster();
        repositionExistingTone();
        if (word_ != old_word) {
            std::u32string trivial_append = old_word;
            trivial_append.push_back(static_cast<char32_t>(ch));
            if (word_ != trivial_append) {
                return makeDiffResult(old_word, word_);
            }
        }
        return {};
    }

    // Appending `ch` made `word_` impossible as Vietnamese (e.g. "book", "arch", "bash", "web", "win", "with")!
    if (cfg_.spell_check && cfg_.auto_restore && hasActiveTransform()) {
        word_ = utf8ToUtf32(raw_);
        quick_consonant_used_ = false;
        return makeDiffResult(old_word, word_);
    }

    return {};
}

} // namespace vilokey
