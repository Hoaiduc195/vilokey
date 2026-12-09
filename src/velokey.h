#pragma once

#include "vn_engine.h"

#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-config/option.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/trackableobject.h>
#include <fcitx/action.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>
#include <fcitx/menu.h>

#include <memory>
#include <string>
#include <vector>

namespace velokey {

enum class OutputMode {
    Auto = 0,
    FakeBackspace = 1,
    SurroundingText = 2,
};

FCITX_CONFIG_ENUM_NAME_WITH_I18N(InputMethod, N_("Telex"), N_("VNI"));
FCITX_CONFIG_ENUM_NAME_WITH_I18N(
    OutputMode,
    N_("Smart Auto (Verified SurroundingText + FakeBackspace)"),
    N_("Windows-style FakeBackspace (Best for Chrome/Electron/Terminals)"),
    N_("SurroundingText Always"));

FCITX_CONFIGURATION(
    VeloKeyConfig,
    fcitx::OptionWithAnnotation<InputMethod, InputMethodI18NAnnotation> inputMethod{
        this, "InputMethod", _("Input Method (Kiểu gõ)"), InputMethod::Telex};
    fcitx::Option<bool> modernTone{
        this, "ModernTone", _("Modern Tone Placement (hoà, thuỷ)"), true};
    fcitx::Option<bool> freeToneMarking{
        this, "FreeToneMarking", _("Free Tone & Modifier Placement (toans / toasn)"), true};
    fcitx::Option<bool> spellCheck{
        this, "SpellCheck", _("Vietnamese Spell Check (Kiểm tra chính tả)"), true};
    fcitx::Option<bool> allowForeignConsonants{
        this,
        "AllowForeignConsonants",
        _("Allow z, f, j, w as Initial Consonants (zậy, vui zẻ, fải)"),
        false};
    fcitx::Option<bool> autoRestore{
        this, "AutoRestore", _("Auto-Restore English Words (windows, arch, bash...)"), true};
    fcitx::Option<std::vector<std::string>> englishWords{
        this,
        "EnglishWords",
        _("Custom English Words (always restore to ASCII, e.g. rust, test, var)"),
        {}};
    fcitx::Option<bool> codeSmartContext{
        this,
        "CodeSmartContext",
        _("Smart Code Context (bypass `inline code` backticks & restore func( / arr[ calls)"),
        true};
    fcitx::Option<bool> standaloneW{
        this, "StandaloneW", _("Telex: Allow Standalone 'w' -> 'ư'"), true};
    fcitx::Option<bool> bracketShortcut{
        this, "BracketShortcut", _("Telex: Bracket Shortcuts '[' -> 'ư', ']' -> 'ơ'"), false};
    fcitx::Option<bool> quickTelex{
        this, "QuickTelex", _("Quick Telex (cc->ch, gg->gi, kk->kh, nn->ng, pp->ph, qq->qu, tt->th, uu->ư)"), false};
    fcitx::Option<bool> quickStartConsonant{
        this, "QuickStartConsonant", _("Quick Start Consonant (f->ph, j->gi, w->qu)"), false};
    fcitx::Option<bool> quickEndConsonant{
        this, "QuickEndConsonant", _("Quick End Consonant (g->ng, h->nh, k->c)"), false};
    fcitx::Option<bool> enableMacro{
        this, "EnableMacro", _("Enable Text Expansion Macros (Gõ tắt UniKey/EVKey)"), false};
    fcitx::Option<std::vector<std::string>> macros{
        this,
        "Macros",
        _("Macro Definitions (key=expansion, Smart Case)"),
        {"vn=Việt Nam", "ko=không", "dc=được", "tphcm=Thành phố Hồ Chí Minh"}};
    fcitx::Option<std::string> macroFilePath{
        this,
        "MacroFilePath",
        _("UniKey/EVKey Macro File Path (supports Windows ukmacro.txt format)"),
        "~/.config/fcitx5/velokey-macros.txt"};
    fcitx::Option<fcitx::KeyList> restoreWordKeys{
        this,
        "RestoreWordKeys",
        _("Instant Word-Restore Hotkey (Khôi phục từ đang gõ về Tiếng Anh)"),
        {fcitx::Key("Shift+Escape")}};
    fcitx::Option<fcitx::KeyList> toggleVnEnKeys{
        this,
        "ToggleVnEnKeys",
        _("Per-Window VN/EN Sub-Mode Toggle Hotkey (optional internal toggle)"),
        {}};
    fcitx::Option<std::vector<std::string>> defaultEnglishApps{
        this,
        "DefaultEnglishApps",
        _("Start in English Sub-Mode for Apps (can still toggle to VN, e.g. kitty, nvim)"),
        {}};
    fcitx::OptionWithAnnotation<OutputMode, OutputModeI18NAnnotation> outputMode{
        this, "OutputMode", _("No-Preedit Output Mode"), OutputMode::Auto};
    fcitx::Option<int, fcitx::IntConstrain> backspaceDelayMs{
        this,
        "BackspaceDelayMs",
        _("FakeBackspace Commit Delay in ms (0 = instant, 5-15 = fix slow Wayland/Electron apps)"),
        0,
        fcitx::IntConstrain(0, 50)};
    fcitx::Option<bool> bypassWineAndGames{
        this,
        "BypassWineAndGames",
        _("Auto-Bypass Steam/Proton, Wine (.exe), and Gamescope (WASD Game Protection)"),
        true};
    fcitx::Option<std::vector<std::string>> excludedApps{
        this,
        "ExcludedApps",
        _("Excluded Applications (substring or * wildcard, e.g. cs2, *craft*)"),
        {}};);

class VeloKeyState : public fcitx::InputContextProperty {
public:
    explicit VeloKeyState(const EngineConfig& cfg, bool english_submode = false)
        : engine_(cfg), english_submode_(english_submode) {}

