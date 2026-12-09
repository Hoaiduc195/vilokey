#include "velokey.h"

#include <fcitx-config/rawconfig.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx/action.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/instance.h>
#include <fcitx/statusarea.h>
#include <fcitx/surroundingtext.h>
#include <fcitx/userinterfacemanager.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>
#include <vector>

#define VELOKEY_REQUIRE(expr)                                                        \
    do {                                                                           \
        if (!(expr)) {                                                             \
            std::cerr << "REQUIRE FAILED at " << __FILE__ << ":" << __LINE__       \
                      << ": " << #expr << "\n";                                    \
            std::abort();                                                          \
        }                                                                          \
    } while (0)

namespace {

enum class MockAppKind {
    WaylandNativeEditor,   // Valid SurroundingText (GTK4 / Qt6 / Firefox)
    GpuTerminal,           // No SurroundingText (Kitty / Alacritty / WezTerm)
    ChromeOmnibox,         // Advertises SurroundingText + Url, ignores deleteSurroundingText!
    StaleElectronEditor,   // Advertises SurroundingText, but surroundingText() is stale!
    PasswordField,         // CapabilityFlag::Password
};

class MockAppInputContext final : public fcitx::InputContext {
public:
    MockAppInputContext(fcitx::InputContextManager& mgr,
                        const std::string& prog,
                        MockAppKind kind,
                        std::string frontend_name = "wayland")
        : fcitx::InputContext(mgr, prog),
          kind_(kind),
          frontend_name_(std::move(frontend_name)) {
        fcitx::CapabilityFlags flags;
        if (kind_ == MockAppKind::WaylandNativeEditor) {
            flags |= fcitx::CapabilityFlag::SurroundingText;
        } else if (kind_ == MockAppKind::ChromeOmnibox) {
            flags |= fcitx::CapabilityFlag::SurroundingText;
            flags |= fcitx::CapabilityFlag::Url;
        } else if (kind_ == MockAppKind::StaleElectronEditor) {
            flags |= fcitx::CapabilityFlag::SurroundingText;
        } else if (kind_ == MockAppKind::PasswordField) {
            flags |= fcitx::CapabilityFlag::Password;
        }
        setCapabilityFlags(flags);
        created();
        syncSurrounding();
    }

    ~MockAppInputContext() override { destroy(); }

    const char* frontend() const override { return frontend_name_.c_str(); }

    std::string textUtf8() const { return velokey::utf32ToUtf8(buffer_); }
    void clearBuffer() {
        buffer_.clear();
        delete_surrounding_calls_ = 0;
        fake_backspace_presses_ = 0;
        syncSurrounding();
    }

    // Simulate user clicking mouse to replace/move surrounding buffer WITHOUT calling engine.reset()
    void simulateUnannouncedMouseJump(const std::string& new_line_text) {
        buffer_ = velokey::utf8ToUtf32(new_line_text);
        syncSurrounding();
    }

    int deleteSurroundingCalls() const { return delete_surrounding_calls_; }
    int fakeBackspacePresses() const { return fake_backspace_presses_; }

    // Simulate user typing a hardware key into Fcitx5 -> VeloKeyEngine
    void sendKey(velokey::VeloKeyEngine& engine,
                 const fcitx::InputMethodEntry& entry,
                 fcitx::Key key,
                 bool is_release = false) {
        fcitx::KeyEvent ev(this, key, is_release);
        engine.keyEvent(entry, ev);
        if (!is_release && !ev.filtered()) {
            applyUnfilteredKey(key);
        }
    }

    void typeAscii(velokey::VeloKeyEngine& engine,
                   const fcitx::InputMethodEntry& entry,
                   const std::string& seq) {
        for (char ch : seq) {
            if (ch == '\b') {
                sendKey(engine, entry, fcitx::Key(FcitxKey_BackSpace, fcitx::KeyStates{}, 22), false);
                sendKey(engine, entry, fcitx::Key(FcitxKey_BackSpace, fcitx::KeyStates{}, 22), true);
            } else if (ch == '\n') {
                sendKey(engine, entry, fcitx::Key(FcitxKey_Return), false);
                sendKey(engine, entry, fcitx::Key(FcitxKey_Return), true);
            } else {
                auto sym = static_cast<fcitx::KeySym>(static_cast<unsigned char>(ch));
                sendKey(engine, entry, fcitx::Key(sym), false);
                sendKey(engine, entry, fcitx::Key(sym), true);
            }
        }
    }

protected:
    void commitStringImpl(const std::string& text) override {
        buffer_.append(velokey::utf8ToUtf32(text));
        syncSurrounding();
    }

