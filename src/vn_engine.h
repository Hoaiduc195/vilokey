#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vnwin {

enum class InputMethod {
    Telex = 0,
    Vni = 1,
};

struct EngineConfig {
    InputMethod method = InputMethod::Telex;
    bool modern_tone = true;   // true: hòa -> hoà, thủy -> thuỷ
    bool spell_check = true;   // avoid transforming obvious non-Vietnamese words
};

struct EditResult {
    bool handled = false;       // false = let the app handle the key normally
    size_t delete_count = 0;    // number of Unicode codepoints to delete before cursor
    std::string commit_text;    // UTF-8 string to insert
};

class VnEngine {
public:
    explicit VnEngine(EngineConfig cfg = {});

    void setConfig(const EngineConfig& cfg);
    const EngineConfig& config() const { return cfg_; }

    // Process a single printable ASCII character (or space/punctuation).
    // If handled == false, caller should forward the key normally.
    EditResult processChar(char ch);

    // Notify engine that Backspace was pressed.
    void onBackspace();

    // Clear current word buffer (called on Enter, Tab, arrows, Ctrl/Alt, focus change).
    void reset();

    // Current word in UTF-8 (useful for debugging/tests).
    std::string currentWordUtf8() const;

private:
    EngineConfig cfg_;

    // Logical representation of the current word:
    // Each character is stored as UTF-32 codepoint.
    std::u32string word_;
    // Raw keystrokes that produced the current word (for undo / non-Vietnamese restore).
    std::string raw_;

    EditResult makeDiffResult(const std::u32string& old_word, const std::u32string& new_word);

    bool tryApplyTone(int tone);          // 1:sắc, 2:huyền, 3:hỏi, 4:ngã, 5:nặng, 0:clear
    bool tryApplyCircumflex(char32_t target); // 'a', 'e', 'o' (0 = any valid)
    bool tryApplyHorn(char32_t target);       // 'o', 'u' (0 = any valid)
    bool tryApplyBreve();                     // 'a' -> 'ă'
    bool tryApplyDStroke();                   // 'd' -> 'đ'
    bool tryStandaloneW();                    // 'w' -> 'ư' (Telex)

    bool isValidVietnameseStructure(const std::u32string& w) const;
    int findToneTargetIndex(const std::u32string& w) const;
};

// UTF-8 <-> UTF-32 helpers
std::string utf32ToUtf8(const std::u32string& s);
std::u32string utf8ToUtf32(const std::string& s);

} // namespace vnwin
