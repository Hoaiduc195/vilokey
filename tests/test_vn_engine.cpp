#include "vn_engine.h"

#include <cassert>
#include <iostream>
#include <string>

using namespace vnwin;

static std::string simulateTyping(VnEngine& engine, const std::string& keys) {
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
            screen.push_back(static_cast<char32_t>(ch));
        } else {
            assert(res.delete_count <= screen.size());
            screen.resize(screen.size() - res.delete_count);
            std::u32string ins = utf8ToUtf32(res.commit_text);
            screen.append(ins);
        }
    }
    return utf32ToUtf8(screen);
}

static void check(VnEngine& eng, const std::string& keys, const std::string& expected) {
    std::string got = simulateTyping(eng, keys);
    if (got != expected) {
        std::cerr << "FAIL: keys=\"" << keys << "\" expected=\"" << expected
                  << "\" got=\"" << got << "\"\n";
        assert(false);
    }
}

int main() {
    VnEngine telex({InputMethod::Telex, true, true});

    // Basic Telex vowels & đ
    check(telex, "tieengs Vieetj", "tiếng Việt");
    check(telex, "ddi hocj", "đi học");
    check(telex, "DDi", "Đi");
    check(telex, "thuowng", "thương");
    check(telex, "truwowngf", "trường");
    check(telex, "nghieeng", "nghiêng");
    check(telex, "nguyeexn", "nguyễn");
    check(telex, "quas", "quá");
    check(telex, "quys", "quý");
    check(telex, "gias", "giá");
    check(telex, "gif", "gì");
    check(telex, "giff", "gif"); // double f undoes tone
    check(telex, "tuw", "tư");
    check(telex, "wa", "ưa");
    check(telex, "mawts", "mắt");

    // Free tone placement
    check(telex, "toasn", "toán");
    check(telex, "toans", "toán");
    check(telex, "hoangf", "hoàng");

    // Modern vs Classic tone
    check(telex, "hoaf", "hoà");
    check(telex, "thuyr", "thuỷ");

    VnEngine classic({InputMethod::Telex, false, true});
    check(classic, "hoaf", "hòa");
    check(classic, "thuyr", "thủy");

    // Undo / double key
    check(telex, "ddd", "dd");
    check(telex, "aaa", "aa");
    check(telex, "ass", "as");
    check(telex, "aww", "aw");
    check(telex, "toansz", "toan");

    // Backspace mid-word
    check(telex, "tieengs\b\bng", "tiếng");
    check(telex, "tieeng\bg", "tiêng");

    // English words should NOT be mangled when spell_check = true
    check(telex, "windows", "windows");
    check(telex, "software", "software");
    check(telex, "browser", "browser");
    check(telex, "class", "class");
    check(telex, "test", "tét");
    check(telex, "testing", "testing");

    // VNI tests
    VnEngine vni({InputMethod::Vni, true, true});
    check(vni, "tie6ng1 Vie6t5", "tiếng Việt");
    check(vni, "d9i hoc5", "đi học");
    check(vni, "thu7o7ng", "thương");
    check(vni, "ma8t1", "mắt");
    check(vni, "d99", "d9");

    std::cout << "All Vietnamese engine tests passed!\n";
    return 0;
}
