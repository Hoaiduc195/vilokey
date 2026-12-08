#include "vnwin.h"

#include <fcitx-utils/keysym.h>
#include <fcitx-utils/standardpath.h>
#include <fcitx/inputcontext.h>

#include <algorithm>
#include <cctype>

namespace vnwin {

namespace {

std::string toLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

} // namespace

VnWinEngine::VnWinEngine(fcitx::Instance* instance)
    : instance_(instance),
      factory_([this](fcitx::InputContext&) {
          return new VnWinState(makeEngineConfig());
      }) {
    reloadConfig();
    instance_->inputContextManager().registerProperty("vnwinState", &factory_);
}

EngineConfig VnWinEngine::makeEngineConfig() const {
    EngineConfig cfg;
    cfg.method = *config_.inputMethod;
    cfg.modern_tone = *config_.modernTone;
    cfg.spell_check = *config_.spellCheck;
    return cfg;
}

void VnWinEngine::reloadConfig() {
    fcitx::readAsIni(config_, "conf/vnwin.conf");
}

void VnWinEngine::setConfig(const fcitx::RawConfig& config) {
    config_.load(config, true);
    fcitx::safeSaveAsIni(config_, "conf/vnwin.conf");
    EngineConfig cfg = makeEngineConfig();
    instance_->inputContextManager().foreach([&cfg, this](fcitx::InputContext* ic) {
        if (auto* st = ic->propertyFor(&factory_)) {
            st->engine().setConfig(cfg);
        }
        return true;
    });
}

bool VnWinEngine::isExcludedApp(fcitx::InputContext* ic) const {
    if (!ic) return false;
    std::string prog = toLowerAscii(ic->program());
    if (prog.empty()) return false;
    for (const auto& ex : *config_.excludedApps) {
        if (ex.empty()) continue;
        if (prog.find(toLowerAscii(ex)) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void VnWinEngine::activate(const fcitx::InputMethodEntry&,
                           fcitx::InputContextEvent& event) {
    if (auto* st = event.inputContext()->propertyFor(&factory_)) {
        st->engine().setConfig(makeEngineConfig());
        st->engine().reset();
    }
}

void VnWinEngine::deactivate(const fcitx::InputMethodEntry&,
                             fcitx::InputContextEvent& event) {
    if (auto* st = event.inputContext()->propertyFor(&factory_)) {
        st->engine().reset();
    }
}

void VnWinEngine::reset(const fcitx::InputMethodEntry&,
                        fcitx::InputContextEvent& event) {
    if (auto* st = event.inputContext()->propertyFor(&factory_)) {
        st->engine().reset();
    }
}

void VnWinEngine::applyEdit(fcitx::InputContext* ic,
                            VnWinState* state,
                            const EditResult& res) {
    if (!res.handled) return;

    bool use_surrounding = false;
    if (*config_.outputMode == OutputMode::SurroundingText) {
        use_surrounding = true;
    } else if (*config_.outputMode == OutputMode::Auto) {
        use_surrounding = ic->capabilityFlags().test(fcitx::CapabilityFlag::SurroundingText);
    }

    if (res.delete_count > 0) {
        if (use_surrounding) {
            ic->deleteSurroundingText(-static_cast<int>(res.delete_count),
                                      static_cast<unsigned int>(res.delete_count));
        } else {
            state->setIgnoreSynthetic(true);
            for (size_t i = 0; i < res.delete_count; ++i) {
                ic->forwardKey(fcitx::Key(FcitxKey_BackSpace), false);
                ic->forwardKey(fcitx::Key(FcitxKey_BackSpace), true);
            }
            state->setIgnoreSynthetic(false);
        }
    }

    if (!res.commit_text.empty()) {
        ic->commitString(res.commit_text);
    }
}

void VnWinEngine::keyEvent(const fcitx::InputMethodEntry&,
                           fcitx::KeyEvent& keyEvent) {
    if (keyEvent.isRelease()) return;

    fcitx::InputContext* ic = keyEvent.inputContext();
    auto* state = ic->propertyFor(&factory_);
    if (!state) return;

    if (state->ignoreSynthetic()) return;

    if (isExcludedApp(ic)) {
        state->engine().reset();
        return;
    }

    const fcitx::Key& key = keyEvent.key();

    // Ignore shortcuts (Ctrl, Alt, Super) and reset current word buffer
    if (key.states().testAny(fcitx::KeyStates{fcitx::KeyState::Ctrl,
                                              fcitx::KeyState::Alt,
                                              fcitx::KeyState::Super})) {
        state->engine().reset();
        return;
    }

    fcitx::KeySym sym = key.sym();

    if (sym == FcitxKey_BackSpace) {
        state->engine().onBackspace();
        return;
    }

    // Navigation / commit-breaking keys reset word buffer
    if (sym == FcitxKey_Return || sym == FcitxKey_KP_Enter ||
        sym == FcitxKey_Tab || sym == FcitxKey_Escape ||
        sym == FcitxKey_Left || sym == FcitxKey_Right ||
        sym == FcitxKey_Up || sym == FcitxKey_Down ||
        sym == FcitxKey_Home || sym == FcitxKey_End ||
        sym == FcitxKey_Page_Up || sym == FcitxKey_Page_Down ||
        sym == FcitxKey_Delete) {
        state->engine().reset();
        return;
    }

    // Only process printable ASCII characters (0x20..0x7E)
    if (sym < 0x20 || sym > 0x7E) {
        return;
    }

    char ch = static_cast<char>(sym);
    EditResult res = state->engine().processChar(ch);
    if (res.handled) {
        keyEvent.filterAndAccept();
        applyEdit(ic, state, res);
    }
}

} // namespace vnwin

FCITX_ADDON_FACTORY(vnwin::VnWinFactory)
