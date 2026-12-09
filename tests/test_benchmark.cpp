#include "vn_engine.h"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

using namespace vilokey;

int main() {
    VnEngine engine({InputMethod::Telex, true, true, true, true, true, false});

    // Realistic 200-character mixed Vietnamese + English + Linux CLI paragraph
    const std::string paragraph =
        "Chaof muwngf banj ddeens vowis Arch Linux! Booj gox tieengs Vieetj fcitx5-vilokey "
        "hoatj ddoongj muwowtj maf treen Hyprland, Wayland, Chrome, VS Code, kitty vaf "
        "/etc/pacman.conf maays tram nghinf phims mooxis giaay. ";

    constexpr int kIterations = 5000; // 5000 * ~213 chars = > 1,065,000 keystrokes
    size_t total_keys = 0;
    size_t handled_edits = 0;

    auto t0 = std::chrono::steady_clock::now();
    for (int iter = 0; iter < kIterations; ++iter) {
        engine.reset();
        for (char ch : paragraph) {
            EditResult res = engine.processChar(ch);
            if (res.handled) {
                ++handled_edits;
            }
            ++total_keys;
        }
    }
    auto t1 = std::chrono::steady_clock::now();

    double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double ns_per_key = (elapsed_ms * 1e6) / static_cast<double>(total_keys);
    double mkeys_per_sec = (static_cast<double>(total_keys) / (elapsed_ms / 1000.0)) / 1e6;

    std::cout << std::fixed << std::setprecision(2)
              << "Benchmark: " << total_keys << " keystrokes in " << elapsed_ms << " ms ("
              << ns_per_key << " ns/key, " << mkeys_per_sec << " M keys/sec, "
              << handled_edits << " inline edits)\n";

    // Guard against accidental O(N^2) performance regressions (< 50,000 ns = 50 us per key even under ASan/CI load)
    if (ns_per_key > 50000.0 || handled_edits == 0) {
        std::cerr << "Performance regression detected: " << ns_per_key << " ns/key\n";
        return 1;
    }
    return 0;
}
