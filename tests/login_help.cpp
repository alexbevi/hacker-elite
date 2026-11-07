// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_help.h"
#include "content/content_set.h"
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
    LoginHelp help(data, content.catalogs(), "en", assets.fonts, 0);
    require(help.text().empty() && help.active(), "Default help did not start empty");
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
    require(same(*complete, *expected), "Completed C++ help differs from reference English pixels");

    const auto translated = ContentSet::load({base, root / "custom"}, &data);
    require(translated.sha256() == content.sha256(), "Help translation changed gameplay identity");
    auto replacement = std::make_unique<LoginHelp>(data, translated.catalogs(), "en", assets.fonts, 0);
    CatalogLoginPreview translatedPreview(*renderer, assets, replacement->scene());
    replacement->update(51); translatedPreview.draw(); auto partial = frame(*renderer);
    require(replacement->text() == "A\u0301", "Translated help split a grapheme");
    auto bounded = replacement->scene();
    rejects([&] { bounded.setHelpPrefix("A"); }, "grapheme boundary");
    require(bounded.boxes()[5].text == "A\u0301", "Rejected prefix changed the prepared scene");
    const CatalogSelection longMessage{{std::string(40, 'A'), "Aliased prefix fixture", "en", false}, "org.hackerelite.base", "org.example.help"};
    CatalogLogin aliased(data, translated.catalogs(), "en", assets.fonts, false, longMessage);
    aliased.setHelpPrefix(std::string_view(aliased.boxes()[5].text).substr(0, 24));
    require(aliased.boxes()[5].text == std::string(24, 'A'), "Prefix update invalidated borrowed input text");
    const auto baseline = replacement->scene().boxes()[5].baseline;
    const auto failure = CatalogSet::load({base, root / "failure"}, &data);
    rejects([&] { replacement = std::make_unique<LoginHelp>(data, failure, "en", assets.fonts, 0); }, "login.help.body");
    require(replacement->text() == "A\u0301" && replacement->active(), "Failed text preparation replaced a live owner");
    translatedPreview.draw(); auto retained = frame(*renderer);
    require(same(*partial, *retained), "Failed preparation changed rendered content");
    replacement->update(100); translatedPreview.draw(); auto translatedComplete = frame(*renderer);
    require(replacement->text() == "A\u0301V" && !replacement->active() && !same(*complete, *translatedComplete), "Translated help did not complete at the C++ cadence");
    require(replacement->scene().boxes()[5].baseline == baseline, "Prefix reflow moved the help baseline");
    const auto silent = CatalogSet::load({base, root / "silent"}, &data);
    LoginHelp hidden(data, silent, "en", assets.fonts, 0);
    require(hidden.text().empty() && !hidden.active() && hidden.scene().boxes()[5].text.empty(), "Empty translation started unnecessary animation");
    LoginHelp pending(data, content.catalogs(), "en", assets.fonts, 0);
    pending.update(51); pending.cancel(); pending.update(6100);
    require(pending.text() == "I" && !pending.active(), "Owner cancellation advanced pending reveal");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "C++ help timing, translated Unicode frames, identity, failed preparation and cancellation passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *arg) { const std::string_view text(arg); return std::filesystem::path(std::u8string(text.begin(), text.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login help: " << error.what() << '\n'; return 1; }
}
