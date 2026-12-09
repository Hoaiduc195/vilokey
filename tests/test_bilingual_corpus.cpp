#include "vn_engine.h"

#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#define VELOKEY_REQUIRE_EQ(actual, expected, label)                                                  \
    do {                                                                                           \
        const std::string _act = (actual);                                                         \
        const std::string _exp = (expected);                                                       \
        if (_act != _exp) {                                                                        \
            std::cerr << "[CORPUS MISMATCH] " << (label) << " (" << __FILE__ << ":" << __LINE__    \
                      << ")\n  actual:   " << _act << "\n  expected: " << _exp << "\n";            \
            std::abort();                                                                          \
        }                                                                                          \
    } while (0)

namespace {

using namespace velokey;

std::string typeParagraph(const EngineConfig& cfg, std::string_view keys) {
    VnEngine engine(cfg);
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
            if (res.delete_count <= screen.size()) {
                screen.resize(screen.size() - res.delete_count);
            } else {
                screen.clear();
            }
            screen.append(utf8ToUtf32(res.commit_text));
        }
    }
    return utf32ToUtf8(screen);
}

void testDomain1ArchLinuxGuide() {
    EngineConfig cfg;
    cfg.english_words = {"pacman", "wayland", "hyprland", "systemd"};

    const char* input =
        "Huwowngs daanx caif ddawtj booj gox Tieengs Vieetj treen Arch Linux:\n"
        "1. Chayj leenhj `sudo pacman -S --needed fcitx5 fcitx5-qt fcitx5-gtk` trong terminal.\n"
        "2. Kieerm tra file ~/.config/fcitx5/conf/velokey.conf vaf .bashrc hoawcj /etc/environment.\n"
        "3. Biến moois truwowngf $XDG_SESSION_TYPE treen wayland vaf hyprland hooj trowj mượt maf.\n"
        "4. Giair nens gois test.tar.gz vowis cowf --test-dir vaf xem taif lieeuj taij https://archlinux.org.";

    // Note: "Biến" above must be typed as pure ASCII Telex keystrokes "Bieens", "mượt" as "muwowtj"!
    const char* pure_ascii_input =
        "Huwowngs daanx caif ddawtj booj gox Tieengs Vieetj treen Arch Linux:\n"
        "1. Chayj leenhj `sudo pacman -S --needed fcitx5 fcitx5-qt fcitx5-gtk` trong terminal.\n"
        "2. Kieerm tra file ~/.config/fcitx5/conf/velokey.conf vaf .bashrc hoawcj /etc/environment.\n"
        "3. Bieens mooi truwowngf $XDG_SESSION_TYPE treen wayland vaf hyprland hoox trowj muwowtj maf.\n"
        "4. Giair nens gois test.tar.gz vowis cowf --test-dir vaf xem taif lieeuj taij https://archlinux.org.";
    (void)input;

    const char* expected =
        "Hướng dẫn cài đặt bộ gõ Tiếng Việt trên Arch Linux:\n"
        "1. Chạy lệnh `sudo pacman -S --needed fcitx5 fcitx5-qt fcitx5-gtk` trong terminal.\n"
        "2. Kiểm tra file ~/.config/fcitx5/conf/velokey.conf và .bashrc hoặc /etc/environment.\n"
        "3. Biến môi trường $XDG_SESSION_TYPE trên wayland và hyprland hỗ trợ mượt mà.\n"
        "4. Giải nén gói test.tar.gz với cờ --test-dir và xem tài liệu tại https://archlinux.org.";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, pure_ascii_input), expected, "Domain 1: Arch Linux Guide");
    std::cout << "  [OK] Domain 1: Arch Linux & Wayland installation tutorial\n";
}

void testDomain2AnnotatedPolyglotCode() {
    EngineConfig cfg;
    cfg.english_words = {"if", "hex"};

    const char* input =
        "// Kieerm tra giowis hanj booj nhows trong test.cpp vaf rust.rs\n"
        "auto has_max = std::max(min_var, max_var);\n"
        "if (this->has(key)) { car->move(dx, dy); }\n"
        "let my_row_car = crate::var::load(\"config.json\");\n"
        "// Max hex 0x500dd khoong bij bieens thanhf tieefn teej 500dd!\n"
        "std::string pat = \"\\w+\\s*\\r\\n\"; // Bieeur thuwcs chinhs quy";

    const char* expected =
        "// Kiểm tra giới hạn bộ nhớ trong test.cpp và rust.rs\n"
        "auto has_max = std::max(min_var, max_var);\n"
        "if (this->has(key)) { car->move(dx, dy); }\n"
        "let my_row_car = crate::var::load(\"config.json\");\n"
        "// Mã hex 0x500dd không bị biến thành tiền tệ 500đ!\n"
        "std::string pat = \"\\w+\\s*\\r\\n\"; // Biểu thức chính quy";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, input), expected, "Domain 2: Annotated Polyglot Code");
    std::cout << "  [OK] Domain 2: Annotated C++/Rust/Regex source code & snake_case identifiers\n";
}

