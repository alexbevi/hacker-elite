// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "ui/login_exit.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
template<class F> void rejects(F action, std::string_view expected) {
    try { action(); } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) != std::string_view::npos) return;
        throw std::runtime_error(std::string("Expected '") + std::string(expected) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected action failure");
}
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer)); return rgba;
}
bool same(SDL_Surface &a, SDL_Surface &b) {
    for (int y = 0; y < a.h; ++y)
        if (std::memcmp(static_cast<const char *>(a.pixels) + y * a.pitch,
                        static_cast<const char *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto defaults = ContentSet::load({base}, &data);
    const CatalogLogin scene(data, defaults.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, defaults.catalogs(), "en", scene); auto &buttons = controls.buttons;
    {
        LoginExit exit(defaults, "en", buttons, controls.messages);
        require(exit.provider() == "org.hackerelite.base:login.exit", "Default Exit bypassed provider lookup");
        buttons.pointer(PointerAction::Up, 976, 568);
        require(exit.closeRequested() && !controls.messages.visible(), "Native icon release failed to request immediate close");
        rejects([&] { buttons.activate("exitgame_text"); }, "already been requested");
        exit.cancel(); buttons.activate("exitgame"); require(!exit.closeRequested(), "Cancelled adapter accepted Exit");
    }
    buttons.activate("exitgame"); require(!controls.messages.visible(), "Dead control callback accessed its old owner");
    {
        LoginExit exit(defaults, "en", buttons, controls.messages);
        buttons.pointer(PointerAction::Up, 940, 567); require(exit.closeRequested(), "Native label release did not share Exit");
    }
    const auto silent = ContentSet::load({base, root / "silent"}, &data);
    auto old = std::make_unique<LoginExit>(silent, "en", buttons, controls.messages);
    buttons.activate("exitgame"); require(!old->closeRequested(), "Custom suppression fell back to default Exit");
    const auto module = ContentSet::load({base, root / "module"}, &data);
    rejects([&] { LoginExit bad(module, "en", buttons, controls.messages); }, "exported invocation");
    buttons.activate("exitgame_text"); require(!old->closeRequested(), "Failed activation replaced existing callbacks");
    LoginExit current(defaults, "en", buttons, controls.messages); old.reset();
    buttons.activate("exitgame"); require(current.closeRequested(), "Stale teardown removed replacement callbacks"); current.cancel();
    for (const auto &[directory, diagnostic] : std::vector<std::pair<std::string, std::string>>{
        {"after-close", "after request"}, {"duplicate", "at most one"}, {"loop", "instruction"},
        {"foreign", "undeclared catalog namespace"}, {"missing", "missing"}, {"after-message", "after message"}}) {
        const auto content = ContentSet::load({base, root / directory}, &data);
        LoginExit exit(content, "en", buttons, controls.messages);
        buttons.activate("exitgame");
        require(exit.failed() && exit.lastError().find(diagnostic) != std::string::npos && !exit.closeRequested(), "Failed script published a close or lost its diagnostic");
        require(controls.messages.visible() && buttons.get("msgbox_title")->caption == "Action failed", "Failed script did not replace its staged effect with engine feedback");
        controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
        require(controls.messages.text() == defaults.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body").message.text, "Action failure used the custom message/diagnostic as UI text");
        controls.messages.close(); buttons.activate("exitgame");
        require(!exit.closeRequested() && !controls.messages.visible(), "Failed context ran again or fell back");
    }
    const auto wrong = ContentSet::load({base, root / "wrong"}, &data);
    rejects([&] { LoginExit bad(wrong, "en", buttons, controls.messages); }, "login-exit-v1");
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { LoginExit bad(defaults, "en", buttons, controls.messages, cancelled); }, "cancelled");
    cancelled = std::make_shared<std::atomic_bool>(false);
    {
        LoginExit exit(defaults, "en", buttons, controls.messages, cancelled); cancelled->store(true);
        buttons.activate("exitgame"); require(!exit.closeRequested() && !exit.failed() && !controls.messages.visible(), "Cancellation published a close/error");
    }
    const auto custom = ContentSet::load({base, root / "message"}, &data);
    std::filesystem::remove_all(root / "message/scripts");
    LoginExit exit(custom, "en", buttons, controls.messages);
    require(exit.provider() == "org.example.exit:custom.exit", "Replacement Exit was not selected");
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite Exit contract", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    CatalogLoginPreview view(*renderer, assets, scene); MessageBoxView messages(*renderer, assets.fonts, assets.theme);
    view.draw(&buttons); auto before = frame(*renderer);
    SDL_Event release{}; release.type = SDL_EVENT_MOUSE_BUTTON_UP; release.button.button = SDL_BUTTON_LEFT;
    release.button.windowID = SDL_GetWindowID(window.get()); release.button.x = 976; release.button.y = 568;
    check(SDL_PushEvent(&release)); bool delivered = false;
    while (SDL_PollEvent(&release)) if (release.type == SDL_EVENT_MOUSE_BUTTON_UP) { buttons.event(*renderer, release); delivered = true; }
    require(delivered && controls.messages.visible() && !exit.closeRequested(), "Custom Exit did not replace close with a message");
    controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    require(controls.messages.text() == "A\u0301V", "Custom message bypassed its scoped catalog");
    view.draw(&buttons); messages.draw(controls.messages); auto after = frame(*renderer);
    require(!same(*before, *after), "Custom Exit text did not reach the window");
    buttons.activate("msgbox_close"); require(!controls.messages.visible(), "Custom message did not dismiss");
    buttons.activate("exitgame_text"); require(exit.closeRequested(), "Retained custom Lua state did not close on the later action");
    exit.cancel();
    const auto failure = ContentSet::load({base, root / "after-close"}, &data);
    LoginExit failed(failure, "en", buttons, controls.messages); buttons.activate("exitgame");
    require(failed.failed() && !failed.closeRequested() && controls.messages.visible(), "Action error escaped the live screen");
    controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    view.draw(&buttons); messages.draw(controls.messages); auto feedback = frame(*renderer);
    require(!same(*before, *feedback), "Action error feedback did not reach the window");
    buttons.activate("msgbox_close"); view.draw(&buttons); auto resumed = frame(*renderer);
    require(same(*before, *resumed), "Login did not remain usable after dismissing the action error");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Selected Exit, staged effects, scoped strings, weak callbacks and cancellation passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login Exit: " << error.what() << '\n'; return 1; }
}
