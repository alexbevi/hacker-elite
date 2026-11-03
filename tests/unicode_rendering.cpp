// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_renderer.h"
#include "ui/text_paragraph.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>

#include <array>
#include <iostream>
#include <limits>

namespace {

using namespace HackerElite;
using Canvas = std::array<Rgb, 64 * 64>;
constexpr Rgb background{12, 26, 72}, red{230, 30, 40}, blue{20, 180, 240};

void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };

std::filesystem::path path(std::string_view text) {
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

void clear(SDL_Renderer &renderer, Canvas &expected) {
    check(SDL_SetRenderDrawColor(&renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(&renderer));
    expected.fill(background);
}

void paint(Canvas &canvas, SDL_Rect box, Rgb color, SDL_Rect clip = {0, 0, 64, 64}) {
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            if (x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h
                && x >= clip.x && x < clip.x + clip.w && y >= clip.y && y < clip.y + clip.h)
                canvas[y * 64 + x] = color;
}

void hollow(Canvas &canvas, int x, int y, Rgb color) {
    paint(canvas, {x, y, 8, 12}, color);
    paint(canvas, {x + 1, y + 4, 4, 6}, background);
}

void expect(SDL_Renderer &renderer, const Canvas &expected) {
    check(SDL_FlushRenderer(&renderer));
    SDL_Rect viewport;
    check(SDL_GetRenderViewport(&renderer, &viewport));
    const bool custom = SDL_RenderViewportSet(&renderer);
    check(SDL_SetRenderViewport(&renderer, nullptr));
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> frame(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(SDL_SetRenderViewport(&renderer, custom ? &viewport : nullptr));
    check(frame && frame->w == 64 && frame->h == 64);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(frame.get(), x, y, &r, &g, &b, &a));
            const auto wanted = expected[y * 64 + x];
            if (r != wanted.r || g != wanted.g || b != wanted.b)
                throw std::runtime_error("Unexpected Unicode pixel at " + std::to_string(x) + "," + std::to_string(y));
        }
}

template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::invalid_argument &) { return; }
    throw std::runtime_error("Invalid shaped draw accepted");
}

