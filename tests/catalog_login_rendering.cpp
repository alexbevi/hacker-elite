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
void same(SDL_Surface &a, SDL_Surface &b) {
    require(a.w == b.w && a.h == b.h, "Reference frame size changed");
    for (int y = 0; y < a.h; ++y)
        require(std::memcmp(static_cast<const std::uint8_t *>(a.pixels) + y * a.pitch,
                            static_cast<const std::uint8_t *>(b.pixels) + y * b.pitch,
                            static_cast<std::size_t>(a.w) * 4) == 0,
                "Catalog English differs from the legacy reference frame");
}
Rgb color(SDL_Surface &pixels, int x, int y) {
    std::uint8_t r, g, b, a;
    check(SDL_ReadSurfacePixel(&pixels, x, y, &r, &g, &b, &a));
    return {r, g, b};
}
bool equal(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

void validate(const CatalogLogin &scene, const FontSet &fonts) {
    require(!scene.referenceEnglish() && scene.boxes().size() == 11, "Localized scene lost a visible caption");
    bool fallback = false;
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
                fallback = fallback || run.font != 0;
                require(run.font < fonts.cascade(box.role).size(), "Layout selected a foreign font slot");
            }
        }
    }
    if (scene.boxes().front().locale == "en-xa") require(fallback, "Pseudo-locale did not exercise explicit fallback");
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
    const auto catalogs = CatalogSet::load({pack}, &data);
    const CatalogLogin english(data, catalogs, "en", assets->fonts);
    require(english.referenceEnglish(), "Base English no longer uses the reference renderer");
    const CatalogLogin pseudo(data, catalogs, "en-xa", assets->fonts);
    validate(pseudo, assets->fonts);
    const CatalogLogin absent(data, catalogs, "fr", assets->fonts);
    validate(absent, assets->fonts);
    for (const auto &box : absent.boxes()) require(box.locale == "en", "Owner-default locale was not retained");
    const auto customCatalogs = CatalogSet::load({pack, custom}, &data);
    const CatalogLogin replaced(data, customCatalogs, "en", assets->fonts);
    validate(replaced, assets->fonts);
    require(replaced.boxes().front().text == "Player-defined entry", "Custom provider was bypassed");
    require(replaced.boxes()[6].text == "Custom authorization", "Raster-label catalog replacement was bypassed");
    const auto &help = replaced.boxes()[5];
    require(help.lines.size() == 5 && help.lines[1].shaped.runs.empty() && help.lines.back().shaped.runs.empty(),
            "CRLF, empty/trailing lines or Unicode separators were lost");
    require(help.lines[0].shaped.last == 3 && help.lines[1].shaped.last == 4
            && help.lines[2].shaped.last == 8 && help.lines[3].shaped.last == 12,
            "Hard-line source byte ranges changed");
    const CatalogLogin forced(data, catalogs, "en", assets->fonts, true);
    validate(forced, assets->fonts);

    Surface surface(SDL_CreateSurface(1024, 768, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    CatalogLoginPreview actual(*renderer, *assets, english);
    actual.draw();
    auto reference = frame(*renderer);
    // This independent caption set is checked against the native inventory by base-catalog-contract.
    const LoginPreviewText native{{"New User", "Retire", "Options", "Exit"}, "Valid User Names",
        {"If you are registered as an Uplink Agent,", "enter your username and password below.",
         "Otherwise, click on the New User button."}, "1.55"};
    LoginPreview legacy(*renderer, *assets);
    legacy.draw(native);
    auto expected = frame(*renderer);
    same(*reference, *expected);
    if (!capture.empty()) check(SDL_SaveBMP(reference.get(), (capture / "english.bmp").string().c_str()));

    for (const auto *scene : {&pseudo, &replaced, &forced}) {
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
            const auto ink = assets->theme.color(box.id == "login.help.body" || box.id == "reference.version"
                ? "DefaultText" : "TitleText").rgb();
            bool painted = false;
            for (int y = box.bounds.y; y < box.bounds.y + box.bounds.h && !painted; ++y)
                for (int x = box.bounds.x; x < box.bounds.x + box.bounds.w && !painted; ++x)
                    painted = equal(color(*pixels, x, y), ink);
            require(painted, "A visible catalog caption was not drawn in its allocation");
        }
        if (!capture.empty() && scene == &pseudo) check(SDL_SaveBMP(pixels.get(), (capture / "pseudo.bmp").string().c_str()));
    }
    std::cout << "Catalog English matches reference; pseudo/custom text fits and replaces raster labels\n";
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
