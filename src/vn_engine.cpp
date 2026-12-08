#include "vn_engine.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace vnwin {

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

VowelInfo decodeVowel(char32_t ch) {
    for (int b = 0; b < 12; ++b) {
        for (int t = 0; t < 6; ++t) {
            if (kVowelTable[b][t] == ch) {
                return {b, t, false};
            }
            if (kVowelUpperTable[b][t] == ch) {
                return {b, t, true};
            }
        }
    }
    return {};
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

void appendUtf8(std::string& out, char32_t cp) {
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

} // namespace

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
    size_t i = 0;
    while (i < s.size()) {
        uint8_t b = static_cast<uint8_t>(s[i]);
        char32_t cp = 0;
        if (b < 0x80) {
            cp = b;
            i += 1;
        } else if ((b & 0xE0) == 0xC0 && i + 1 < s.size()) {
            cp = ((b & 0x1F) << 6) | (static_cast<uint8_t>(s[i + 1]) & 0x3F);
            i += 2;
        } else if ((b & 0xF0) == 0xE0 && i + 2 < s.size()) {
            cp = ((b & 0x0F) << 12) | ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 6) |
                 (static_cast<uint8_t>(s[i + 2]) & 0x3F);
            i += 3;
        } else if ((b & 0xF8) == 0xF0 && i + 3 < s.size()) {
            cp = ((b & 0x07) << 18) | ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 12) |
                 ((static_cast<uint8_t>(s[i + 2]) & 0x3F) << 6) |
                 (static_cast<uint8_t>(s[i + 3]) & 0x3F);
            i += 4;
        } else {
            cp = b;
            i += 1;
        }
        out.push_back(cp);
    }
    return out;
}

VnEngine::VnEngine(EngineConfig cfg) : cfg_(cfg) {}

void VnEngine::setConfig(const EngineConfig& cfg) {
    cfg_ = cfg;
}

void VnEngine::reset() {
    word_.clear();
    raw_.clear();
}

std::string VnEngine::currentWordUtf8() const {
    return utf32ToUtf8(word_);
}

void VnEngine::onBackspace() {
    if (!word_.empty()) {
        word_.pop_back();
    }
    if (!raw_.empty()) {
        raw_.pop_back();
    }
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
    res.commit_text = utf32ToUtf8(new_word.substr(lcp));
    return res;
}

bool VnEngine::isValidVietnameseStructure(const std::u32string& w) const {
    if (w.empty()) return false;

    std::u32string lw;
    lw.reserve(w.size());
    for (char32_t c : w) lw.push_back(toLowerVn(c));

    // Reject digits inside word
    for (char32_t c : lw) {
        if (c >= U'0' && c <= U'9') return false;
    }

    // Foreign letters never appearing in Vietnamese words (unless raw input)
    for (char32_t c : lw) {
        if (c == U'f' || c == U'j' || c == U'w' || c == U'z') return false;
    }

    // Find vowel span
    int first_v = -1, last_v = -1;
    for (int i = 0; i < static_cast<int>(lw.size()); ++i) {
        if (decodeVowel(lw[i]).base >= 0) {
            if (first_v == -1) first_v = i;
            last_v = i;
        }
    }
    // Allow standalone 'đ' or 'd'
    if (first_v == -1) {
        return lw == U"đ" || lw == U"d";
    }

    // Check 'qu' and 'gi' consonant clusters
    if (first_v > 0 && lw[first_v - 1] == U'q' && decodeVowel(lw[first_v]).base == 9) {
        // 'qu' must be followed by another vowel if it has more vowels, or just 'qu'
    }

    // Vowels must be contiguous
    for (int i = first_v; i <= last_v; ++i) {
        if (decodeVowel(lw[i]).base < 0) return false;
    }

    // Max 3 vowels in Vietnamese (e.g., uye, uoi, uai, oai, iêu, yêu, ưu...)
    int v_count = last_v - first_v + 1;
    if (v_count > 3) return false;

    // Validate onset consonant
    std::u32string onset = lw.substr(0, first_v);
    if (!onset.empty()) {
        static const std::vector<std::u32string> kValidOnsets = {
            U"b", U"c", U"ch", U"d", U"đ", U"g", U"gh", U"gi", U"h", U"k",
            U"kh", U"l", U"m", U"n", U"ng", U"ngh", U"nh", U"p", U"ph", U"q",
            U"r", U"s", U"t", U"th", U"tr", U"v", U"x"
        };
        if (std::find(kValidOnsets.begin(), kValidOnsets.end(), onset) == kValidOnsets.end()) {
            return false;
        }
    }

    // Validate coda consonant
    std::u32string coda = lw.substr(last_v + 1);
    if (!coda.empty()) {
        static const std::vector<std::u32string> kValidCodas = {
            U"c", U"ch", U"m", U"n", U"ng", U"nh", U"p", U"t"
        };
        if (std::find(kValidCodas.begin(), kValidCodas.end(), coda) == kValidCodas.end()) {
            return false;
        }
    }

    return true;
}

