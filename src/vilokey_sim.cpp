#include "vn_engine.h"

#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
    vilokey::EngineConfig cfg;
    std::string input;
    bool first_text = true;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--vni") {
            cfg.method = vilokey::InputMethod::Vni;
        } else if (arg == "--telex") {
            cfg.method = vilokey::InputMethod::Telex;
        } else if (arg == "--classic") {
            cfg.modern_tone = false;
        } else if (arg == "--no-spellcheck") {
            cfg.spell_check = false;
            cfg.auto_restore = false;
        } else if (arg == "--quick") {
            cfg.quick_telex = true;
            cfg.quick_start_consonant = true;
            cfg.quick_end_consonant = true;
        } else if (arg == "--allow-zfwj") {
            cfg.allow_foreign_consonants = true;
        } else if (arg == "--macro" && i + 1 < argc) {
            cfg.enable_macro = true;
            auto me = vilokey::parseMacroDefinition(argv[++i]);
            if (!me.trigger.empty()) cfg.macros.push_back(std::move(me));
        } else if (arg == "--macro-file" && i + 1 < argc) {
            cfg.enable_macro = true;
            for (auto& me : vilokey::loadMacroFile(argv[++i])) {
                cfg.macros.push_back(std::move(me));
            }
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: vilokey-sim [--telex|--vni] [--classic] [--no-spellcheck] [--quick] "
                         "[--allow-zfwj] [--macro k=v] [--macro-file path] [keys...]\n";
            return 0;
        } else {
            if (!first_text) input.push_back(' ');
            input.append(arg);
            first_text = false;
        }
    }

    if (first_text) {
        input.assign(std::istreambuf_iterator<char>(std::cin),
                     std::istreambuf_iterator<char>());
        if (!input.empty() && input.back() == '\n') {
            input.pop_back();
        }
    }

    vilokey::VnEngine engine(cfg);
    std::u32string screen;
    for (char32_t cp : vilokey::utf8ToUtf32(input)) {
        if (cp == U'\b') {
            engine.onBackspace();
            if (!screen.empty()) screen.pop_back();
            continue;
        }
        if (cp > 0x7F) {
            engine.reset();
            screen.push_back(cp);
            continue;
        }
        vilokey::EditResult res = engine.processChar(static_cast<char>(cp));
        if (!res.handled) {
            screen.push_back(cp);
        } else {
            if (res.delete_count <= screen.size()) {
                screen.resize(screen.size() - res.delete_count);
            } else {
                screen.clear();
            }
            screen.append(vilokey::utf8ToUtf32(res.commit_text));
        }
    }

    std::cout << vilokey::utf32ToUtf8(screen) << "\n";
    return 0;
}
