#include "velokey.h"

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/standardpath.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputpanel.h>
#include <fcitx/statusarea.h>
#include <fcitx/surroundingtext.h>
#include <fcitx/userinterfacemanager.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <string_view>

namespace velokey {

namespace {

// Standard Linux XKB keycode for BackSpace (evdev KEY_BACKSPACE 14 + 8 = 22).
// Providing the hardware keycode ensures Wayland virtual_keyboard, XWayland,
// Chromium/Electron, and GPU terminals (Kitty/Alacritty/WezTerm) never drop forwarded BackSpaces.
constexpr uint32_t kLinuxXkbBackspaceKeycode = 22;

std::string toLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool wildcardMatch(std::string_view pat, std::string_view str) {
    size_t p = 0, s = 0;
    size_t star_idx = std::string_view::npos, match_idx = 0;
    while (s < str.size()) {
        if (p < pat.size() && (pat[p] == '?' || pat[p] == str[s])) {
            ++p;
            ++s;
        } else if (p < pat.size() && pat[p] == '*') {
            star_idx = p++;
            match_idx = s;
        } else if (star_idx != std::string_view::npos) {
            p = star_idx + 1;
            s = ++match_idx;
        } else {
            return false;
        }
    }
    while (p < pat.size() && pat[p] == '*') ++p;
    return p == pat.size();
}

bool isDefaultGameOrWineProcess(std::string_view prog) {
    if (prog.size() >= 4 && prog.substr(prog.size() - 4) == ".exe") return true;
    static constexpr std::string_view kGamePatterns[] = {
        "steam_app_", "gamescope", "wine-preloader", "wine64-preloader",
        "cs2", "dota2", "hl2_linux", "minecraft", "prismlauncher"
    };
    for (auto pat : kGamePatterns) {
        if (prog.find(pat) != std::string_view::npos) return true;
    }
    return false;
}

// Apps whose toolkit advertises SurroundingText but handles deleteSurroundingText unreliably
// (e.g. JetBrains Java Swing/JBR IDEs: CLion, IntelliJ, PyCharm, WebStorm, GoLand, Android Studio).
bool hasBrokenSurroundingDeleteQuirk(std::string_view prog_lower) {
    return prog_lower.find("jetbrains") != std::string_view::npos;
}

bool isPureModifierKey(fcitx::KeySym sym) {
    switch (sym) {
        case FcitxKey_Shift_L:
        case FcitxKey_Shift_R:
        case FcitxKey_Control_L:
        case FcitxKey_Control_R:
        case FcitxKey_Alt_L:
        case FcitxKey_Alt_R:
        case FcitxKey_Meta_L:
        case FcitxKey_Meta_R:
        case FcitxKey_Super_L:
        case FcitxKey_Super_R:
        case FcitxKey_Hyper_L:
        case FcitxKey_Hyper_R:
        case FcitxKey_Caps_Lock:
        case FcitxKey_Shift_Lock:
        case FcitxKey_Num_Lock:
        case FcitxKey_Scroll_Lock:
        case FcitxKey_ISO_Level3_Shift:
        case FcitxKey_ISO_Level5_Shift:
            return true;
        default:
            return false;
    }
}

void clearAnyResidualPreedit(fcitx::InputContext* ic) {
    if (!ic) return;
    ic->inputPanel().reset();
    ic->updatePreedit();
}

} // namespace

void VeloKeyState::flushPendingCommit(fcitx::InputContext* ic) {
    if (pending_timer_) {
        pending_timer_.reset();
    }
    if (!pending_commit_.empty()) {
        std::string text = std::move(pending_commit_);
        pending_commit_.clear();
        if (ic) {
            ic->commitString(text);
        }
    }
}

void VeloKeyState::cancelPendingCommit() {
    pending_timer_.reset();
    pending_commit_.clear();
}

VeloKeyEngine::VeloKeyEngine(fcitx::Instance* instance)
    : instance_(instance),
      factory_([this](fcitx::InputContext& ic) {
          return new VeloKeyState(makeEngineConfig(), isDefaultEnglishApp(&ic));
      }) {
    reloadConfig();
    instance_->inputContextManager().registerProperty("velokeyState", &factory_);
    initTrayActions();
}

EngineConfig VeloKeyEngine::makeEngineConfig() const {
    EngineConfig cfg;
    cfg.method = *config_.inputMethod;
    cfg.modern_tone = *config_.modernTone;
    cfg.free_tone_marking = *config_.freeToneMarking;
    cfg.spell_check = *config_.spellCheck;
    cfg.allow_foreign_consonants = *config_.allowForeignConsonants;
    cfg.auto_restore = *config_.autoRestore;
    cfg.english_words = *config_.englishWords;
    cfg.code_smart_context = *config_.codeSmartContext;
    cfg.standalone_w = *config_.standaloneW;
    cfg.bracket_shortcut = *config_.bracketShortcut;
    cfg.quick_telex = *config_.quickTelex;
    cfg.quick_start_consonant = *config_.quickStartConsonant;
    cfg.quick_end_consonant = *config_.quickEndConsonant;
    cfg.enable_macro = *config_.enableMacro;
    for (const auto& spec : *config_.macros) {
        MacroEntry me = parseMacroDefinition(spec);
        if (!me.trigger.empty()) {
            cfg.macros.push_back(std::move(me));
        }
    }
    std::string mpath = *config_.macroFilePath;
    if (mpath.size() >= 2 && mpath[0] == '~' && mpath[1] == '/') {
        if (const char* home = std::getenv("HOME")) {
            mpath = std::string(home) + mpath.substr(1);
        }
    }
    for (auto& file_me : loadMacroFile(mpath)) {
        bool updated = false;
        for (auto& existing : cfg.macros) {
            if (existing.trigger == file_me.trigger) {
                existing.expansion = std::move(file_me.expansion);
                updated = true;
                break;
            }
        }
        if (!updated) {
            cfg.macros.push_back(std::move(file_me));
        }
    }
    return cfg;
}

void VeloKeyEngine::propagateConfigToContexts() {
    EngineConfig cfg = makeEngineConfig();
    instance_->inputContextManager().foreach([&cfg, this](fcitx::InputContext* ic) {
        if (auto* st = ic->propertyFor(&factory_)) {
            st->engine().setConfig(cfg);
        }
        syncTrayActions(ic);
        return true;
    });
}

void VeloKeyEngine::initTrayActions() {
    auto* ui = &instance_->userInterfaceManager();

    ui->registerAction("velokey-menu", &rootMenuAction_);
    ui->registerAction("velokey-toggle-vn-en", &toggleSubModeAction_);
    ui->registerAction("velokey-toggle-method", &toggleMethodAction_);
    ui->registerAction("velokey-toggle-modern-tone", &toggleModernToneAction_);
    ui->registerAction("velokey-toggle-auto-restore", &toggleAutoRestoreAction_);
    ui->registerAction("velokey-toggle-macro", &toggleMacroAction_);

    toggleModernToneAction_.setCheckable(true);
    toggleAutoRestoreAction_.setCheckable(true);
    toggleMacroAction_.setCheckable(true);

    trayMenu_.addAction(&toggleSubModeAction_);
    trayMenu_.addAction(&toggleMethodAction_);
    trayMenu_.addAction(&toggleModernToneAction_);
    trayMenu_.addAction(&toggleAutoRestoreAction_);
    trayMenu_.addAction(&toggleMacroAction_);
    rootMenuAction_.setMenu(&trayMenu_);

    signalConns_.push_back(toggleSubModeAction_.connect<fcitx::SimpleAction::Activated>(
        [this](fcitx::InputContext* ic) {
            if (!ic) return;
            if (auto* st = ic->propertyFor(&factory_)) {
                st->setEnglishSubMode(!st->englishSubMode());
            }
            syncTrayActions(ic);
            instance_->userInterfaceManager().update(
                fcitx::UserInterfaceComponent::StatusArea, ic);
        }));

    signalConns_.push_back(toggleMethodAction_.connect<fcitx::SimpleAction::Activated>(
        [this](fcitx::InputContext* ic) {
            InputMethod next = (*config_.inputMethod == InputMethod::Telex)
                                   ? InputMethod::Vni
                                   : InputMethod::Telex;
            config_.inputMethod.setValue(next);
            fcitx::safeSaveAsIni(config_, "conf/velokey.conf");
            propagateConfigToContexts();
            if (ic) {
                instance_->userInterfaceManager().update(
                    fcitx::UserInterfaceComponent::StatusArea, ic);
            }
        }));

    signalConns_.push_back(toggleModernToneAction_.connect<fcitx::SimpleAction::Activated>(
        [this](fcitx::InputContext*) {
            config_.modernTone.setValue(!*config_.modernTone);
            fcitx::safeSaveAsIni(config_, "conf/velokey.conf");
            propagateConfigToContexts();
        }));

    signalConns_.push_back(toggleAutoRestoreAction_.connect<fcitx::SimpleAction::Activated>(
        [this](fcitx::InputContext*) {
            config_.autoRestore.setValue(!*config_.autoRestore);
            fcitx::safeSaveAsIni(config_, "conf/velokey.conf");
            propagateConfigToContexts();
        }));

    signalConns_.push_back(toggleMacroAction_.connect<fcitx::SimpleAction::Activated>(
        [this](fcitx::InputContext*) {
            config_.enableMacro.setValue(!*config_.enableMacro);
            fcitx::safeSaveAsIni(config_, "conf/velokey.conf");
            propagateConfigToContexts();
        }));

    syncTrayActions(nullptr);
}

void VeloKeyEngine::syncTrayActions(fcitx::InputContext* ic) {
    bool is_en = ic ? isEffectiveEnglishMode(ic) : false;
    bool is_vni = (*config_.inputMethod == InputMethod::Vni);

    rootMenuAction_.setIcon(is_en ? "fcitx-velokey-en" : "fcitx-velokey");
    rootMenuAction_.setShortText(
        is_en ? _("VeloKey: English (EN)")
              : (is_vni ? _("VeloKey: Tiếng Việt (VNI)") : _("VeloKey: Tiếng Việt (Telex)")));

    toggleSubModeAction_.setIcon(is_en ? "fcitx-velokey-en" : "fcitx-velokey");
    toggleSubModeAction_.setShortText(
        is_en ? _("Chế độ cửa sổ: Tiếng Anh -> Bấm để bật Tiếng Việt")
              : _("Chế độ cửa sổ: Tiếng Việt -> Bấm để tạm sang Tiếng Anh"));

    toggleMethodAction_.setShortText(
        is_vni ? _("Kiểu gõ hiện tại: VNI (Bấm để đổi sang Telex)")
               : _("Kiểu gõ hiện tại: Telex (Bấm để đổi sang VNI)"));

    toggleModernToneAction_.setShortText(_("Đặt dấu kiểu mới (hoà, thuỷ)"));
    toggleModernToneAction_.setChecked(*config_.modernTone);

    toggleAutoRestoreAction_.setShortText(_("Tự khôi phục từ Tiếng Anh (Auto-Restore)"));
    toggleAutoRestoreAction_.setChecked(*config_.autoRestore);

    toggleMacroAction_.setShortText(_("Bật Gõ tắt (Macro)"));
    toggleMacroAction_.setChecked(*config_.enableMacro);

    if (ic) {
        rootMenuAction_.update(ic);
        toggleSubModeAction_.update(ic);
        toggleMethodAction_.update(ic);
        toggleModernToneAction_.update(ic);
        toggleAutoRestoreAction_.update(ic);
        toggleMacroAction_.update(ic);
    }
}

void VeloKeyEngine::reloadConfig() {
    fcitx::readAsIni(config_, "conf/velokey.conf");
}

void VeloKeyEngine::setConfig(const fcitx::RawConfig& config) {
    config_.load(config, true);
    fcitx::safeSaveAsIni(config_, "conf/velokey.conf");
    propagateConfigToContexts();
}

bool VeloKeyEngine::isExcludedApp(fcitx::InputContext* ic) const {
    if (!ic) return false;
    std::string prog = toLowerAscii(ic->program());
    if (prog.empty()) return false;
    if (*config_.bypassWineAndGames && isDefaultGameOrWineProcess(prog)) {
        return true;
    }
    for (const auto& ex : *config_.excludedApps) {
        if (ex.empty()) continue;
        std::string pat = toLowerAscii(ex);
        if (pat.find('*') != std::string::npos || pat.find('?') != std::string::npos) {
            if (wildcardMatch(pat, prog)) return true;
        } else if (prog.find(pat) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool VeloKeyEngine::isDefaultEnglishApp(fcitx::InputContext* ic) const {
    if (!ic) return false;
    std::string prog = toLowerAscii(ic->program());
    if (prog.empty()) return false;
    for (const auto& pat_raw : *config_.defaultEnglishApps) {
        if (pat_raw.empty()) continue;
        std::string pat = toLowerAscii(pat_raw);
        if (pat.find('*') != std::string::npos || pat.find('?') != std::string::npos) {
            if (wildcardMatch(pat, prog)) return true;
        } else if (prog.find(pat) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool VeloKeyEngine::isEffectiveEnglishMode(fcitx::InputContext* ic) const {
    if (!ic) return false;
    if (isExcludedApp(ic)) return true;
    if (auto* st = ic->propertyFor(&factory_)) {
        return st->englishSubMode();
    }
    return false;
}

std::string VeloKeyEngine::subMode(const fcitx::InputMethodEntry&,
                                 fcitx::InputContext& ic) {
    if (isEffectiveEnglishMode(&ic)) {
        return _("English (Bypass)");
    }
    return (*config_.inputMethod == InputMethod::Vni) ? _("Tiếng Việt (VNI)")
                                                      : _("Tiếng Việt (Telex)");
}

std::string VeloKeyEngine::subModeIconImpl(const fcitx::InputMethodEntry&,
                                         fcitx::InputContext& ic) {
    return isEffectiveEnglishMode(&ic) ? "fcitx-velokey-en" : "fcitx-velokey";
}

std::string VeloKeyEngine::subModeLabelImpl(const fcitx::InputMethodEntry&,
                                          fcitx::InputContext& ic) {
    return isEffectiveEnglishMode(&ic) ? "EN" : "VN";
}

bool VeloKeyEngine::canSafelyUseSurroundingText(fcitx::InputContext* ic,
                                              const EditResult& res) const {
    if (!ic) return false;
    auto flags = ic->capabilityFlags();
    if (!flags.test(fcitx::CapabilityFlag::SurroundingText)) return false;
    if (flags.test(fcitx::CapabilityFlag::Password)) return false;
    // Chrome/Chromium Omnibox sets Url flag and silently ignores deleteSurroundingText
    if (flags.test(fcitx::CapabilityFlag::Url)) return false;

    std::string_view frontend = ic->frontendName();
    if (frontend == "xim") return false;

    std::string prog_low = toLowerAscii(ic->program());
    if (hasBrokenSurroundingDeleteQuirk(prog_low)) return false;

    const auto& st = ic->surroundingText();
    if (!st.isValid()) return false;
    // Do not use deleteSurroundingText if there is an active text selection
    if (st.cursor() != st.anchor()) return false;

    if (res.delete_count == 0) return true;

    std::u32string u32 = utf8ToUtf32(st.text());
    size_t cursor = st.cursor();
    if (cursor < res.delete_count || cursor > u32.size()) {
        return false;
    }

    // Verify that the exact characters immediately preceding the cursor match what our
    // engine expects to delete. If surrounding text is stale (e.g. fast typing in Electron),
    // automatically fall back to FakeBackspace so characters are never duplicated.
    if (!res.deleted_text.empty()) {
        std::u32string actual = u32.substr(cursor - res.delete_count, res.delete_count);
        if (actual != res.deleted_text) {
            return false;
        }
    }

    return true;
}

void VeloKeyEngine::activate(const fcitx::InputMethodEntry&,
                           fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    clearAnyResidualPreedit(ic);
    if (auto* st = ic->propertyFor(&factory_)) {
        st->flushPendingCommit(ic);
        st->engine().setConfig(makeEngineConfig());
        st->resetEngineState();
    }
    syncTrayActions(ic);
    ic->statusArea().addAction(fcitx::StatusGroup::InputMethod, &rootMenuAction_);
}

void VeloKeyEngine::deactivate(const fcitx::InputMethodEntry&,
                              fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    if (auto* st = ic->propertyFor(&factory_)) {
        st->flushPendingCommit(ic);
        st->resetEngineState();
    }
    clearAnyResidualPreedit(ic);
}

void VeloKeyEngine::reset(const fcitx::InputMethodEntry&,
                         fcitx::InputContextEvent& event) {
    auto* ic = event.inputContext();
    if (auto* st = ic->propertyFor(&factory_)) {
        st->flushPendingCommit(ic);
        st->resetEngineState();
    }
}

void VeloKeyEngine::applyEdit(fcitx::InputContext* ic,
                            VeloKeyState* state,
                            const EditResult& res) {
    if (!res.handled) return;

    bool use_surrounding = false;
    if (*config_.outputMode == OutputMode::SurroundingText) {
        const auto& st = ic->surroundingText();
        auto flags = ic->capabilityFlags();
        use_surrounding = flags.test(fcitx::CapabilityFlag::SurroundingText) &&
                          !flags.test(fcitx::CapabilityFlag::Url) &&
                          ic->frontendName() != "xim" &&
                          st.isValid() &&
                          st.cursor() == st.anchor() &&
                          st.cursor() >= res.delete_count;
    } else if (*config_.outputMode == OutputMode::Auto) {
        use_surrounding = canSafelyUseSurroundingText(ic, res);
    }

    if (res.delete_count > 0) {
        if (use_surrounding) {
            ic->deleteSurroundingText(-static_cast<int>(res.delete_count),
                                      static_cast<unsigned int>(res.delete_count));
            if (!res.commit_text.empty()) {
                ic->commitString(res.commit_text);
            }
            return;
        }

        constexpr size_t kMaxSyntheticBackspaces = 64;
        const size_t safe_del = std::min(res.delete_count, kMaxSyntheticBackspaces);
        const fcitx::Key bsKey(FcitxKey_BackSpace, fcitx::KeyStates{}, kLinuxXkbBackspaceKeycode);
        state->setIgnoreSynthetic(true);
        for (size_t i = 0; i < safe_del; ++i) {
            ic->forwardKey(bsKey, false);
            ic->forwardKey(bsKey, true);
        }
        state->setIgnoreSynthetic(false);

        int delay_ms = *config_.backspaceDelayMs;
        if (delay_ms > 0 && !res.commit_text.empty()) {
            auto ic_ref = ic->watch();
            uint64_t fire_time = fcitx::now(CLOCK_MONOTONIC) +
                                 static_cast<uint64_t>(delay_ms) * 1000ULL;
            auto timer = instance_->eventLoop().addTimeEvent(
                CLOCK_MONOTONIC,
                fire_time,
                0,
                [this, ic_ref](fcitx::EventSourceTime*, uint64_t) {
                    if (auto* valid_ic = ic_ref.get()) {
                        if (auto* st = valid_ic->propertyFor(&factory_)) {
                            st->flushPendingCommit(valid_ic);
                        }
                    }
                    return false;
                });
            state->setPendingCommit(res.commit_text, std::move(timer));
            return;
        }
    }

    if (!res.commit_text.empty()) {
        ic->commitString(res.commit_text);
    }
}

void VeloKeyEngine::keyEvent(const fcitx::InputMethodEntry&,
                           fcitx::KeyEvent& keyEvent) {
    fcitx::InputContext* ic = keyEvent.inputContext();
    auto* state = ic->propertyFor(&factory_);
    if (!state) return;

    if (state->ignoreSynthetic()) return;

    if (keyEvent.isRelease()) return;

    // Ensure any delayed commit from a prior keystroke is flushed in strict FIFO order
    if (state->hasPendingCommit()) {
        state->flushPendingCommit(ic);
    }

    // Optional per-window VN/EN sub-mode toggle hotkey
    if (!config_.toggleVnEnKeys->empty() &&
        (keyEvent.rawKey().checkKeyList(*config_.toggleVnEnKeys) ||
         keyEvent.key().checkKeyList(*config_.toggleVnEnKeys))) {
        state->setEnglishSubMode(!state->englishSubMode());
        syncTrayActions(ic);
        instance_->userInterfaceManager().update(
            fcitx::UserInterfaceComponent::StatusArea, ic);
        keyEvent.filterAndAccept();
        return;
    }

    if (isExcludedApp(ic) || state->englishSubMode() ||
        ic->capabilityFlags().test(fcitx::CapabilityFlag::Password)) {
        state->resetEngineState();
        return;
    }

    const fcitx::Key& key = keyEvent.key();
    fcitx::KeySym sym = key.sym();

    // Pure modifier keys (Shift, CapsLock, NumLock...) must not reset the current word
    if (isPureModifierKey(sym)) {
        return;
    }

    // EVKey-style instant word-restore hotkey: check both rawKey() and normalized key()
    // because Fcitx5 Key::normalize() strips Shift from non-printable keys like Shift+Escape!
    if (keyEvent.rawKey().checkKeyList(*config_.restoreWordKeys) ||
        key.checkKeyList(*config_.restoreWordKeys)) {
        EditResult restored = state->engine().restoreCurrentWord();
        if (restored.handled) {
            keyEvent.filterAndAccept();
            applyEdit(ic, state, restored);
            return;
        }
    }

    // Ignore shortcuts (Ctrl, Alt, Super, Hyper, Meta) and reset current word buffer
    if (key.states().testAny(fcitx::KeyStates{fcitx::KeyState::Ctrl,
                                              fcitx::KeyState::Alt,
                                              fcitx::KeyState::Super,
                                              fcitx::KeyState::Hyper,
                                              fcitx::KeyState::Meta})) {
        state->resetEngineState();
        return;
    }

    if (sym == FcitxKey_BackSpace) {
        state->engine().onBackspace();
        if (state->engine().currentWordUtf32().empty()) {
            state->setSurroundingVerifiedForWord(false);
        }
        return;
    }

    // Translate printable ASCII or Numpad printable characters
    char ch = '\0';
    if (sym >= 0x20 && sym <= 0x7E) {
        ch = static_cast<char>(sym);
    } else if (sym >= FcitxKey_KP_Space && sym <= FcitxKey_KP_9) {
        uint32_t ucs = fcitx::Key::keySymToUnicode(sym);
        if (ucs >= 0x20 && ucs <= 0x7E) {
            ch = static_cast<char>(ucs);
        }
    }

    if (ch == '\0') {
        // Non-printable key (Return, Tab, Escape, Arrows, Home/End, Delete, F1-F12...):
        // If Return or Tab is pressed and SurroundingText is verified atomic, flush incomplete English word restore;
        // otherwise simply reset the buffer without risking synthetic key reordering.
        if (sym == FcitxKey_Return || sym == FcitxKey_KP_Enter || sym == FcitxKey_Tab) {
            EditResult wb = state->engine().flushWordBreak();
            state->setSurroundingVerifiedForWord(false);
            if (wb.handled && canSafelyUseSurroundingText(ic, wb)) {
                applyEdit(ic, state, wb);
            }
        } else {
            state->resetEngineState();
        }
        return;
    }

    // Detect unannounced mouse-click cursor jump or text selection in apps with working SurroundingText:
    // If SurroundingText previously matched the current word, and now no longer ends with currentWordUtf32()
    // (or user highlighted a selection), reset the word buffer so we never corrupt text at the new cursor!
    const auto& cur_word = state->engine().currentWordUtf32();
    if (cur_word.empty()) {
        state->setSurroundingVerifiedForWord(false);
    } else if (ic->capabilityFlags().test(fcitx::CapabilityFlag::SurroundingText) &&
               !ic->capabilityFlags().test(fcitx::CapabilityFlag::Url) &&
               ic->frontendName() != "xim" &&
               !hasBrokenSurroundingDeleteQuirk(toLowerAscii(ic->program())) &&
               ic->surroundingText().isValid()) {
        const auto& st = ic->surroundingText();
        std::u32string u32 = utf8ToUtf32(st.text());
        size_t cur = st.cursor();
        bool matches_here = (st.cursor() == st.anchor()) &&
                            (cur >= cur_word.size()) &&
                            (cur <= u32.size()) &&
                            (u32.substr(cur - cur_word.size(), cur_word.size()) == cur_word);
        if (matches_here) {
            state->setSurroundingVerifiedForWord(true);
        } else if (state->surroundingVerifiedForWord() || st.cursor() != st.anchor()) {
            state->resetEngineState();
        }
    }

    EditResult res = state->engine().processChar(ch);
    if (state->engine().currentWordUtf32().empty()) {
        state->setSurroundingVerifiedForWord(false);
    }
    if (res.handled) {
        keyEvent.filterAndAccept();
        applyEdit(ic, state, res);
    }
}

} // namespace velokey

FCITX_ADDON_FACTORY(velokey::VeloKeyFactory)
