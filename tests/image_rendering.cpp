// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/image_texture.h"

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

void check(bool success) {
    if (!success)
        throw std::runtime_error(SDL_GetError());
}

void pixel(SDL_Surface &surface, int x, int y, std::array<int, 3> expected, int tolerance = 0) {
    std::uint8_t r, g, b, a;
    check(SDL_ReadSurfacePixel(&surface, x, y, &r, &g, &b, &a));
    const std::array actual{r, g, b};
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (std::abs(actual[i] - expected[i]) > tolerance)
            throw std::runtime_error("Unexpected colour at " + std::to_string(x) + "," + std::to_string(y));
    }
}

void clear(SDL_Renderer &renderer) {
    check(SDL_SetRenderDrawColor(&renderer, 0, 0, 200, 255));
    check(SDL_RenderClear(&renderer));
}

auto readFrame(SDL_Renderer &renderer) {
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(
        SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(frame != nullptr);
    return frame;
}

void run(bool native) {
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        native ? SDL_CreateWindow("Hacker Elite image check", 64, 64, 0) : nullptr, SDL_DestroyWindow);
    if (native)
        check(window != nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(4, 4, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        native ? SDL_CreateRenderer(window.get(), nullptr) : SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    HackerElite::Image image{2, 2, {100, 50, 0, 128, 0, 100, 0, 0,
                                   0, 0, 100, 255, 80, 80, 80, 64}};
    HackerElite::ImageTexture texture(*renderer, image);
    std::fill(image.rgba.begin(), image.rgba.end(), 0);
    image = {};

    clear(*renderer);
    texture.draw(0, 0, HackerElite::ImageDrawMode::Opaque);
    texture.draw(2, 0, HackerElite::ImageDrawMode::Blend);
    check(SDL_FlushRenderer(renderer.get()));
    auto frame = readFrame(*renderer);
    pixel(*frame, 0, 0, {100, 50, 0});
    pixel(*frame, 1, 0, {0, 100, 0});
    pixel(*frame, 0, 1, {0, 0, 100});
    pixel(*frame, 2, 0, {50, 25, 100}, 1);
    pixel(*frame, 3, 0, {0, 0, 200});
    pixel(*frame, 0, 3, {0, 0, 200});

    clear(*renderer);
    texture.draw(0, 0, HackerElite::ImageDrawMode::Blend, {0, 255, 255}, 0);
    texture.draw(2, 0, HackerElite::ImageDrawMode::Blend, {0, 255, 255});
    texture.draw(0, 2, HackerElite::ImageDrawMode::Blend);
    texture.draw(2, 2, HackerElite::ImageDrawMode::Blend);
    check(SDL_FlushRenderer(renderer.get()));
    frame = readFrame(*renderer);
    pixel(*frame, 0, 0, {0, 0, 200});
    pixel(*frame, 2, 0, {0, 25, 100}, 1);
    pixel(*frame, 0, 2, {50, 25, 100}, 1);
    pixel(*frame, 2, 2, {50, 25, 100}, 1);

    clear(*renderer);
    const SDL_Rect clip{1, 1, 1, 1};
    check(SDL_SetRenderClipRect(renderer.get(), &clip));
    texture.draw(0, 0, HackerElite::ImageDrawMode::Opaque);
    check(SDL_FlushRenderer(renderer.get()));
    frame = readFrame(*renderer);
    pixel(*frame, 1, 1, {80, 80, 80});
    pixel(*frame, 0, 0, {0, 0, 200});
    pixel(*frame, 2, 1, {0, 0, 200});

    check(SDL_SetRenderClipRect(renderer.get(), nullptr));
    clear(*renderer);
    texture.draw(-1, -1, HackerElite::ImageDrawMode::Opaque);
    check(SDL_FlushRenderer(renderer.get()));
    frame = readFrame(*renderer);
    pixel(*frame, 0, 0, {80, 80, 80});
    pixel(*frame, 1, 0, {0, 0, 200});

    // Preparation precedes upload; alpha overwrite restores even a fully transparent source.
    HackerElite::Image prepared{1, 1, {100, 50, 0, 0}};
    prepared = prepared.scaled(2, 2);
    prepared.setAlpha(0.5f);
    HackerElite::ImageTexture preparedTexture(*renderer, prepared);
    prepared = {};
    clear(*renderer);
    preparedTexture.draw(0, 0, HackerElite::ImageDrawMode::Blend);
    check(SDL_FlushRenderer(renderer.get()));
    frame = readFrame(*renderer);
    pixel(*frame, 0, 0, {49, 24, 100}, 1);
    pixel(*frame, 1, 1, {49, 24, 100}, 1);
    pixel(*frame, 2, 0, {0, 0, 200});
    clear(*renderer);
    preparedTexture.draw(0, 0, HackerElite::ImageDrawMode::Opaque, {51, 102, 153});
    preparedTexture.draw(2, 0, HackerElite::ImageDrawMode::Opaque);
    frame = readFrame(*renderer);
    pixel(*frame, 0, 0, {20, 20, 0});
    pixel(*frame, 2, 0, {100, 50, 0});
    if (native)
        check(SDL_RenderPresent(renderer.get()));

    for (const auto &invalid : {HackerElite::Image{0, 1, {}}, HackerElite::Image{2, 2, {1}}}) {
        try {
            HackerElite::ImageTexture rejected(*renderer, invalid);
        } catch (const std::invalid_argument &) {
            continue;
        }
        throw std::runtime_error("Invalid image was uploaded");
    }
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const bool native = argc == 2 && std::string_view(argv[1]) == "--native";
        if (argc > 1 && !native) {
            std::cerr << "Usage: image-rendering [--native]\n";
            return 2;
        }
        const SdlLifetime sdl;
        check(SDL_Init(native ? SDL_INIT_VIDEO : 0));
        run(native);
        std::cout << "Image rendering checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Image rendering: " << error.what() << '\n';
        return 1;
    }
}
