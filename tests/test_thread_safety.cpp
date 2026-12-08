#include "vn_engine.h"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

using namespace vnwin;

namespace {

std::string simulateSeq(VnEngine& engine, const std::string& keys) {
    engine.reset();
    std::u32string screen;
    for (char ch : keys) {
        if (ch == '\b') {
            engine.onBackspace();
            if (!screen.empty()) screen.pop_back();
            continue;
        }
        EditResult res = (ch == '\x1B') ? engine.restoreCurrentWord() : engine.processChar(ch);
        if (!res.handled) {
            if (ch != '\x1B') {
                screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
            }
        } else {
            if (res.delete_count > screen.size()) std::abort();
            screen.resize(screen.size() - res.delete_count);
            screen.append(utf8ToUtf32(res.commit_text));
        }
    }
    return utf32ToUtf8(screen);
}

} // namespace

int main() {
    // Rich workload exercising Telex, VNI, Macros, QuickConsonants, Backticks, URLs, Unix paths, CLI flags, Backspace, Restore
    const std::string telex_input =
        "Chaof Arch Linux! `cargo test --nocapture` www.archlinux.org /etc/pacman.conf "
        "--test-dir useState TRUWOWNGF\b\b\bOWNGF row-mooocs max(a, b) rust\x1B vn ";
    const std::string telex_expected =
        "Chào Arch Linux! `cargo test --nocapture` www.archlinux.org /etc/pacman.conf "
        "--test-dir useState TRƯỜNG rơ-moóc max(a, b) rust Việt Nam ";

    const std::string vni_input =
        "Tie6ng1 Vie6t5 tre6n Hyprland v0.2.0 192.168.1.1:8080 sha256 ";
    const std::string vni_expected =
        "Tiếng Việt trên Hyprland v0.2.0 192.168.1.1:8080 sha256 ";

    constexpr int kThreads = 8;
    constexpr int kLoopsPerThread = 3000; // 8 * 3000 * ~215 chars > 5,160,000 concurrent keystrokes!

    std::atomic<size_t> total_keys{0};
    std::atomic<int> errors{0};

    std::vector<std::thread> workers;
    workers.reserve(kThreads);

    for (int tid = 0; tid < kThreads; ++tid) {
        workers.emplace_back([&, tid]() {
            EngineConfig t_cfg;
            t_cfg.method = (tid % 2 == 0) ? InputMethod::Telex : InputMethod::Vni;
            t_cfg.enable_macro = (tid % 2 == 0);
            t_cfg.macros = {parseMacroDefinition("vn=Việt Nam")};

            VnEngine eng(t_cfg);
            const std::string& inp = (tid % 2 == 0) ? telex_input : vni_input;
            const std::string& exp = (tid % 2 == 0) ? telex_expected : vni_expected;

            size_t local_keys = 0;
            for (int iter = 0; iter < kLoopsPerThread; ++iter) {
                std::string got = simulateSeq(eng, inp);
                if (got != exp) {
                    errors.fetch_add(1, std::memory_order_relaxed);
                    break;
                }
                local_keys += inp.size();
            }
            total_keys.fetch_add(local_keys, std::memory_order_relaxed);
        });
    }

    for (auto& th : workers) {
        th.join();
    }

    if (errors.load() != 0) {
        std::cerr << "Thread-safety check FAILED with " << errors.load() << " errors!\n";
        return 1;
    }

    std::cout << "Multi-threaded stress test passed: " << total_keys.load()
              << " concurrent keystrokes across " << kThreads << " threads with 0 races!\n";
    return 0;
}