void testDomain3VietnameseGeography63Provinces() {
    EngineConfig cfg;

    const char* input =
        "Hanhf trinhf xuyeen Vieetj: Haf Nooij -> DDaf Nawxng -> Thành phoos Hoof Chis Minh!\n"
        "Tuwf Pawks Bos (Cao Bawngf), Bawcs Kanj, Langj Sown, Quangr Ninh ddeens Thuwaf Thieen Huees,\n"
        "Quangr Ngaix, Kon Tum, Gia Lai (Koong Chro), DDawks Lawks, DDawk Noong, Laam DDoongf,\n"
        "Baf Riaj - Vuxng Tauf, Caafn Thow, Muix Caf Mau, quaafn ddaor Hoafng Sa vaf Truwowngf Sa.";

    // Pure ASCII Telex input (replace "Thành" with "Thanhf")
    const char* pure_ascii_input =
        "Hanhf trinhf xuyeen Vieetj: Haf Nooij -> DDaf Nawxng -> Thanhf phoos Hoof Chis Minh!\n"
        "Tuwf Pawks Bos (Cao Bawngf), Bawcs Kanj, Langj Sown, Quangr Ninh ddeens Thuwaf Thieen Huees,\n"
        "Quangr Ngaix, Kon Tum, Gia Lai (Koong Chro), DDawks Lawks, DDawk Noong, Laam DDoongf,\n"
        "Baf Riaj - Vuxng Tauf, Caafn Thow, Muix Caf Mau, quaafn ddaor Hoafng Sa vaf Truwowngf Sa.";
    (void)input;

    const char* expected =
        "Hành trình xuyên Việt: Hà Nội -> Đà Nẵng -> Thành phố Hồ Chí Minh!\n"
        "Từ Pắk Bó (Cao Bằng), Bắc Kạn, Lạng Sơn, Quảng Ninh đến Thừa Thiên Huế,\n"
        "Quảng Ngãi, Kon Tum, Gia Lai (Kông Chro), Đắk Lắk, Đăk Nông, Lâm Đồng,\n"
        "Bà Rịa - Vũng Tàu, Cần Thơ, Mũi Cà Mau, quần đảo Hoàng Sa và Trường Sa.";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, pure_ascii_input), expected, "Domain 3: Vietnamese Geography");
    std::cout << "  [OK] Domain 3: Vietnamese 63-province & Central Highlands geography\n";
}

void testDomain4EcommerceFinanceAndBilingualEnglish() {
    EngineConfig cfg;

    const char* input =
        "DDown hafng #2026: Phis giao hafng 15.000dd, giamr gias 500dd, toongr thanh toans 1.500.000dd.\n"
        "Lieen heej support@company.com hoawcj xem https://shop.example.com/order?id=42&user=admin.\n"
        "Heje thoongs server mows giups user kiemr tra task, work, book, pure, sure, zeros vaf cursor.";

    // Note: "Hệ" is "Heej", "kiểm" is "kieerm", "mới" is "mowis"! Let's type split/free-order Telex too ("tieseng", "thuese")!
    const char* pure_ascii_input =
        "DDown hafng #2026: Phis giao hafng 15.000dd, giamr gias 500dd, toongr thanh toans 1.500.000dd.\n"
        "Lieen heej support@company.com hoawcj xem https://shop.example.com/order?id=42&user=admin.\n"
        "Heej thoongs server mowis giups user kieerm tra task, work, book, pure, sure, zeros vaf cursor.\n"
        "Gox linh hoatj tieseng Vieetj vaf thuese GTGT vaaxn chuaarn xacs!";
    (void)input;

    const char* expected =
        "Đơn hàng #2026: Phí giao hàng 15.000đ, giảm giá 500đ, tổng thanh toán 1.500.000đ.\n"
        "Liên hệ support@company.com hoặc xem https://shop.example.com/order?id=42&user=admin.\n"
        "Hệ thống server mới giúp user kiểm tra task, work, book, pure, sure, zeros và cursor.\n"
        "Gõ linh hoạt tiếng Việt và thuế GTGT vẫn chuẩn xác!";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, pure_ascii_input), expected,
                     "Domain 4: E-commerce, currency & bilingual English");
    std::cout << "  [OK] Domain 4: E-commerce, currency (đ), emails, URLs & bilingual English\n";
}