int VnEngine::findToneTargetIndex(const std::u32string& w) const {
    std::vector<int> v_idx;
    for (int i = 0; i < static_cast<int>(w.size()); ++i) {
        if (decodeVowel(w[i]).base >= 0) {
            v_idx.push_back(i);
        }
    }
    if (v_idx.empty()) return -1;

    // Handle 'qu' and 'gi' where u/i acts as consonant when followed by another vowel
    if (v_idx.size() >= 2) {
        int i0 = v_idx[0];
        if (i0 > 0) {
            char32_t prev = toLowerVn(w[i0 - 1]);
            int b0 = decodeVowel(w[i0]).base;
            if ((prev == U'q' && b0 == 9) || (prev == U'g' && b0 == 5)) {
                v_idx.erase(v_idx.begin());
            }
        }
    }

    if (v_idx.size() == 1) return v_idx[0];

    // Priority 1: modified vowel (ă, â, ê, ô, ơ, ư)
    // Special case: "ươ" -> tone goes on 'ơ' (the second modified vowel)
    int last_mod = -1;
    int mod_count = 0;
    for (int idx : v_idx) {
        if (isModifiedVowelBase(decodeVowel(w[idx]).base)) {
            last_mod = idx;
            ++mod_count;
        }
    }
    if (mod_count > 0) return last_mod;

    bool has_coda = (v_idx.back() < static_cast<int>(w.size()) - 1);

    if (v_idx.size() >= 3) {
        return v_idx[1];
    }

    // Exactly 2 plain vowels
    if (has_coda) {
        return v_idx[1];
    }

    // Open syllable with 2 plain vowels
    char32_t c0 = plainBaseChar(decodeVowel(w[v_idx[0]]).base);
    char32_t c1 = plainBaseChar(decodeVowel(w[v_idx[1]]).base);

    // oa, oe, uy
    if ((c0 == U'o' && (c1 == U'a' || c1 == U'e')) || (c0 == U'u' && c1 == U'y')) {
        return cfg_.modern_tone ? v_idx[1] : v_idx[0];
    }

    // ia, ua, ưa, ai, ao, au, ay, eo, iu, oi, ui, ...
    return v_idx[0];
}