    void deleteSurroundingTextImpl(int offset, unsigned int size) override {
        ++delete_surrounding_calls_;
        if (kind_ == MockAppKind::ChromeOmnibox || kind_ == MockAppKind::StaleElectronEditor) {
            // Simulate broken apps that ignore deleteSurroundingText!
            return;
        }
        VELOKEY_REQUIRE(offset < 0);
        size_t del = static_cast<size_t>(-offset);
        VELOKEY_REQUIRE(del == size && del <= buffer_.size());
        buffer_.resize(buffer_.size() - del);
        syncSurrounding();
    }

    void forwardKeyImpl(const fcitx::ForwardKeyEvent& key) override {
        if (key.isRelease()) return;
        if (key.rawKey().sym() == FcitxKey_BackSpace) {
            // Verify hardware XKB keycode 22 is attached so Wayland/XWayland/Terminals never drop it!
            VELOKEY_REQUIRE(key.rawKey().code() == 22);
            ++fake_backspace_presses_;
            if (!buffer_.empty()) {
                buffer_.pop_back();
            }
            syncSurrounding();
        }
    }

    void updatePreeditImpl() override {}

private:
    void applyUnfilteredKey(const fcitx::Key& key) {
        if (key.states().testAny(fcitx::KeyStates{fcitx::KeyState::Ctrl,
                                                  fcitx::KeyState::Alt,
                                                  fcitx::KeyState::Super})) {
            return;
        }
        fcitx::KeySym sym = key.sym();
        if (sym == FcitxKey_BackSpace) {
            if (!buffer_.empty()) buffer_.pop_back();
        } else if (sym == FcitxKey_Return) {
            buffer_.push_back(U'\n');
        } else if (sym >= 0x20 && sym <= 0x7E) {
            buffer_.push_back(static_cast<char32_t>(sym));
        } else if (sym >= FcitxKey_KP_Space && sym <= FcitxKey_KP_9) {
            uint32_t ucs = fcitx::Key::keySymToUnicode(sym);
            if (ucs >= 0x20 && ucs <= 0x7E) {
                buffer_.push_back(static_cast<char32_t>(ucs));
            }
        }
        syncSurrounding();
    }

    void syncSurrounding() {
        if (kind_ == MockAppKind::WaylandNativeEditor || kind_ == MockAppKind::ChromeOmnibox) {
            std::string u8 = velokey::utf32ToUtf8(buffer_);
            surroundingText().setText(u8, buffer_.size(), buffer_.size());
            updateSurroundingText();
        } else if (kind_ == MockAppKind::StaleElectronEditor) {
            // Intentionally lag behind / report stale content
            surroundingText().setText("stale_prefix", 5, 5);
            updateSurroundingText();
        }
    }

    MockAppKind kind_;
    std::string frontend_name_;
    std::u32string buffer_;
    int delete_surrounding_calls_ = 0;
    int fake_backspace_presses_ = 0;
};

} // namespace