void run(const IcuData &data, const std::filesystem::path &legacy, const std::filesystem::path &fallback, bool native) {
    FontCascade fonts({Detail::readFile(legacy, Detail::maxResourceBytes),
                       Detail::readFile(fallback, Detail::maxResourceBytes)}, 12);
    const auto paragraph = [&](std::string value) { return TextParagraph(data, std::move(value), ParagraphDirection::AutoLeftToRight); };
    const auto mixed = paragraph("AΑA").shape(fonts, "en");
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        native ? SDL_CreateWindow("Hacker Elite Unicode check", 64, 64, 0) : nullptr, SDL_DestroyWindow);
    if (native) check(window != nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        native ? SDL_CreateRenderer(window.get(), nullptr) : SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    std::cout << "Unicode renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    TextRenderer text(*renderer, fonts);
    Canvas expected;

    clear(*renderer, expected);
    check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
    text.drawShaped(mixed, 6, 28, red);
    paint(expected, {4, 16, 10, 12}, red);
    paint(expected, {16, 16, 5, 12}, red);
    paint(expected, {26, 16, 10, 12}, red);
    text.drawShaped(paragraph("AV").shape(fonts, "en"), 40, 28, blue);
    paint(expected, {38, 16, 10, 12}, blue);
    paint(expected, {50, 16, 8, 16}, blue);
    text.drawShaped(paragraph("Á").shape(fonts, "en"), 6, 48, blue);
    paint(expected, {6, 36, 5, 12}, blue);
    paint(expected, {10, 34, 4, 2}, blue);
    expect(*renderer, expected);
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(renderer.get(), &blend));
    std::uint8_t r, g, b, a;
    check(SDL_GetRenderDrawColor(renderer.get(), &r, &g, &b, &a));
    if (blend != SDL_BLENDMODE_ADD || r != background.r || g != background.g || b != background.b || a != 255)
        throw std::runtime_error("Shaped draw changed caller color/blend state");

    clear(*renderer, expected);
    text.drawShaped(paragraph("fi").shape(fonts, "en"), 6, 28, red);
    paint(expected, {6, 16, 7, 12}, red);
    text.drawShaped(paragraph("ببب").shape(fonts, "ar"), 6, 48, blue);
    paint(expected, {6, 36, 10, 12}, blue);
    paint(expected, {18, 36, 9, 12}, blue);
    paint(expected, {30, 36, 9, 12}, blue);
    expect(*renderer, expected);

    clear(*renderer, expected);
    {
        FontCascade joining({Detail::readFile(fallback.parent_path() / "primary.ttf", Detail::maxResourceBytes),
                             Detail::readFile(fallback, Detail::maxResourceBytes)}, 12);
        TextRenderer joined(*renderer, joining);
        joined.drawShaped(paragraph("بب\u064eب").shape(joining, "ar"), 6, 48, red);
        paint(expected, {6, 36, 10, 12}, red);
        paint(expected, {16, 36, 9, 12}, red);
        paint(expected, {28, 36, 9, 12}, red);
    }
    expect(*renderer, expected);

    clear(*renderer, expected);
    {
        TextRenderer single(*renderer, fonts.get(0));
        single.drawShaped(paragraph("O").shape(fonts.get(0), "en"), 6, 28, red);
        hollow(expected, 6, 16, red);
    }
    expect(*renderer, expected);

    clear(*renderer, expected);
    const auto wrapped = paragraph("ΑΑ ").wrap(fonts, "el", 12 * 64);
    int baseline = 28;
    for (const auto &line : wrapped) {
        text.drawShaped(line.runs, 6, baseline, red);
        baseline += 20;
    }
    paint(expected, {6, 16, 5, 12}, red);
    paint(expected, {6, 36, 5, 12}, red);
    expect(*renderer, expected);

    clear(*renderer, expected);
    ShapedParagraphRun fractional{{0, 2, 0, "Latn"}, {{{5, 0, 544, 32, -1, 32, false},
                                                       {5, 1, 0, 0, 0, -64, false}}, 544, 32}, 0};
    text.drawShaped(std::span(&fractional, 1), 6, 28, blue);
    hollow(expected, 5, 15, blue);
    hollow(expected, 14, 16, blue);
    expect(*renderer, expected);

    clear(*renderer, expected);
    const SDL_Rect viewport{10, 8, 32, 32}, clip{2, 3, 16, 20}, physical{12, 11, 16, 20};
    check(SDL_SetRenderViewport(renderer.get(), &viewport));
    check(SDL_SetRenderClipRect(renderer.get(), &clip));
    text.drawShaped(mixed, 6, 20, red);
    paint(expected, {14, 16, 10, 12}, red, physical);
    paint(expected, {26, 16, 5, 12}, red, physical);
    expect(*renderer, expected);
    SDL_Rect after;
    check(SDL_GetRenderClipRect(renderer.get(), &after));
    if (!SDL_RenderClipEnabled(renderer.get()) || after.x != clip.x || after.y != clip.y || after.w != clip.w || after.h != clip.h)
        throw std::runtime_error("Shaped draw changed caller clip");
    check(SDL_SetRenderViewport(renderer.get(), nullptr));
    check(SDL_SetRenderClipRect(renderer.get(), nullptr));

    clear(*renderer, expected);
    text.drawShaped(mixed, -1, 4, red);
    paint(expected, {-3, -8, 10, 12}, red);
    paint(expected, {9, -8, 5, 12}, red);
    paint(expected, {19, -8, 10, 12}, red);
    text.drawShaped(mixed, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), blue);
    text.drawShaped(mixed, std::numeric_limits<int>::max(), std::numeric_limits<int>::min(), blue);
    expect(*renderer, expected);

    clear(*renderer, expected);
    auto invalid = mixed;
    invalid.back().font = 2;
    rejects([&] { text.drawShaped(invalid, 6, 28, red); });
    invalid = mixed;
    invalid.back().shaped.glyphs[0].index = std::numeric_limits<std::uint32_t>::max();
    rejects([&] { text.drawShaped(invalid, 6, 28, red); });
    invalid = mixed;
    invalid[0].shaped.glyphs.resize(262145);
    rejects([&] { text.drawShaped(invalid, 6, 28, red); });
    text.drawShaped({}, 6, 28, red);
    expect(*renderer, expected);
    text.drawShaped(mixed, 6, 28, blue);
    paint(expected, {4, 16, 10, 12}, blue);
    paint(expected, {16, 16, 5, 12}, blue);
    paint(expected, {26, 16, 10, 12}, blue);
    expect(*renderer, expected);

    clear(*renderer, expected);
    const SDL_Rect empty{0, 0, 0, 0};
    check(SDL_SetRenderClipRect(renderer.get(), &empty));
    text.drawShaped(mixed, 6, 28, red);
    expect(*renderer, expected);
    check(SDL_SetRenderClipRect(renderer.get(), nullptr));
    check(SDL_SetRenderScale(renderer.get(), 2, 2));
    text.drawShaped(paragraph("Α").shape(fonts, "el"), 6, 20, red);
    paint(expected, {12, 16, 10, 24}, red);
    expect(*renderer, expected);
    if (native) check(SDL_RenderPresent(renderer.get()));
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const bool native = argc == 5 && std::string_view(argv[4]) == "--native";
        if (argc != 4 && !native) return 2;
        const IcuData data(path(argv[1]));
        const SdlLifetime sdl;
        check(SDL_Init(native ? SDL_INIT_VIDEO : 0));
        run(data, path(argv[2]), path(argv[3]), native);
        std::cout << "Unicode rendering checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Unicode rendering: " << error.what() << '\n';
        return 1;
    }
}
