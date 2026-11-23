// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_renderer.h"
#include "debug/log.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>

#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

using HackerElite::Rgb;
using Canvas = std::array<Rgb, 64 * 64>;
constexpr Rgb background{12, 26, 72}, red{230, 30, 40}, blue{20, 180, 240}, green{30, 220, 70};

struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}

void clear(SDL_Renderer &renderer, Canvas &expected) {
    check(SDL_SetRenderDrawColor(&renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(&renderer));
    expected.fill(background);
}

void paint(Canvas &canvas, SDL_Rect bounds, Rgb color, SDL_Rect clip = {0, 0, 64, 64}) {
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            if (x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h
                && x >= clip.x && x < clip.x + clip.w && y >= clip.y && y < clip.y + clip.h)
                canvas[y * 64 + x] = color;
        }
    }
}

void expectFrame(SDL_Renderer &renderer, const Canvas &expected) {
    check(SDL_FlushRenderer(&renderer));
    SDL_Rect viewport;
    check(SDL_GetRenderViewport(&renderer, &viewport));
    const bool customViewport = SDL_RenderViewportSet(&renderer);
    // ReadPixels is restricted to the current viewport; inspect the whole target.
    check(SDL_SetRenderViewport(&renderer, nullptr));
    const SDL_Rect area{0, 0, 64, 64};
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(SDL_RenderReadPixels(&renderer, &area), SDL_DestroySurface);
    check(SDL_SetRenderViewport(&renderer, customViewport ? &viewport : nullptr));
    check(frame != nullptr);
    if (frame->w != 64 || frame->h != 64)
        throw std::runtime_error("Unexpected text test output size: " + std::to_string(frame->w) + "x" + std::to_string(frame->h));
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(frame.get(), x, y, &r, &g, &b, &a));
            const auto color = expected[y * 64 + x];
            if (r != color.r || g != color.g || b != color.b)
                throw std::runtime_error("Unexpected text pixel at " + std::to_string(x) + "," + std::to_string(y));
        }
    }
}