bool VnEngine::tryApplyTone(int tone) {
    int target = findToneTargetIndex(word_);
    if (target < 0) return false;

    // Clear existing tones on all vowels first
    int current_tone = 0;
    for (size_t i = 0; i < word_.size(); ++i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base >= 0 && vi.tone != 0) {
            current_tone = vi.tone;
        }
    }

    if (tone == 0) {
        if (current_tone == 0) return false;
        for (size_t i = 0; i < word_.size(); ++i) {
            VowelInfo vi = decodeVowel(word_[i]);
            if (vi.base >= 0 && vi.tone != 0) {
                word_[i] = encodeVowel(vi.base, 0, vi.upper);
            }
        }
        return true;
    }

    // Undo if pressing the exact same tone key again!
    if (current_tone == tone) {
        for (size_t i = 0; i < word_.size(); ++i) {
            VowelInfo vi = decodeVowel(word_[i]);
            if (vi.base >= 0 && vi.tone != 0) {
                word_[i] = encodeVowel(vi.base, 0, vi.upper);
            }
        }
        return false; // Caller will append the literal key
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

bool VnEngine::tryApplyCircumflex(char32_t target) {
    // a->â(2), e->ê(4), o->ô(7)
    for (int i = static_cast<int>(word_.size()) - 1; i >= 0; --i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base < 0) continue;
        char32_t plain = plainBaseChar(vi.base);
        if (target != 0 && plain != target) continue;

        int new_base = -1;
        if (plain == U'a') new_base = (vi.base == 2) ? 0 : 2;
        else if (plain == U'e') new_base = (vi.base == 4) ? 3 : 4;
        else if (plain == U'o') new_base = (vi.base == 7) ? 6 : 7;

        if (new_base >= 0) {
            bool is_undo = (new_base == 0 || new_base == 3 || new_base == 6);
            word_[i] = encodeVowel(new_base, vi.tone, vi.upper);
            if (is_undo) return false; // Undo: let caller append literal char
            // Re-position tone in case modified vowel changed target
            int existing_tone = 0;
            for (char32_t c : word_) {
                int t = decodeVowel(c).tone;
                if (t != 0) existing_tone = t;
            }
            if (existing_tone != 0) {
                int nt = findToneTargetIndex(word_);
                for (size_t j = 0; j < word_.size(); ++j) {
                    VowelInfo vj = decodeVowel(word_[j]);
                    if (vj.base >= 0) {
                        word_[j] = encodeVowel(vj.base, (static_cast<int>(j) == nt) ? existing_tone : 0, vj.upper);
                    }
                }
            }
            return true;
        }
    }
    return false;
}

bool VnEngine::tryApplyBreve() {
    for (int i = static_cast<int>(word_.size()) - 1; i >= 0; --i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base == 0 || vi.base == 1) {
            bool is_undo = (vi.base == 1);
            word_[i] = encodeVowel(is_undo ? 0 : 1, vi.tone, vi.upper);
            return !is_undo;
        }
    }
    return false;
}

bool VnEngine::tryApplyHorn(char32_t target) {
    // Handle 'uo' -> 'ươ' when typing w/7
    bool changed = false;
    bool undid = false;
    for (int i = static_cast<int>(word_.size()) - 1; i >= 0; --i) {
        VowelInfo vi = decodeVowel(word_[i]);
        if (vi.base < 0) continue;
        char32_t plain = plainBaseChar(vi.base);
        if (target != 0 && plain != target) continue;

        if (plain == U'o') {
            if (vi.base == 8) {
                word_[i] = encodeVowel(6, vi.tone, vi.upper);
                undid = true;
            } else {
                word_[i] = encodeVowel(8, vi.tone, vi.upper);
                changed = true;
            }
        } else if (plain == U'u') {
            // Skip 'u' in 'qu'
            if (i > 0 && toLowerVn(word_[i - 1]) == U'q') continue;
            if (vi.base == 10) {
                word_[i] = encodeVowel(9, vi.tone, vi.upper);
                undid = true;
            } else {
                word_[i] = encodeVowel(10, vi.tone, vi.upper);
                changed = true;
            }
        }
        // If we just turned 'o' into 'ơ' and preceding char is 'u', turn 'u' into 'ư' too (ươ)
        if (changed && plain == U'o' && i > 0) {
            VowelInfo prev = decodeVowel(word_[i - 1]);
            if (prev.base == 9) {
                if (!(i - 1 > 0 && toLowerVn(word_[i - 2]) == U'q')) {
                    word_[i - 1] = encodeVowel(10, prev.tone, prev.upper);
                }
            }
            break;
        }
        if (changed || undid) break;
    }
    return changed && !undid;
}

bool VnEngine::tryApplyDStroke() {
    for (int i = static_cast<int>(word_.size()) - 1; i >= 0; --i) {
        if (word_[i] == U'd' || word_[i] == U'D') {
            bool upper = (word_[i] == U'D');
            word_[i] = upper ? U'Đ' : U'đ';
            return true;
        }
        if (word_[i] == U'đ' || word_[i] == U'Đ') {
            bool upper = (word_[i] == U'Đ');
            word_[i] = upper ? U'D' : U'd';
            return false; // Undo: append literal 'd'
        }
    }
    return false;
}

