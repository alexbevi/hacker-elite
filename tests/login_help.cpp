// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_help.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation, std::string_view expected) {
    try { operation(); }
    catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) != std::string_view::npos) return;
        throw std::runtime_error("Expected '" + std::string(expected) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected failure: " + std::string(expected));
}
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer));
    return rgba;
}
bool same(SDL_Surface &a, SDL_Surface &b) {
    if (a.w != b.w || a.h != b.h) return false;
    for (int y = 0; y < a.h; ++y)
        if (std::memcmp(static_cast<const std::uint8_t *>(a.pixels) + y * a.pitch,
                        static_cast<const std::uint8_t *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
void run(const std::filesystem::path &root, const std::filesystem::path &icu, const std::filesystem::path &base,
         const std::filesystem::path &fallback) {
    const IcuData data(icu);
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto content = ContentSet::load({base}, &data);
    LoginHelp help(data, content, "en", assets.fonts, 0);
    require(help.provider() == "org.hackerelite.base:login.help" && help.text().empty() && help.active(), "Default Lua help was not selected/started");
    const SdlLifetime sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite help contract", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    CatalogLoginPreview live(*renderer, assets, help.scene());
    live.draw(); auto blank = frame(*renderer);
    help.update(50); live.draw(); auto before = frame(*renderer);
    require(same(*blank, *before), "A character appeared before its native boundary");
    help.update(51); live.draw(); auto first = frame(*renderer);
    require(help.text() == "I" && !same(*blank, *first), "First native character did not reach the renderer");
    help.update(6099);
    require(help.text().size() == 121 && help.active(), "Native help finished before 6100 ms");
    help.update(6100); live.draw(); auto complete = frame(*renderer);
    require(!help.active() && help.text().size() == 122, "Native help did not finish at 6100 ms");
    const CatalogLogin reference(data, content.catalogs(), "en", assets.fonts);
    CatalogLoginPreview staticPreview(*renderer, assets, reference);
    staticPreview.draw(); auto expected = frame(*renderer);
    require(same(*complete, *expected), "Completed Lua help differs from reference English pixels");

    const auto custom = ContentSet::load({base, root / "custom", root / "foreign"}, &data);
    require(custom.lookup("org.hackerelite.base:login.help", "en", "org.hackerelite.base:login.help.body").owner == "org.hackerelite.base", "Declared dependency text was blocked");
    rejects([&] { custom.lookup("org.hackerelite.base:login.help", "en", "org.example.foreign:help.body"); }, "undeclared catalog namespace");
    std::filesystem::remove_all(root / "custom/scripts");
    auto replaced = std::make_unique<LoginHelp>(data, custom, "en", assets.fonts, 0);
    require(replaced->provider() == "org.example.help:custom.help", "Default provider bypassed custom behavior");
    CatalogLoginPreview customPreview(*renderer, assets, replaced->scene());
    replaced->update(1); customPreview.draw(); auto partial = frame(*renderer);
    require(replaced->text() == "A\u0301", "Custom pace split a grapheme or used default text");
    auto bounded = replaced->scene();
    rejects([&] { bounded.setHelpPrefix("A"); }, "grapheme boundary");
    require(bounded.boxes()[5].text == "A\u0301", "Rejected prefix changed the prepared scene");
    const CatalogSelection longMessage{{std::string(40, 'A'), "Aliased prefix fixture", "en", false}, "org.example.help", "org.example.help"};
    CatalogLogin aliased(data, custom.catalogs(), "en", assets.fonts, false, longMessage);
    aliased.setHelpPrefix(std::string_view(aliased.boxes()[5].text).substr(0, 24));
    require(aliased.boxes()[5].text == std::string(24, 'A'), "Prefix update invalidated borrowed input text");
    const auto baseline = replaced->scene().boxes()[5].baseline;
    const auto failure = ContentSet::load({base, root / "failure"}, &data);
    rejects([&] { replaced = std::make_unique<LoginHelp>(data, failure, "en", assets.fonts, 0); }, "after request");
    require(replaced->text() == "A\u0301" && replaced->active(), "Failed staged start replaced a live owner");
    customPreview.draw(); auto retained = frame(*renderer);
    require(same(*partial, *retained), "Failed staged start changed rendered content");
    replaced->update(2); customPreview.draw(); auto customComplete = frame(*renderer);
    require(replaced->text() == "A\u0301V" && !replaced->active() && !same(*complete, *customComplete), "Custom rule/text did not replace default help");
    require(replaced->scene().boxes()[5].baseline == baseline, "Prefix reflow moved the help baseline");
    const auto silent = ContentSet::load({base, root / "silent"}, &data);
    LoginHelp hidden(data, silent, "en", assets.fonts, 0);
    hidden.update(6100);
    require(hidden.text().empty() && !hidden.active() && hidden.scene().boxes()[5].text.empty(), "A silent custom rule fell back to default help");
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { LoginHelp stop(data, content, "en", assets.fonts, 0, false, cancelled); }, "cancelled");
    LoginHelp pending(data, content, "en", assets.fonts, 0);
    pending.update(51); pending.cancel(); pending.update(6100);
    require(pending.text() == "I" && !pending.active(), "Owner cancellation advanced pending reveal");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Default/custom Lua help, scoped strings, Unicode frames, staged failure and cancellation passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *arg) { const std::string_view text(arg); return std::filesystem::path(std::u8string(text.begin(), text.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login help: " << error.what() << '\n'; return 1; }
}