void run(const std::filesystem::path &path, bool native) {
    const auto graphics = std::uint64_t{1} << static_cast<unsigned>(HackerElite::Debug::Component::Graphics);
    HackerElite::Debug::configure({3, graphics});
    HackerElite::Font font(HackerElite::Detail::readFile(path, HackerElite::Detail::maxResourceBytes), 12);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        native ? SDL_CreateWindow("Hacker Elite text check", 64, 64, 0) : nullptr, SDL_DestroyWindow);
    if (native)
        check(window != nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        native ? SDL_CreateRenderer(window.get(), nullptr) : SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    std::cout << "Text renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    HackerElite::TextRenderer text(*renderer, font);
    Canvas expected;

    clear(*renderer, expected);
    check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
    text.drawLegacy("AV", 6, 20, red);
    text.drawLegacy("O", 34, 20, blue);
    text.drawLegacy("A", 6, 45, green);
    text.drawLegacy(std::string_view("A\0O", 3), 34, 45, red);
    paint(expected, {4, 9, 10, 12}, red);
    paint(expected, {16, 9, 8, 16}, red);
    paint(expected, {34, 9, 8, 12}, blue);
    paint(expected, {35, 13, 4, 6}, background);
    paint(expected, {4, 34, 10, 12}, green);
    paint(expected, {32, 34, 10, 12}, red);
    expectFrame(*renderer, expected);
    SDL_BlendMode mode;
    check(SDL_GetRenderDrawBlendMode(renderer.get(), &mode));
    std::uint8_t r, g, b, a;
    check(SDL_GetRenderDrawColor(renderer.get(), &r, &g, &b, &a));
    if (mode != SDL_BLENDMODE_ADD || r != background.r || g != background.g || b != background.b || a != 255)
        throw std::runtime_error("Text changed caller draw state");

    clear(*renderer, expected);
    const SDL_Rect clip{7, 11, 12, 8};
    check(SDL_SetRenderClipRect(renderer.get(), &clip));
    text.drawLegacy("AV", 6, 20, blue);
    paint(expected, {4, 9, 10, 12}, blue, clip);
    paint(expected, {16, 9, 8, 16}, blue, clip);
    expectFrame(*renderer, expected);
    SDL_Rect after;
    check(SDL_GetRenderClipRect(renderer.get(), &after));
    if (!SDL_RenderClipEnabled(renderer.get()) || after.x != clip.x || after.y != clip.y || after.w != clip.w || after.h != clip.h)
        throw std::runtime_error("Text changed caller clip state");

    check(SDL_SetRenderClipRect(renderer.get(), nullptr));
    clear(*renderer, expected);
    text.drawLegacy("A", -1, 4, red);
    paint(expected, {-3, -7, 10, 12}, red);
    text.drawLegacy("AV", std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), blue);
    text.drawLegacy("AV", std::numeric_limits<int>::min(), std::numeric_limits<int>::min(), blue);
    expectFrame(*renderer, expected);

    clear(*renderer, expected);
    const SDL_Rect viewport{10, 8, 32, 32}, relativeClip{2, 3, 16, 20}, physicalClip{12, 11, 16, 20};
    check(SDL_SetRenderViewport(renderer.get(), &viewport));
    check(SDL_SetRenderClipRect(renderer.get(), &relativeClip));
    text.drawLegacy("AV", 6, 20, green);
    paint(expected, {14, 17, 10, 12}, green, physicalClip);
    paint(expected, {26, 17, 8, 16}, green, physicalClip);
    expectFrame(*renderer, expected);

    check(SDL_SetRenderViewport(renderer.get(), nullptr));
    for (const SDL_Rect empty : {SDL_Rect{0, 0, 0, 0}, SDL_Rect{100, 100, 5, 5}}) {
        clear(*renderer, expected);
        check(SDL_SetRenderClipRect(renderer.get(), &empty));
        text.drawLegacy("AV", 6, 20, red);
        expectFrame(*renderer, expected);
    }

    clear(*renderer, expected);
    check(SDL_SetRenderScale(renderer.get(), 2, 2));
    check(SDL_SetRenderClipRect(renderer.get(), &clip));
    text.drawLegacy("OV", 6, 20, blue);
    const SDL_Rect scaledClip{14, 22, 24, 16};
    paint(expected, {12, 18, 16, 24}, blue, scaledClip);
    paint(expected, {14, 26, 8, 12}, background, scaledClip);
    paint(expected, {34, 18, 16, 32}, blue, scaledClip);
    expectFrame(*renderer, expected);
    if (native)
        check(SDL_RenderPresent(renderer.get()));

    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> previewSurface(
        SDL_CreateSurface(1024, 768, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(previewSurface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> previewRenderer(
        SDL_CreateSoftwareRenderer(previewSurface.get()), SDL_DestroyRenderer);
    check(previewRenderer != nullptr);
    check(SDL_SetRenderLogicalPresentation(previewRenderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    HackerElite::TextRenderer previewText(*previewRenderer, font);
    clear(*previewRenderer, expected);
    previewText.drawLegacy("AVO", 20, 40, red);
    paint(expected, {18, 29, 10, 12}, red);
    paint(expected, {30, 29, 8, 16}, red);
    paint(expected, {39, 29, 8, 12}, red);
    paint(expected, {40, 33, 4, 6}, background);
    expectFrame(*previewRenderer, expected);
    std::cout << "Text preview canvas: software, 1024x768\n";

    HackerElite::Debug::configure({});
    check(SDL_SetNumberProperty(SDL_GetRendererProperties(previewRenderer.get()),
                                SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 1));
    HackerElite::TextRenderer uncachedText(*previewRenderer, font);
    try {
        uncachedText.drawLegacy("A", 20, 40, red);
    } catch (const std::runtime_error &error) {
        if (!std::string_view(error.what()).starts_with("Create image texture (HE-"))
            throw;
        return;
    }
    throw std::runtime_error("Expected SDL to reject a glyph larger than its texture limit");
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const bool native = argc == 3 && std::string_view(argv[2]) == "--native";
        if (argc != 2 && !native)
            return 2;
        const SdlLifetime sdl;
        check(SDL_Init(native ? SDL_INIT_VIDEO : 0));
        const std::string_view path(argv[1]);
        run(std::filesystem::path(std::u8string(path.begin(), path.end())), native);
        std::cout << "Text rendering checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Text rendering: " << error.what() << '\n';
        return 1;
    }
}
