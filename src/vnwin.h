#pragma once

#include "vn_engine.h"

#include <fcitx-config/configuration.h>
#include <fcitx-config/enum.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-utils/i18n.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>

#include <string>
#include <vector>

namespace vnwin {

enum class OutputMode {
    Auto = 0,
    SurroundingText = 1,
    FakeBackspace = 2,
};

FCITX_CONFIG_ENUM_NAME_WITH_I18N(InputMethod, N_("Telex"), N_("VNI"));
FCITX_CONFIG_ENUM_NAME_WITH_I18N(OutputMode,
                                 N_("Auto (SurroundingText + Fallback)"),
                                 N_("SurroundingText"),
                                 N_("FakeBackspace"));

FCITX_CONFIGURATION(
    VnWinConfig,
    fcitx::OptionWithAnnotation<InputMethod, InputMethodI18NAnnotation> inputMethod{
        this, "InputMethod", _("Input Method"), InputMethod::Telex};
    fcitx::Option<bool> modernTone{
        this, "ModernTone", _("Modern Tone Placement (hoà, thuỷ)"), true};
    fcitx::Option<bool> spellCheck{
        this, "SpellCheck", _("Vietnamese Spell Check & Auto-Restore"), true};
    fcitx::OptionWithAnnotation<OutputMode, OutputModeI18NAnnotation> outputMode{
        this, "OutputMode", _("Output Mode (No Preedit)"), OutputMode::Auto};
    fcitx::Option<std::vector<std::string>> excludedApps{
        this,
        "ExcludedApps",
        _("Excluded Applications (bypass Vietnamese)"),
        {}};);

class VnWinState : public fcitx::InputContextProperty {
public:
    explicit VnWinState(const EngineConfig& cfg) : engine_(cfg) {}

    VnEngine& engine() { return engine_; }
    void setIgnoreSynthetic(bool v) { ignore_synthetic_ = v; }
    bool ignoreSynthetic() const { return ignore_synthetic_; }

private:
    VnEngine engine_;
    bool ignore_synthetic_ = false;
};

class VnWinEngine final : public fcitx::InputMethodEngineV2 {
public:
    explicit VnWinEngine(fcitx::Instance* instance);

    void activate(const fcitx::InputMethodEntry& entry,
                  fcitx::InputContextEvent& event) override;
    void deactivate(const fcitx::InputMethodEntry& entry,
                    fcitx::InputContextEvent& event) override;
    void keyEvent(const fcitx::InputMethodEntry& entry,
                  fcitx::KeyEvent& keyEvent) override;
    void reset(const fcitx::InputMethodEntry& entry,
               fcitx::InputContextEvent& event) override;

    const fcitx::Configuration* getConfig() const override { return &config_; }
    void setConfig(const fcitx::RawConfig& config) override;
    void reloadConfig() override;

private:
    fcitx::Instance* instance_;
    VnWinConfig config_;
    fcitx::FactoryFor<VnWinState> factory_;

    EngineConfig makeEngineConfig() const;
    bool isExcludedApp(fcitx::InputContext* ic) const;
    void applyEdit(fcitx::InputContext* ic, VnWinState* state, const EditResult& res);
};

class VnWinFactory final : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance* create(fcitx::AddonManager* manager) override {
        return new VnWinEngine(manager->instance());
    }
};

} // namespace vnwin
