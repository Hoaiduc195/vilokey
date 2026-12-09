#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace velokey {

enum class InputMethod {
    Telex = 0,
    Vni = 1,
};

struct MacroEntry {
    std::string trigger;
    std::string expansion;
};

struct EngineConfig {
    InputMethod method = InputMethod::Telex;
    bool modern_tone = true;        // true: hoà, thuỷ; false: hòa, thủy
    bool spell_check = true;        // validate Vietnamese phonology & orthography
    bool auto_restore = true;       // auto-restore non-Vietnamese words to raw ASCII
    bool free_tone_marking = true;  // allow tone/modifier keys anywhere in syllable
    bool standalone_w = true;       // Telex: allow standalone 'w' -> 'ư' at start/onset
    bool bracket_shortcut = false;  // Telex: optional '[' -> 'ư', ']' -> 'ơ'
    bool quick_telex = false;       // Telex: cc->ch, gg->gi, kk->kh, nn->ng, pp->ph, qq->qu, tt->th, uu->ư
    bool quick_start_consonant = false; // f->ph, j->gi, w->qu at word start
    bool quick_end_consonant = false;   // g->ng, h->nh, k->c at word end
    bool allow_foreign_consonants = false; // allow z, f, j, w as valid Vietnamese onsets ("zậy", "vui zẻ", "fải")
    bool code_smart_context = true;     // bypass inline `code` backticks & auto-restore func( / arr[ calls
    bool enable_macro = false;      // UniKey/EVKey text expansion macros
    std::vector<MacroEntry> macros = {};
    // User-configured English/technical words that auto-restore to raw ASCII on word boundary (case-preserving)
    std::vector<std::string> english_words = {};
};

MacroEntry parseMacroDefinition(const std::string& spec);
std::vector<MacroEntry> parseMacroStream(std::istream& in);
std::vector<MacroEntry> loadMacroFile(const std::string& filepath);
bool hasVietnameseChars(const std::u32string& w);

struct EditResult {
    bool handled = false;       // false = let the app handle the key normally
    size_t delete_count = 0;    // number of Unicode codepoints to delete before cursor
    std::string commit_text;    // UTF-8 string to insert
    std::u32string deleted_text; // exact UTF-32 suffix expected before cursor (for safe SurroundingText verification)
};

class VnEngine {
public:
    explicit VnEngine(EngineConfig cfg = {});

    void setConfig(const EngineConfig& cfg);
    const EngineConfig& config() const { return cfg_; }

    // Process a single printable ASCII character (or space/punctuation).
    // If handled == false, caller should forward the key normally.
    EditResult processChar(char ch);

    // Optional word-break commit check (e.g. before non-printable commit keys when safe).
    // Restores an incomplete transformed word back to raw_ without appending a delimiter, then resets.
    EditResult flushWordBreak();

    // Manually restore the currently-typed Vietnamese word back to its raw ASCII keystrokes
    // (EVKey-style instant restore key) and lock further transformations for the remainder of the word.
    EditResult restoreCurrentWord();

    // Notify engine that Backspace was pressed (1 codepoint deleted by app).
    void onBackspace();

    // Clear current word buffer (called on Enter, Tab, arrows, Ctrl/Alt, focus change).
    void reset();

    // Current word in UTF-8 / UTF-32 (useful for debugging/tests/surrounding check).
    std::string currentWordUtf8() const;
    const std::u32string& currentWordUtf32() const { return word_; }
    const std::string& currentRawAscii() const { return raw_; }

    // Linguistic helpers exposed for exhaustive unit testing.
    bool isCompleteVietnameseSyllable(const std::u32string& w) const;
    bool canRemainVietnameseInProgress(const std::u32string& w) const;

private:
    EngineConfig cfg_;