void testDomain5LatexAndMarkdownTechnicalDocs() {
    EngineConfig cfg;

    const char* input =
        "Trong LaTeX, ta vieets \\textbf{DDinhj lys Pythagoras} vowis giaas trij trung binhf \\bar{x} "
        "vaf phaan soos \\frac{a}{b}.\n"
        "Ví duj khoois code:\n"
        "```cpp\n"
        "for (int row = 0; row < max_rows; ++row) { process(row); }\n"
        "```\n"
        "Sau khoois code, ta tieeps tucj gox Tieengs Vieetj binhf thuwowngf vowis CSS .row vaf .car!";

    // Pure ASCII Telex ("giá" -> "gias", "Ví" -> "Vis")
    const char* pure_ascii_input =
        "Trong LaTeX, ta vieets \\textbf{DDinhj lys Pythagoras} vowis gias trij trung binhf \\bar{x} "
        "vaf phaan soos \\frac{a}{b}.\n"
        "Vis duj khoois code:\n"
        "```cpp\n"
        "for (int row = 0; row < max_rows; ++row) { process(row); }\n"
        "```\n"
        "Sau khoois code, ta tieeps tucj gox Tieengs Vieetj binhf thuwowngf vowis CSS .row vaf .car!";
    (void)input;

    const char* expected =
        "Trong LaTeX, ta viết \\textbf{Định lý Pythagoras} với giá trị trung bình \\bar{x} "
        "và phân số \\frac{a}{b}.\n"
        "Ví dụ khối code:\n"
        "```cpp\n"
        "for (int row = 0; row < max_rows; ++row) { process(row); }\n"
        "```\n"
        "Sau khối code, ta tiếp tục gõ Tiếng Việt bình thường với CSS .row và .car!";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, pure_ascii_input), expected,
                     "Domain 5: LaTeX & Markdown fenced blocks");
    std::cout << "  [OK] Domain 5: LaTeX commands, CSS selectors & Markdown fenced code blocks\n";
}

void testDomain6CasualChatWithMacrosAndForeignOnsets() {
    EngineConfig cfg;
    cfg.allow_foreign_consonants = true;
    cfg.enable_macro = true;
    cfg.macros = {
        {"ko", "không"},
        {"dc", "được"},
        {"mn", "mọi người"},
        {"bt", "bình thường"},
        {"tphcm", "TP. Hồ Chí Minh"},
        {"hn", "Hà Nội"},
    };
    cfg.english_words = {"discord"};

    const char* input =
        "...ddi thooi mn! Cuoosi tuaafn vui zer nha, zaayj laf OK roofi!\n"
        "Ko sao ddaau, treen discord gox bt maf, bay tuwf tphcm -> hn vaaxn dc!";

    const char* expected =
        "...đi thôi mọi người! Cuối tuần vui zẻ nha, zậy là OK rồi!\n"
        "Không sao đâu, trên discord gõ bình thường mà, bay từ TP. Hồ Chí Minh -> Hà Nội vẫn được!";

    VELOKEY_REQUIRE_EQ(typeParagraph(cfg, input), expected,
                     "Domain 6: Casual Discord chat with Smart-Case macros & z/f/j/w");
    std::cout << "  [OK] Domain 6: Casual chat with Smart-Case macros, ellipsis & z/f/j/w onsets\n";
}

} // namespace

int main() {
    std::cout << "Running 6-domain bilingual real-world corpus suite...\n";
    testDomain1ArchLinuxGuide();
    testDomain2AnnotatedPolyglotCode();
    testDomain3VietnameseGeography63Provinces();
    testDomain4EcommerceFinanceAndBilingualEnglish();
    testDomain5LatexAndMarkdownTechnicalDocs();
    testDomain6CasualChatWithMacrosAndForeignOnsets();
    std::cout << "All 6 bilingual real-world corpus domains passed!\n";
    return 0;
}