bool VnEngine::tryStandaloneW() {
    // Only convert 'w' -> 'ư' if word is empty or ends with a consonant (not 'q')
    if (word_.empty()) {
        word_.push_back(U'ư');
        return true;
    }
    char32_t last = toLowerVn(word_.back());
    if (decodeVowel(last).base < 0 && last != U'q' && isWordChar(static_cast<char>(last <= 127 ? last : 'a'))) {
        word_.push_back(U'ư');
        return true;
    }
    return false;
}

EditResult VnEngine::processChar(char ch) {
    if (!isWordChar(ch)) {
        reset();
        return {};
    }

    std::u32string old_word = word_;
    char low = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    bool is_upper = (ch >= 'A' && ch <= 'Z');

    // If word already contains digits, don't apply Vietnamese rules
    for (char32_t c : word_) {
        if (c >= U'0' && c <= U'9') {
            word_.push_back(static_cast<char32_t>(ch));
            raw_.push_back(ch);
            return {};
        }
    }

    if (cfg_.spell_check && !word_.empty() && !isValidVietnameseStructure(word_)) {
        std::u32string raw32 = utf8ToUtf32(raw_);
        if (word_ != raw32) {
            // Auto-restore raw ASCII word (like UniKey/EVKey) when typing an English word
            word_ = raw32;
            word_.push_back(static_cast<char32_t>(ch));
            raw_.push_back(ch);
            return makeDiffResult(old_word, word_);
        }
        word_.push_back(static_cast<char32_t>(ch));
        raw_.push_back(ch);
        return {};
    }

    bool transformed = false;
    bool undid = false;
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
            if (tryApplyTone(tone)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            }
        } else if (low == 'a' || low == 'e' || low == 'o') {
            std::u32string saved = word_;
            if (tryApplyCircumflex(static_cast<char32_t>(low))) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            }
        } else if (low == 'd') {
            std::u32string saved = word_;
            if (tryApplyDStroke()) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            }
        } else if (low == 'w') {
            std::u32string saved = word_;
            if (tryApplyHorn(0)) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            } else if (tryApplyBreve()) {
                transformed = true;
            } else if (word_ != saved) {
                undid = true;
            } else if (tryStandaloneW()) {
                if (is_upper) word_.back() = U'Ư';
                transformed = true;
            }
        }
    } else {
        // VNI
        if (ch >= '1' && ch <= '5') {
            std::u32string saved = word_;
            if (tryApplyTone(ch - '0')) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '0') {
            if (tryApplyTone(0)) transformed = true;
        } else if (ch == '6') {
            std::u32string saved = word_;
            if (tryApplyCircumflex(0)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '7') {
            std::u32string saved = word_;
            if (tryApplyHorn(0)) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '8') {
            std::u32string saved = word_;
            if (tryApplyBreve()) transformed = true;
            else if (word_ != saved) undid = true;
        } else if (ch == '9') {
            std::u32string saved = word_;
            if (tryApplyDStroke()) transformed = true;
            else if (word_ != saved) undid = true;
        }
    }

    if (undid) {
        // Undo transformation AND append the literal character
        word_.push_back(static_cast<char32_t>(ch));
        raw_.push_back(ch);
        return makeDiffResult(old_word, word_);
    }

    if (transformed) {
        if (cfg_.spell_check && !isValidVietnameseStructure(word_)) {
            // Revert transformation if result is not valid Vietnamese
            word_ = candidate;
            word_.push_back(static_cast<char32_t>(ch));
            raw_.push_back(ch);
            return {};
        }
        raw_.push_back(ch);
        return makeDiffResult(old_word, word_);
    }

    // Normal character: append to buffer, pass key through
    word_.push_back(static_cast<char32_t>(ch));
    raw_.push_back(ch);
    return {};
}

} // namespace vnwin