    // Current displayed word as UTF-32 codepoints.
    std::u32string word_;
    // Raw keystrokes that produced the current word (for undo / non-Vietnamese auto-restore).
    std::string raw_;
    // True if word_[0] ('ư'/'Ư') was produced by a standalone 'w'/'W' rather than 'uw'.
    bool standalone_w_active_ = false;
    // Bitmask / flag when user explicitly escaped a Telex/VNI transformation via double key;
    // suppresses re-applying transformations until word reset.
    bool escape_locked_ = false;
    // Specific lock when 'ooo' escaped 'ô' -> "oo", keeping 'oooo' -> "ooo" while still allowing tones ("soóc", "rơ-moóc").
    bool circumflex_o_escaped_ = false;
    // Bounded O(1) memory protection when typing > 64 continuous unspaced characters (e.g. JWTs, key hold).
    bool overflow_passthrough_ = false;
    // Set after '<2+ ASCII letters>.' or '@' so file extensions (.conf, .tar, .bar) and email hosts stay ASCII.
    bool next_dot_ascii_candidate_ = false;
    bool force_ascii_after_at_ = false;
    // Active while typing a filesystem path (/var/log, ~/.config/..., ./...) or URL (https://...) until whitespace/delimiter.
    bool in_path_or_url_ = false;
    // True when a quick-consonant expansion (e.g. f->ph, g->ng, cc->ch) modified pure-ASCII letters in word_.
    bool quick_consonant_used_ = false;
    // Markdown inline/fenced backtick code span tracking (`...` or ```...```)
    bool in_backtick_code_ = false;
    int backtick_fence_len_ = 0;
    int backtick_closing_run_ = 0;
    bool in_opening_backticks_ = false;
    bool last_char_toggled_backtick_ = false;
    // GNU/POSIX CLI '--long-flag' tracking (e.g. '--test-dir', '--var')
    int consecutive_hyphens_ = 0;
    bool in_cli_long_flag_ = false;
    // Shell variable ($VAR, ${VAR_NAME}) & backslash escape/regex/LaTeX (\w+, \bar{x}, \textbf{Tiếng Việt})
    bool in_shell_var_ = false;
    bool force_ascii_after_backslash_ = false;
    int consecutive_dots_ = 0;
    int consecutive_colons_ = 0;
    bool force_ascii_after_scope_ = false;
    bool force_ascii_after_underscore_ = false;
    bool next_arrow_ascii_candidate_ = false;
    std::u32string pending_arrow_word_;
    std::string pending_arrow_raw_;
    // Remember transformed stem before '.' so filenames like "test.cpp", "test.sh", "rust.rs", "car.png" auto-restore!
    std::u32string pending_dot_stem_word_;
    std::string pending_dot_stem_raw_;

    void clearWordStateOnly();

    bool hasActiveTransform() const {
        return hasVietnameseChars(word_) || quick_consonant_used_;
    }

    EditResult makeDiffResult(const std::u32string& old_word, const std::u32string& new_word);

    bool tryQuickStartConsonant(char ch);
    bool tryQuickTelex(char ch);
    bool tryQuickEndConsonant(char ch);

    bool tryApplyTone(int tone, bool consecutive_same_key, bool& out_non_consec_conflict);
    bool tryApplyCircumflex(char32_t target, bool consecutive_same_key);
    bool tryApplyHorn(char32_t target, bool consecutive_same_key, char raw_ch);
    bool tryApplyBreve(bool consecutive_same_key);
    bool tryApplyDStroke(bool consecutive_same_key);
    bool tryStandaloneW(bool is_upper);
    bool tryBracketShortcut(char ch);

    void normalizeUoCluster();
    void repositionExistingTone();
    void syncRawAfterBackspace(char32_t deleted_cp);
    bool tryExpandMacro(std::u32string& out_expanded) const;
    bool isCustomEnglishWord() const;

    int findToneTargetIndex(const std::u32string& w) const;
};

// UTF-8 <-> UTF-32 & Vietnamese Unicode case helpers
std::string utf32ToUtf8(const std::u32string& s);
std::u32string utf8ToUtf32(const std::string& s);
bool hasVietnameseChars(const std::u32string& w);
char32_t toLowerVnChar(char32_t ch);
char32_t toUpperVnChar(char32_t ch);
bool isLowerVnChar(char32_t ch);
bool isUpperVnChar(char32_t ch);

} // namespace velokey
