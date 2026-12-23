// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/catalog_login.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>

#include <cstring>
#include <iostream>

namespace {

using namespace HackerElite;
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(raw != nullptr);
    Surface pixels(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(pixels != nullptr);
    return pixels;
}
void checkCaptions(SDL_Renderer &renderer, const LoginAssets &assets, SDL_Surface &actual) {
    const auto background = assets.theme.color("Background").rgb();
    const auto title = assets.theme.color("TitleText").rgb();
    const auto ink = assets.theme.color("DefaultText").rgb();
    check(SDL_SetRenderDrawColor(&renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(&renderer));
    TextRenderer large(renderer, assets.fonts.get(FontRole::Large));
    TextRenderer small(renderer, assets.fonts.get(FontRole::Small));
    large.drawLegacy("New User", 865, 452, title);
    large.drawLegacy("Retire", 892, 492, title);
    large.drawLegacy("Options", 879, 532, title);
    large.drawLegacy("Exit", 915, 572, title);
    large.drawLegacy("Valid User Names", 56, 453, title);
    const SDL_Rect help{402, 320, 240, 80};
    check(SDL_SetRenderClipRect(&renderer, &help));
    small.drawLegacy("If you are registered as an Uplink Agent,", 412, 330, ink);
    small.drawLegacy("enter your username and password below.", 412, 345, ink);
    small.drawLegacy("Otherwise, click on the New User button.", 412, 360, ink);
    const SDL_Rect version{984, 753, 40, 15};
    check(SDL_SetRenderClipRect(&renderer, &version));
    small.drawLegacy("1.55", 994, 763, ink);
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    const auto expected = frame(renderer);
    for (const auto &box : {SDL_Rect{700, 425, 260, 170}, SDL_Rect{30, 425, 320, 55}, help, version}) {
        for (int y = box.y; y < box.y + box.h; ++y)
            require(std::memcmp(static_cast<const std::uint8_t *>(actual.pixels) + y * actual.pitch + box.x * 4,
                                static_cast<const std::uint8_t *>(expected->pixels) + y * expected->pitch + box.x * 4,
                                static_cast<std::size_t>(box.w) * 4) == 0,
                    "Reference English caption changed");
    }
}
Rgb color(SDL_Surface &pixels, int x, int y) {
    std::uint8_t r, g, b, a;
    check(SDL_ReadSurfacePixel(&pixels, x, y, &r, &g, &b, &a));
    return {r, g, b};
}
bool equal(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

void validate(const CatalogLogin &scene, const FontSet &fonts) {
    require(!scene.referenceEnglish() && scene.boxes().size() == 11, "Localized scene lost a visible caption");
    for (const auto &box : scene.boxes()) {
        require(!box.lines.empty() && box.lines.front().shaped.first == 0
                && box.lines.back().shaped.last == box.text.size(), "Hard/wrapped lines lost source bytes");
        require(box.above + box.below + (box.lines.size() - 1) * box.lineHeight <= static_cast<unsigned>(box.bounds.h),
                "Localized text exceeds its vertical allocation");
        std::size_t end = 0;
        for (const auto &line : box.lines) {
            require(line.shaped.first == end && !line.shaped.overflow
                    && line.right - line.left <= box.bounds.w, "Localized line is clipped or loses source bytes");
            end = line.shaped.last;
            for (const auto &run : line.shaped.runs) {
                require(run.source.first >= line.shaped.first && run.source.last <= line.shaped.contentLast,
                        "Shaping range escaped its hard paragraph");
                for (const auto &glyph : run.shaped.glyphs)
                    require(glyph.index && glyph.cluster >= run.source.first && glyph.cluster < run.source.last,
                            "Shaped cluster lost its original UTF-8 offset");
                require(run.font < fonts.cascade(box.role).size(), "Layout selected a foreign font slot");
            }
        }
    }
}

void run(const std::filesystem::path &root, ResourceVariant variant, const IcuData &data,
         const std::filesystem::path &pack, const std::filesystem::path &fallback,
         const std::filesystem::path &custom, const std::filesystem::path &capture) {
    std::unique_ptr<LoginAssets> assets;
    {
        Resources resources;
        resources.load(root, variant);
        assets = std::make_unique<LoginAssets>(resources,
            std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback, Detail::maxResourceBytes)});
    }
    const auto content = ContentSet::load({pack}, &data);
    const CatalogLogin english(data, content, "en", assets->fonts);
    require(english.referenceEnglish(), "Base English no longer uses the reference renderer");
    const CatalogLogin absent(data, content, "fr", assets->fonts);
    validate(absent, assets->fonts);
    for (const auto &box : absent.boxes()) require(box.locale == "en", "Owner-default locale was not retained");
    const auto customContent = ContentSet::load({pack, custom}, &data);
    const CatalogLogin replaced(data, customContent, "en", assets->fonts);
    validate(replaced, assets->fonts);
    require(replaced.boxes().front().text == "Player-defined entry", "Custom provider was bypassed");
    require(replaced.boxes()[6].text == "Custom authorization", "Raster-label catalog replacement was bypassed");
    const auto &help = replaced.boxes()[5];
    require(help.lines.size() == 5 && help.lines[1].shaped.runs.empty() && help.lines.back().shaped.runs.empty(),
            "CRLF, empty/trailing lines or Unicode separators were lost");
    require(help.lines[0].shaped.last == 3 && help.lines[1].shaped.last == 4
            && help.lines[2].shaped.last == 8 && help.lines[3].shaped.last == 12,
            "Hard-line source byte ranges changed");
    const CatalogLogin forced(data, content, "en", assets->fonts, true);
    validate(forced, assets->fonts);

    Surface surface(SDL_CreateSurface(1024, 768, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    CatalogLoginPreview actual(*renderer, *assets, english);
    actual.draw();
    auto reference = frame(*renderer);
    checkCaptions(*renderer, *assets, *reference);
    if (!capture.empty()) check(SDL_SaveBMP(reference.get(), (capture / "english.bmp").string().c_str()));

    for (const auto *scene : {&replaced, &forced}) {
        CatalogLoginPreview preview(*renderer, *assets, *scene);
        preview.draw();
        require(!SDL_RenderClipEnabled(renderer.get()), "Localized preview retained a control clip");
        auto pixels = frame(*renderer);
        const SDL_Rect retained[] = {{342, 75, 425, 60}, {960, 432, 32, 32}, {960, 472, 32, 32},
                                     {960, 512, 32, 32}, {960, 552, 32, 32}};
        for (const auto &region : retained)
            for (int y = region.y; y < region.y + region.h; ++y)
                for (int x = region.x; x < region.x + region.w; ++x)
                    require(equal(color(*pixels, x, y), color(*reference, x, y)), "Localized scene changed retained logo/icons");
        const auto background = assets->theme.color("Background").rgb();
        const auto field = assets->theme.color("PasswordBoxBackground").rgb();
        require(equal(color(*pixels, 403, 425), background), "English authorization bitmap still underlies localized panel");
        require(equal(color(*pixels, 543, 550), background), "English Proceed bitmap still underlies localized panel");
        require(equal(color(*pixels, 375, 487), field) && equal(color(*pixels, 375, 531), field),
                "Localized fields are not empty themed regions");
        for (const auto &box : scene->boxes()) {
            const auto ink = assets->theme.color(box.id == "login.help.body" || box.id == "login.version"
                ? "DefaultText" : "TitleText").rgb();
            bool painted = false;
            for (int y = box.bounds.y; y < box.bounds.y + box.bounds.h && !painted; ++y)
                for (int x = box.bounds.x; x < box.bounds.x + box.bounds.w && !painted; ++x)
                    painted = equal(color(*pixels, x, y), ink);
            require(painted, "A visible catalog caption was not drawn in its allocation");
        }
        if (!capture.empty() && scene == &replaced) check(SDL_SaveBMP(pixels.get(), (capture / "custom.bmp").string().c_str()));
    }
    std::cout << "Catalog English captions match; custom text fits and replaces raster labels\n";
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        if (argc != 7 && argc != 8) return 2;
        const auto path = [&](int i) { const std::string_view value(argv[i]); return std::filesystem::path(std::u8string(value.begin(), value.end())); };
        const IcuData data(path(3));
        const SdlLifetime sdl;
        check(SDL_Init(SDL_INIT_VIDEO));
        run(path(1), std::string_view(argv[2]) == "macos" ? ResourceVariant::MacOS : ResourceVariant::WindowsLinux,
            data, path(4), path(5), path(6), argc == 8 ? path(7) : std::filesystem::path{});
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog login: " << error.what() << '\n';
        return 1;
    }
}
