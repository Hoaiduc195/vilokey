#include "vn_engine.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace vnwin;

#define VNWIN_REQUIRE(expr)                                                  \
    do {                                                                     \
        if (!(expr)) {                                                       \
            std::cerr << "REQUIRE FAILED at " << __FILE__ << ":" << __LINE__ \
                      << ": " << #expr << "\n";                              \
            std::abort();                                                    \
        }                                                                    \
    } while (0)

namespace {

int g_checks = 0;
int g_failures = 0;

std::string simulate(VnEngine& engine, const std::string& keys) {
    engine.reset();
    std::u32string screen;
    for (char ch : keys) {
        if (ch == '\b') {
            engine.onBackspace();
            if (!screen.empty()) screen.pop_back();
            continue;
        }
        EditResult res = engine.processChar(ch);
        if (!res.handled) {
            screen.push_back(static_cast<char32_t>(static_cast<unsigned char>(ch)));
        } else {
            VNWIN_REQUIRE(res.delete_count <= screen.size());
            VNWIN_REQUIRE(screen.substr(screen.size() - res.delete_count) == res.deleted_text);
            screen.resize(screen.size() - res.delete_count);
            screen.append(utf8ToUtf32(res.commit_text));
        }
    }
    return utf32ToUtf8(screen);
}

void check(VnEngine& eng, const std::string& keys, const std::string& expected, const char* tag) {
    ++g_checks;
    std::string got = simulate(eng, keys);
    if (got != expected) {
        std::cerr << "FAIL [" << tag << "]: keys=\"" << keys
                  << "\" expected=\"" << expected << "\" got=\"" << got << "\"\n";
        ++g_failures;
    }
}

// ============================================================================
// ROUND 1: CamelCase / PascalCase / Brand Names & Complex Vietnamese Casing
// ============================================================================
void runRound1CasingAndIdentifiers() {
    VnEngine telex({InputMethod::Telex, true, true, true, true, true, false});

    // 1. ALL-CAPS Vietnamese headers & slogans
    check(telex,
          "COONGJ HOAF XAX HOOIJ CHUR NGHIAX VIEETJ NAM",
          "CỘNG HOÀ XÃ HỘI CHỦ NGHĨA VIỆT NAM",
          "r1-allcaps-1");
    check(telex,
          "DDOOCJ LAAPJ - TUWJ DO - HANHJ PHUCS",
          "ĐỘC LẬP - TỰ DO - HẠNH PHÚC",
          "r1-allcaps-2");
    check(telex,
          "TRUWOWNGF DDAIJ HOCJ BACHS KHOA",
          "TRƯỜNG ĐẠI HỌC BÁCH KHOA",
          "r1-allcaps-3");
    check(telex,
          "NGUOWIF VIEETJ DUNGF ARCH LINUX",
          "NGƯỜI VIỆT DÙNG ARCH LINUX",
          "r1-allcaps-4");
    check(telex, "KHUEECHS DDAIJ", "KHUẾCH ĐẠI", "r1-allcaps-5");
    check(telex, "THUOWR XUWAS", "THUỞ XỨA", "r1-allcaps-6");
    check(telex, "HOAWCJ LAF", "HOẶC LÀ", "r1-allcaps-7");
    check(telex, "TOANSZ", "TOAN", "r1-allcaps-clear-z");
    check(telex, "DDD AAA ASS WW", "DD AA AS W", "r1-allcaps-escapes");

    // 2. TitleCase & Fast-Shift ("DDi", "Ddi", "THuwowng")
    check(telex,
          "DDaf Nawxng, Haf Nooij, Huees, Saif Gofn, Haan Hanhj",
          "Đà Nẵng, Hà Nội, Huế, Sài Gòn, Hân Hạnh",
          "r1-titlecase");
    // Open 'â' with onset ("Hâ ") is invalid complete Vietnamese -> restores cleanly to "Haa "
    check(telex, "Haa ", "Haa ", "r1-invalid-open-circumflex-restore");
    check(telex, "Ddi Dduwowcj", "Đi Được", "r1-titlecase-Dd");
    check(telex, "THuwowng Mair", "THương Mải", "r1-double-shift-onset");

    // 3. CamelCase, PascalCase, and Tech Brand Identifiers (must NOT be mangled!)
    const std::vector<std::string> camel_and_brands = {
        "isA", "hasA", "noOp", "toS", "asI", "taA", "doIt", "goTo", "asIs",
        "useState", "useEffect", "useMemo", "useRef", "useCallback", "useContext",
        "isReady", "isValid", "isEmpty", "isActive", "isOnline", "hasNext", "hasRole",
        "toString", "valueOf", "parseInt", "parseFloat", "forEach", "indexOf",
        "setTimeout", "setInterval", "readFile", "writeFile", "querySelector",
        "getElementById", "addEventListener", "createWindow", "onKeyPress",
        "macOS", "iOS", "iPad", "iPhone", "eBay", "dBus", "xOrg", "vSync",
        "uBlock", "cMake", "WayBar", "HyprLand", "UniKey", "EVKey", "GitHub",
        "GitLab", "TypeScript", "JavaScript", "LibreOffice", "OpenAI", "DeepMind"
    };
    for (const auto& id : camel_and_brands) {
        check(telex, id, id, "r1-camelcase");
    }
}

} // namespace

int main() {
    runRound1CasingAndIdentifiers();

    if (g_failures > 0) {
        std::cerr << g_failures << " / " << g_checks << " checks FAILED in audit rounds!\n";
        return 1;
    }
    std::cout << "Audit rounds passed (" << g_checks << " checks)!\n";
    return 0;
}