int main() {
    // Isolate Fcitx5 StandardPath from the real user's ~/.config/fcitx5 so running ctest/makepkg
    // neither reads nor modifies the host user's live velokey.conf!
    const std::filesystem::path sandbox_root =
        std::filesystem::temp_directory_path() /
        ("fcitx5_velokey_it_" + std::to_string(static_cast<long>(::getpid())));
    std::error_code fs_ec;
    std::filesystem::remove_all(sandbox_root, fs_ec);
    std::filesystem::create_directories(sandbox_root / "fcitx5", fs_ec);
    ::setenv("XDG_CONFIG_HOME", sandbox_root.c_str(), 1);
    ::setenv("FCITX_CONFIG_HOME", (sandbox_root / "fcitx5").c_str(), 1);

    char arg0[] = "test_fcitx5_integration";
    char arg1[] = "--disable=all";
    char* argv[] = {arg0, arg1, nullptr};

    fcitx::Instance instance(2, argv);
    velokey::VeloKeyEngine engine(&instance);
    fcitx::InputMethodEntry entry("velokey", "VeloKey", "vi", "velokey");

    auto& ic_mgr = instance.inputContextManager();

    // 1. Native Wayland GTK4/Qt6/Firefox Editor (Verified SurroundingText path)
    {
        MockAppInputContext gtk_ic(ic_mgr, "firefox", MockAppKind::WaylandNativeEditor);
        fcitx::InputContextEvent act_ev(&gtk_ic, fcitx::EventType::InputContextInputMethodActivated);
        engine.activate(entry, act_ev);

        gtk_ic.typeAscii(engine, entry, "Chaof Arch Linux! Tieengs Vieetj muwowtj maf.");
        VELOKEY_REQUIRE(gtk_ic.textUtf8() == "Chào Arch Linux! Tiếng Việt mượt mà.");
        VELOKEY_REQUIRE(gtk_ic.deleteSurroundingCalls() > 0);
        VELOKEY_REQUIRE(gtk_ic.fakeBackspacePresses() == 0);

        // Return key flushes incomplete English word restore ("meet\n") atomically via SurroundingText
        gtk_ic.clearBuffer();
        gtk_ic.typeAscii(engine, entry, "meet\n");
        VELOKEY_REQUIRE(gtk_ic.textUtf8() == "meet\n");
    }

    // 2. GPU Terminal (Kitty / Alacritty / WezTerm: FakeBackspace with XKB keycode 22)
    {
        MockAppInputContext term_ic(ic_mgr, "kitty", MockAppKind::GpuTerminal);
        term_ic.typeAscii(engine, entry, "sudo pacman -S fcitx5 # gox tieengs Vieetj treen terminal");
        VELOKEY_REQUIRE(term_ic.textUtf8() == "sudo pacman -S fcitx5 # gõ tiếng Việt trên terminal");
        VELOKEY_REQUIRE(term_ic.deleteSurroundingCalls() == 0);
        VELOKEY_REQUIRE(term_ic.fakeBackspacePresses() > 0);
    }

    // 3. Google Chrome Omnibox (CapabilityFlag::Url -> must bypass broken SurroundingText!)
    {
        MockAppInputContext chrome_url_ic(ic_mgr, "google-chrome", MockAppKind::ChromeOmnibox);
        chrome_url_ic.typeAscii(engine, entry, "timf kieems treen Chrome");
        VELOKEY_REQUIRE(chrome_url_ic.textUtf8() == "tìm kiếm trên Chrome");
        VELOKEY_REQUIRE(chrome_url_ic.deleteSurroundingCalls() == 0);
        VELOKEY_REQUIRE(chrome_url_ic.fakeBackspacePresses() > 0);
    }

    // 4. Fast-typing Electron App (VS Code / Discord with stale SurroundingText -> auto fallback!)
    {
        MockAppInputContext electron_ic(ic_mgr, "discord", MockAppKind::StaleElectronEditor);
        electron_ic.typeAscii(engine, entry, "toasn hocj vaf code");
        VELOKEY_REQUIRE(electron_ic.textUtf8() == "toán học và code");
        VELOKEY_REQUIRE(electron_ic.deleteSurroundingCalls() == 0);
        VELOKEY_REQUIRE(electron_ic.fakeBackspacePresses() > 0);
    }

    // 5. Shift key press/release mid-word + Password field + Excluded App bypass
    {
        MockAppInputContext term_ic(ic_mgr, "alacritty", MockAppKind::GpuTerminal);
        term_ic.sendKey(engine, entry, fcitx::Key(FcitxKey_Shift_L), false);
        term_ic.sendKey(engine, entry, fcitx::Key(FcitxKey_D, fcitx::KeyStates{fcitx::KeyState::Shift}), false);
        term_ic.sendKey(engine, entry, fcitx::Key(FcitxKey_Shift_L), true);
        term_ic.typeAscii(engine, entry, "di hocj");
        VELOKEY_REQUIRE(term_ic.textUtf8() == "Đi học");

        // Password field must never transform
        MockAppInputContext pw_ic(ic_mgr, "firefox", MockAppKind::PasswordField);
        pw_ic.typeAscii(engine, entry, "tieengsVieetj123");
        VELOKEY_REQUIRE(pw_ic.textUtf8() == "tieengsVieetj123");

        // Excluded app ("cs2") must bypass Vietnamese
        fcitx::RawConfig cfg;
        cfg.setValueByPath("ExcludedApps/0", "cs2");
        engine.setConfig(cfg);

        MockAppInputContext game_ic(ic_mgr, "cs2_linux64", MockAppKind::GpuTerminal);
        game_ic.typeAscii(engine, entry, "wasd ddi");
        VELOKEY_REQUIRE(game_ic.textUtf8() == "wasd ddi");
    }

    // 6. Delayed FakeBackspace Commit Timer (BackspaceDelayMs = 8ms): both fast FIFO flush & async timer fire
    {
        fcitx::RawConfig cfg;
        cfg.setValueByPath("BackspaceDelayMs", "8");
        cfg.setValueByPath("InputMethod", "Telex");
        engine.setConfig(cfg);

        MockAppInputContext slow_wl_ic(ic_mgr, "electron", MockAppKind::GpuTerminal);
        // Fast burst (0ms between keys): pending commits must flush in strict FIFO order!
        slow_wl_ic.typeAscii(engine, entry, "tieengs ");
        VELOKEY_REQUIRE(slow_wl_ic.textUtf8() == "tiếng ");

        // Single delayed transformation ("dd") waiting for eventLoop timer to fire
        slow_wl_ic.clearBuffer();
        slow_wl_ic.typeAscii(engine, entry, "dd");
        auto quit_timer = instance.eventLoop().addTimeEvent(
            CLOCK_MONOTONIC,
            fcitx::now(CLOCK_MONOTONIC) + 25000ULL, // 25ms > 8ms
            0,
            [&instance](fcitx::EventSourceTime*, uint64_t) {
                instance.eventLoop().exit();
                return false;
            });
        instance.eventLoop().exec();
        VELOKEY_REQUIRE(slow_wl_ic.textUtf8() == "đ");
    }

    // 7. VNI Mode with Numpad keys (FcitxKey_KP_6, FcitxKey_KP_1)
    {
        fcitx::RawConfig cfg;
        cfg.setValueByPath("InputMethod", "VNI");
        cfg.setValueByPath("BackspaceDelayMs", "0");
        engine.setConfig(cfg);

        MockAppInputContext vni_ic(ic_mgr, "kate", MockAppKind::WaylandNativeEditor);
        vni_ic.typeAscii(engine, entry, "tie");
        vni_ic.sendKey(engine, entry, fcitx::Key(FcitxKey_KP_6), false);
        vni_ic.typeAscii(engine, entry, "ng");
        vni_ic.sendKey(engine, entry, fcitx::Key(FcitxKey_KP_1), false);
        VELOKEY_REQUIRE(vni_ic.textUtf8() == "tiếng");
    }

    // 8. Round 4: Unannounced Mouse-Click Cursor Jump Protection + Ctrl+C Reset + Multi-Window Isolation
    {
        fcitx::RawConfig cfg;
        cfg.setValueByPath("InputMethod", "Telex");
        engine.setConfig(cfg);

        MockAppInputContext editor_ic(ic_mgr, "kate", MockAppKind::WaylandNativeEditor);
        editor_ic.typeAscii(engine, entry, "toan");
        VELOKEY_REQUIRE(editor_ic.textUtf8() == "toan");

        // User clicks mouse onto another line ("hello ") without toolkit calling reset(), then types 's':
        // Must NOT delete 2 chars of "hello " into "hellán"! Must type literal "hello s"!
        editor_ic.simulateUnannouncedMouseJump("hello ");
        editor_ic.typeAscii(engine, entry, "s");
        VELOKEY_REQUIRE(editor_ic.textUtf8() == "hello s");

        // Multi-window isolation: typing simultaneously in Window A and Window B never mixes buffers
        MockAppInputContext win_a(ic_mgr, "firefox", MockAppKind::WaylandNativeEditor);
        MockAppInputContext win_b(ic_mgr, "kitty", MockAppKind::GpuTerminal);
        win_a.typeAscii(engine, entry, "tiee");
        win_b.typeAscii(engine, entry, "dd");
        win_a.typeAscii(engine, entry, "ngs");
        win_b.typeAscii(engine, entry, "i");
        VELOKEY_REQUIRE(win_a.textUtf8() == "tiếng");
        VELOKEY_REQUIRE(win_b.textUtf8() == "đi");

        // Ctrl+C mid-word resets buffer cleanly so subsequent 's' doesn't accent prior text
        fcitx::InputContextEvent reset_ev(&win_b, fcitx::EventType::InputContextReset);
        engine.reset(entry, reset_ev);
        win_b.clearBuffer();
        win_b.typeAscii(engine, entry, "toan");
        win_b.sendKey(engine, entry, fcitx::Key(FcitxKey_c, fcitx::KeyStates{fcitx::KeyState::Ctrl}), false);
        win_b.typeAscii(engine, entry, "s");
        VELOKEY_REQUIRE(win_b.textUtf8() == "toans");
    }

    // 9. Round 9: Shift+Escape Instant Word-Restore Hotkey ("rút" -> "rust", "bể" -> "beer")
    {
        MockAppInputContext editor_ic(ic_mgr, "code", MockAppKind::WaylandNativeEditor);
        editor_ic.typeAscii(engine, entry, "rust");
        VELOKEY_REQUIRE(editor_ic.textUtf8() == "rút");
        // Press Shift+Escape -> instantly reverts "rút" to "rust" and locks ASCII for remaining word
        fcitx::Key shift_esc(FcitxKey_Escape, fcitx::KeyStates{fcitx::KeyState::Shift});
        fcitx::KeyEvent rev_ev(&editor_ic, shift_esc, false);
        engine.keyEvent(entry, rev_ev);
        VELOKEY_REQUIRE(rev_ev.filtered());
        VELOKEY_REQUIRE(editor_ic.textUtf8() == "rust");

        // Pressing Shift+Escape when buffer is empty is NOT filtered (passes through to app)
        editor_ic.typeAscii(engine, entry, " ");
        fcitx::KeyEvent pass_ev(&editor_ic, shift_esc, false);
        engine.keyEvent(entry, pass_ev);
        VELOKEY_REQUIRE(!pass_ev.filtered());
    }

    // 10. Round 12: Steam Proton, Wine (.exe), Gamescope WASD Auto-Bypass & Wildcard ExcludedApps
    {
        // Default BypassWineAndGames == true protects WASD in Steam Proton & Wine games
        MockAppInputContext proton_ic(ic_mgr, "steam_app_730", MockAppKind::GpuTerminal);
        proton_ic.typeAscii(engine, entry, "wasd ddi");
        VELOKEY_REQUIRE(proton_ic.textUtf8() == "wasd ddi");

        MockAppInputContext wine_ic(ic_mgr, "eldenring.exe", MockAppKind::GpuTerminal);
        wine_ic.typeAscii(engine, entry, "wasd");
        VELOKEY_REQUIRE(wine_ic.textUtf8() == "wasd");

        // Wildcard pattern in ExcludedApps ("*remmina*")
        fcitx::RawConfig cfg;
        cfg.setValueByPath("ExcludedApps/0", "*remmina*");
        cfg.setValueByPath("BypassWineAndGames", "False");
        engine.setConfig(cfg);

        MockAppInputContext rdp_ic(ic_mgr, "org.remmina.Remmina", MockAppKind::WaylandNativeEditor);
        rdp_ic.typeAscii(engine, entry, "tieengs");
        VELOKEY_REQUIRE(rdp_ic.textUtf8() == "tieengs");

        // With BypassWineAndGames == False, Wine office apps ("WINWORD.EXE") CAN type Vietnamese!
        MockAppInputContext word_wine_ic(ic_mgr, "WINWORD.EXE", MockAppKind::WaylandNativeEditor);
        word_wine_ic.typeAscii(engine, entry, "tieengs Vieetj");
        VELOKEY_REQUIRE(word_wine_ic.textUtf8() == "tiếng Việt");
    }

    // 11. Round 27-28: DefaultEnglishApps, Per-Window VN/EN SubMode Toggle & Red/Blue Tray Icons
    {
        fcitx::RawConfig cfg;
        cfg.setValueByPath("DefaultEnglishApps/0", "kitty");
        cfg.setValueByPath("ToggleVnEnKeys/0", "Alt+v");
        cfg.setValueByPath("InputMethod", "Telex");
        engine.setConfig(cfg);

        // New kitty window starts automatically in EN sub-mode (blue EN icon)
        MockAppInputContext kitty_ic(ic_mgr, "kitty", MockAppKind::GpuTerminal);
        VELOKEY_REQUIRE(engine.subModeLabelImpl(entry, kitty_ic) == "EN");
        VELOKEY_REQUIRE(engine.subModeIconImpl(entry, kitty_ic) == "fcitx-velokey-en");
        kitty_ic.typeAscii(engine, entry, "tieengs ");
        VELOKEY_REQUIRE(kitty_ic.textUtf8() == "tieengs ");

        // Press Alt+v -> switches kitty window to VN sub-mode (red VN icon)!
        fcitx::Key alt_v(FcitxKey_v, fcitx::KeyStates{fcitx::KeyState::Alt});
        kitty_ic.sendKey(engine, entry, alt_v, false);
        VELOKEY_REQUIRE(engine.subModeLabelImpl(entry, kitty_ic) == "VN");
        VELOKEY_REQUIRE(engine.subModeIconImpl(entry, kitty_ic) == "fcitx-velokey");
        kitty_ic.typeAscii(engine, entry, "tieengs");
        VELOKEY_REQUIRE(kitty_ic.textUtf8() == "tieengs tiếng");
    }

    // 12. Round 29: System Tray StatusArea Quick-Toggle Menu Actions
    {
        MockAppInputContext app_ic(ic_mgr, "gedit", MockAppKind::WaylandNativeEditor);
        fcitx::InputContextEvent act_ev(&app_ic, fcitx::EventType::InputContextInputMethodActivated);
        engine.activate(entry, act_ev);

        auto actions = app_ic.statusArea().actions(fcitx::StatusGroup::InputMethod);
        VELOKEY_REQUIRE(!actions.empty());

        auto* ui = &instance.userInterfaceManager();
        auto* act_method = ui->lookupAction("velokey-toggle-method");
        auto* act_submode = ui->lookupAction("velokey-toggle-vn-en");
        VELOKEY_REQUIRE(act_method != nullptr && act_submode != nullptr);

        // Click tray action to switch Telex -> VNI
        act_method->activate(&app_ic);
        app_ic.typeAscii(engine, entry, "Vie6t5 ");
        VELOKEY_REQUIRE(app_ic.textUtf8() == "Việt ");

        // Click tray action to switch VNI -> Telex
        act_method->activate(&app_ic);
        app_ic.typeAscii(engine, entry, "Nam ");
        VELOKEY_REQUIRE(app_ic.textUtf8() == "Việt Nam ");

        // Click tray action to temporarily bypass to EN, then back to VN
        act_submode->activate(&app_ic);
        VELOKEY_REQUIRE(engine.subModeLabelImpl(entry, app_ic) == "EN");
        act_submode->activate(&app_ic);
        VELOKEY_REQUIRE(engine.subModeLabelImpl(entry, app_ic) == "VN");
    }

    // 13. Round 26 + 29: Disk Windows ukmacro.txt File Loading + Tray Macro Toggle
    {
        const std::string macro_path = (sandbox_root / "test_velokey_ukmacro.txt").string();
        {
            std::ofstream ofs(macro_path, std::ios::binary);
            ofs << "\xEF\xBB\xBF;DO NOT DELETE THIS LINE***fv=1***\r\n"
                << "archvn:Arch Linux Tiếng Việt\r\n";
        }
        fcitx::RawConfig cfg;
        cfg.setValueByPath("MacroFilePath", macro_path);
        cfg.setValueByPath("EnableMacro", "False");
        engine.setConfig(cfg);

        MockAppInputContext doc_ic(ic_mgr, "libreoffice", MockAppKind::WaylandNativeEditor);
        // EnableMacro is False initially -> toggle it ON via tray menu action!
        auto* act_macro = instance.userInterfaceManager().lookupAction("velokey-toggle-macro");
        VELOKEY_REQUIRE(act_macro != nullptr);
        act_macro->activate(&doc_ic);

        doc_ic.typeAscii(engine, entry, "archvn ");
        VELOKEY_REQUIRE(doc_ic.textUtf8() == "Arch Linux Tiếng Việt ");
        act_macro->activate(&doc_ic); // turn back off
    }

    // 14. Round 34-35: JetBrains JBR IDE Auto-FakeBackspace Quirk & OutputMode::SurroundingText Bounds Fallback
    {
        fcitx::RawConfig cfg;
        cfg.setValueByPath("OutputMode", "Auto");
        cfg.setValueByPath("InputMethod", "Telex");
        engine.setConfig(cfg);

        MockAppInputContext clion_ic(ic_mgr, "jetbrains-clion", MockAppKind::WaylandNativeEditor);
        clion_ic.typeAscii(engine, entry, "// Chus thichs tieengs Vieetj trong CLion");
        VELOKEY_REQUIRE(clion_ic.textUtf8() == "// Chú thích tiếng Việt trong CLion");
        VELOKEY_REQUIRE(clion_ic.deleteSurroundingCalls() == 0);
        VELOKEY_REQUIRE(clion_ic.fakeBackspacePresses() > 0);

        // Even if user forces OutputMode=SurroundingText, Chrome Omnibox (Url flag) safely falls back to FakeBackspace!
        cfg.setValueByPath("OutputMode", "SurroundingText");
        engine.setConfig(cfg);
        MockAppInputContext omni_ic(ic_mgr, "chromium", MockAppKind::ChromeOmnibox);
        omni_ic.typeAscii(engine, entry, "tieengs Vieetj");
        VELOKEY_REQUIRE(omni_ic.textUtf8() == "tiếng Việt");
        VELOKEY_REQUIRE(omni_ic.deleteSurroundingCalls() == 0);

        cfg.setValueByPath("OutputMode", "Auto");
        engine.setConfig(cfg);
    }

    // 15. Round 42-44: Live Bilingual Code Context (snake_case, SCREAMING_SNAKE_CASE, Return after URL)
    {
        MockAppInputContext term_ic(ic_mgr, "alacritty", MockAppKind::GpuTerminal);
        term_ic.typeAscii(
            engine,
            entry,
            "// Xem https://archlinux.org\n"
            "auto has_max = std::max(min_var, MAX_VAR); // Kieerm tra bieens\n");
        VELOKEY_REQUIRE(
            term_ic.textUtf8() ==
            "// Xem https://archlinux.org\n"
            "auto has_max = std::max(min_var, MAX_VAR); // Kiểm tra biến\n");

        MockAppInputContext kate_ic(ic_mgr, "kate", MockAppKind::WaylandNativeEditor);
        kate_ic.typeAscii(
            engine,
            entry,
            "let my_row_car = crate::var::load(\"test.cpp\"); // Chuaarn xacs!");
        VELOKEY_REQUIRE(
            kate_ic.textUtf8() ==
            "let my_row_car = crate::var::load(\"test.cpp\"); // Chuẩn xác!");
    }

    std::filesystem::remove_all(sandbox_root, fs_ec);
    std::cout << "All 15 live Fcitx5 runtime integration scenarios passed!\n";
    return 0;
}
