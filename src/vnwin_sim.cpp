#include "vn_engine.h"

#include <iostream>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
    vnwin::EngineConfig cfg;
    std::string input;
    bool first_text = true;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--vni") {
            cfg.method = vnwin::InputMethod::Vni;
        } else if (arg == "--telex") {
            cfg.method = vnwin::InputMethod::Telex;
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
            auto me = vnwin::parseMacroDefinition(argv[++i]);
            if (!me.trigger.empty()) cfg.macros.push_back(std::move(me));
        } else if (arg == "--macro-file" && i + 1 < argc) {
            cfg.enable_macro = true;
            for (auto& me : vnwin::loadMacroFile(argv[++i])) {
                cfg.macros.push_back(std::move(me));
            }
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "Usage: vnwin-sim [--telex|--vni] [--classic] [--no-spellcheck] [--quick] "
                         "[--allow-zfwj] [--macro k=v] [--macro-file path] <keys...>\n";
            return 0;
        } else {
            if (!first_text) input.push_back(' ');
            input.append(arg);
            first_text = false;
        }
    }

    vnwin::VnEngine engine(cfg);
    std::u32string screen;
    for (char ch : input) {
        if (ch == '\b') {
            engine.onBackspace();
            if (!screen.empty()) screen.pop_back();
            continue;
        }
        vnwin::EditResult res = engine.processChar(ch);
        if (!res.handled) {
            screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
        } else {
            if (res.delete_count <= screen.size()) {
                screen.resize(screen.size() - res.delete_count);
            } else {
                screen.clear();
            }
            screen.append(vnwin::utf8ToUtf32(res.commit_text));
        }
    }

    std::cout << vnwin::utf32ToUtf8(screen) << "\n";
    return 0;
}
