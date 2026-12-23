// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/catalog_login.h"

#include <SDL3/SDL_main.h>

#include <iostream>
#include <stdexcept>

namespace {

using HackerElite::Rgb;

struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };

void check(bool condition) {
    if (!condition)
        throw std::runtime_error(SDL_GetError());
}

void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void run(const std::filesystem::path &root, const HackerElite::IcuData &data,
         const HackerElite::ContentSet &content, bool native) {
    std::unique_ptr<HackerElite::LoginAssets> assets;
    {
        HackerElite::Resources resources;
        resources.load(root, HackerElite::ResourceVariant::MacOS);
        assets = std::make_unique<HackerElite::LoginAssets>(resources);
    }
    for (const auto role : {HackerElite::FontRole::Small, HackerElite::FontRole::Medium, HackerElite::FontRole::Large}) {
        const auto &font = assets->fonts.get(role);
        const auto points = role == HackerElite::FontRole::Small ? 7 : role == HackerElite::FontRole::Medium ? 8 : 12;
        require(font.metrics().points == static_cast<unsigned>(points) && font.metrics().dpi == 96,
                "Native font profile changed");
        require(font.glyph(U'A').index == 2, "Font bytes did not survive Resources destruction");
    }
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        native ? SDL_CreateWindow("Hacker Elite login check", 512, 384, 0) : nullptr, SDL_DestroyWindow);
    if (native)
        check(window != nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(1024, 768, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        native ? SDL_CreateRenderer(window.get(), nullptr) : SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> target(
        native ? SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, 1024, 768) : nullptr,
        SDL_DestroyTexture);
    if (native) {
        check(target != nullptr);
        check(SDL_SetRenderTarget(renderer.get(), target.get()));
    }
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const HackerElite::CatalogLogin scene(data, content, "en", assets->fonts);
    HackerElite::CatalogLoginPreview preview(*renderer, *assets, scene);
    preview.draw();
    require(!SDL_RenderClipEnabled(renderer.get()), "Preview retained a control clip");
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
    check(frame != nullptr);
    require(frame->w == 1024 && frame->h == 768, "Unexpected preview dimensions");
    if (!native) {
        constexpr SDL_Point samples[]{{345, 80}, {977, 440}, {977, 480}, {977, 520}, {977, 560}, {407, 427}, {545, 554}};
        for (const auto &sample : samples) {
            std::uint8_t r, g, b, alpha;
            check(SDL_ReadSurfacePixel(frame.get(), sample.x, sample.y, &r, &g, &b, &alpha));
            require(alpha == 216, "Menu alpha preparation changed");
        }
    }
    std::vector<Rgb> expected(1024 * 768, Rgb{26, 51, 77});
    const auto paint = [&](SDL_Rect bounds, Rgb color, SDL_Rect clip = {0, 0, 1024, 768}) {
        for (int y = 0; y < 768; ++y) {
            for (int x = 0; x < 1024; ++x) {
                if (x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h
                    && x >= clip.x && x < clip.x + clip.w && y >= clip.y && y < clip.y + clip.h)
                    expected[y * 1024 + x] = color;
            }
        }
    };
    paint({342, 75, 340, 60}, {30, 40, 50});
    constexpr int labelX[] = {863, 890, 877, 913};
    for (int i = 0; i < 4; ++i) {
        paint({960, 432 + i * 40, 32, 32}, {static_cast<std::uint8_t>(50 + i * 20),
              static_cast<std::uint8_t>(50 + i * 10), static_cast<std::uint8_t>(65 + i * 15)});
        paint({labelX[i], 441 + i * 40, 10, 12}, {255, 64, 0});
    }
    paint({402, 424, 220, 120}, {130, 90, 125});
    paint({461, 479, 146, 15}, {128, 0, 191});
    paint({461, 505, 146, 15}, {128, 0, 191});
    paint({542, 549, 80, 15}, {150, 100, 140});
    for (int i = 0; i < 50; ++i)
        paint({411 + i * 6, 324, 6, 7}, {0, 255, 128}, {402, 320, 240, 80});
    paint({411, 339, 6, 7}, {0, 255, 128});
    paint({411, 354, 6, 7}, {0, 255, 128});
    paint({54, 442, 10, 12}, {255, 64, 0});
    paint({993, 757, 6, 7}, {0, 255, 128});
    for (int y = 0; y < 768; ++y) {
        for (int x = 0; x < 1024; ++x) {
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(frame.get(), x, y, &r, &g, &b, &a));
            const auto color = expected[y * 1024 + x];
            if (r != color.r || g != color.g || b != color.b)
                throw std::runtime_error("Unexpected login pixel at " + std::to_string(x) + "," + std::to_string(y)
                    + ": " + std::to_string(r) + "," + std::to_string(g) + "," + std::to_string(b));
        }
    }
    if (native) {
        check(SDL_SetRenderTarget(renderer.get(), nullptr));
        check(SDL_RenderTexture(renderer.get(), target.get(), nullptr, nullptr));
        check(SDL_RenderPresent(renderer.get()));
    }
    std::cout << "Login renderer: " << SDL_GetRendererName(renderer.get()) << ", exact 1024x768 RGB passed\n";
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const bool native = argc == 5 && std::string_view(argv[4]) == "--native";
        if (argc != 4 && !native)
            return 2;
        const SdlLifetime sdl;
        check(SDL_Init(native ? SDL_INIT_VIDEO : 0));
        const auto path = [&](int i) {
            const std::string_view value(argv[i]);
            return std::filesystem::path(std::u8string(value.begin(), value.end()));
        };
        const HackerElite::IcuData data(path(2));
        const auto content = HackerElite::ContentSet::load({path(3)}, &data);
        run(path(1), data, content, native);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Login rendering: " << error.what() << '\n';
        return 1;
    }
}