    VnEngine& engine() { return engine_; }
    void setIgnoreSynthetic(bool v) { ignore_synthetic_ = v; }
    bool ignoreSynthetic() const { return ignore_synthetic_; }

    bool englishSubMode() const { return english_submode_; }
    void setEnglishSubMode(bool en) {
        english_submode_ = en;
        resetEngineState();
    }

    void setSurroundingVerifiedForWord(bool v) { surrounding_verified_for_word_ = v; }
    bool surroundingVerifiedForWord() const { return surrounding_verified_for_word_; }

    void resetEngineState() {
        engine_.reset();
        surrounding_verified_for_word_ = false;
    }

    void setPendingCommit(std::string text, std::unique_ptr<fcitx::EventSourceTime> timer) {
        pending_commit_ = std::move(text);
        pending_timer_ = std::move(timer);
    }

    bool hasPendingCommit() const { return !pending_commit_.empty(); }

    void flushPendingCommit(fcitx::InputContext* ic);
    void cancelPendingCommit();

private:
    VnEngine engine_;
    bool english_submode_ = false;
    bool ignore_synthetic_ = false;
    bool surrounding_verified_for_word_ = false;
    std::string pending_commit_;
    std::unique_ptr<fcitx::EventSourceTime> pending_timer_;
};

class VeloKeyEngine final : public fcitx::InputMethodEngineV2 {
public:
    explicit VeloKeyEngine(fcitx::Instance* instance);

    void activate(const fcitx::InputMethodEntry& entry,
                  fcitx::InputContextEvent& event) override;
    void deactivate(const fcitx::InputMethodEntry& entry,
                    fcitx::InputContextEvent& event) override;
    void keyEvent(const fcitx::InputMethodEntry& entry,
                  fcitx::KeyEvent& keyEvent) override;
    void reset(const fcitx::InputMethodEntry& entry,
               fcitx::InputContextEvent& event) override;

    std::string subMode(const fcitx::InputMethodEntry& entry,
                        fcitx::InputContext& ic) override;
    std::string subModeIconImpl(const fcitx::InputMethodEntry& entry,
                                fcitx::InputContext& ic) override;
    std::string subModeLabelImpl(const fcitx::InputMethodEntry& entry,
                                 fcitx::InputContext& ic) override;

    const fcitx::Configuration* getConfig() const override { return &config_; }
    void setConfig(const fcitx::RawConfig& config) override;
    void reloadConfig() override;

private:
    fcitx::Instance* instance_;
    VeloKeyConfig config_;
    fcitx::FactoryFor<VeloKeyState> factory_;

    // Windows UniKey/EVKey-style system tray quick-toggle menu actions
    fcitx::SimpleAction rootMenuAction_;
    fcitx::Menu trayMenu_;
    fcitx::SimpleAction toggleSubModeAction_;
    fcitx::SimpleAction toggleMethodAction_;
    fcitx::SimpleAction toggleModernToneAction_;
    fcitx::SimpleAction toggleAutoRestoreAction_;
    fcitx::SimpleAction toggleMacroAction_;
    std::vector<fcitx::ScopedConnection> signalConns_;

    EngineConfig makeEngineConfig() const;
    void propagateConfigToContexts();
    void initTrayActions();
    void syncTrayActions(fcitx::InputContext* ic);
    bool isExcludedApp(fcitx::InputContext* ic) const;
    bool isDefaultEnglishApp(fcitx::InputContext* ic) const;
    bool isEffectiveEnglishMode(fcitx::InputContext* ic) const;
    bool canSafelyUseSurroundingText(fcitx::InputContext* ic, const EditResult& res) const;
    void applyEdit(fcitx::InputContext* ic, VeloKeyState* state, const EditResult& res);
};

class VeloKeyFactory final : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance* create(fcitx::AddonManager* manager) override {
        if (!manager || !manager->instance()) {
            return nullptr;
        }
        return new VeloKeyEngine(manager->instance());
    }
};

} // namespace velokey
