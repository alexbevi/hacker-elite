// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/remote_text.h"
#include "ui/button_background.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;

void check(bool result) {
    if (!result) throw std::runtime_error(SDL_GetError());
}

std::array<Uint8, 3> pixel(SDL_Surface &pixels, int x, int y) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(&pixels, x, y, &r, &g, &b, &a));
    return {r, g, b};
}

void run(const IcuData &data, const FontSet &fonts) {
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> canvas(
        SDL_CreateSurface(240, 120, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(bool(canvas));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(canvas.get()), SDL_DestroyRenderer);
    check(bool(renderer));

    Theme theme;
    theme.load("NAME: Clip checks\nAUTHOR: Tests\nCOMMENT: Solid button state\n"
               "DefaultText 1 1 1\nMenuText 1 1 1\n"
               "ButtonHighlightedA 1 0 0\nButtonHighlightedB 1 0 0\n");
    RemoteTextPainter painter(*renderer, fonts, theme);
    ButtonBackgrounds backgrounds(*renderer, theme);
    const CatalogSelection caption{{"A", "en", false}, "hacker-elite", "hacker-elite"};
    constexpr SDL_Rect label{8, 7, 70, 30}, button{160, 75, 60, 18}, parent{170, 78, 42, 12};
    const auto legacy = prepareRemoteText(data, fonts, caption, RemoteTextStyle::Button, label, true);
    const auto shaped = prepareRemoteText(data, fonts, caption, RemoteTextStyle::Body, label, false);
    const auto unclipped = prepareRemoteText(data, fonts, caption, RemoteTextStyle::MenuOption, label, true);
    auto wrapped = caption;
    wrapped.message.text = "A A A A A A A A A A A A A A A A";
    constexpr SDL_Rect narrow{10, 10, 30, 15};
    const auto legacyWrapped = prepareRemoteText(data, fonts, wrapped, RemoteTextStyle::InsetWrapped, narrow, false);
    wrapped.message.text += " é";
    const auto shapedWrapped = prepareRemoteText(data, fonts, wrapped, RemoteTextStyle::InsetWrapped, narrow, false);
    if (!legacyWrapped.legacy || legacyWrapped.lines.size() < 3 ||
        !shapedWrapped.shaped || shapedWrapped.shaped->lines.size() < 2)
        throw std::runtime_error("Inset caption did not wrap long text in both layout modes");

    constexpr std::array<Uint8, 3> red{255, 0, 0}, black{0, 0, 0};

    const auto expectClip = [&](const SDL_Rect *expected) {
        SDL_Rect actual{};
        check(SDL_GetRenderClipRect(renderer.get(), &actual));
        if (SDL_RenderClipEnabled(renderer.get()) != (expected != nullptr) ||
            (expected && !SDL_RectsEqual(&actual, expected)))
            throw std::runtime_error("Text drawing changed the caller's clip");
    };
    for (const auto *part : {&legacy, &shaped, &unclipped}) {
        for (const auto *clip : std::array<const SDL_Rect *, 2>{nullptr, &parent}) {
            check(SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255));
            check(SDL_RenderClear(renderer.get()));
            check(SDL_SetRenderClipRect(renderer.get(), clip));
            painter.draw(*part);
            expectClip(clip);
            backgrounds.button(button, ButtonState::Highlighted);
            check(SDL_RenderPresent(renderer.get()));
            if (pixel(*canvas, 175, 80) != red || pixel(*canvas, 162, 80) != (clip ? black : red))
                throw std::runtime_error("Text drew with a clip that changed the next button's pixels");
        }
    }

    check(SDL_SetRenderClipRect(renderer.get(), nullptr));
    check(SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255));
    check(SDL_RenderClear(renderer.get()));
    auto baseline = prepareMeasuredLine(data, fonts, caption, FontRole::Small, 13, 0, false);
    baseline.shaped->lines.front().left = 5;
    baseline.shaped->alignment = TextAlignment::PenOrigin;
    baseline.linePlacement = RemoteText::LinePlacement{{20, 38}, std::nullopt};
    painter.draw(baseline);
    baseline.shaped->alignment = TextAlignment::Start;
    baseline.linePlacement->origin = {25, 78};
    painter.draw(baseline);
    check(SDL_RenderPresent(renderer.get()));
    bool glyphVisible = false;
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 60; ++x) {
            const auto top = pixel(*canvas, x, y + 5);
            if (top != pixel(*canvas, x, y + 45))
                throw std::runtime_error("Explicit baseline did not preserve the shaped pen origin");
            glyphVisible |= top != black;
        }
    }
    if (!glyphVisible) throw std::runtime_error("The shaped baseline check drew no text");

    auto invalid = shaped;
    invalid.shaped->lines.front().shaped.runs.front().font = fonts.cascade(FontRole::Small).size();
    check(SDL_SetRenderClipRect(renderer.get(), &parent));
    try {
        painter.draw(invalid);
    } catch (const std::invalid_argument &) {
        expectClip(&parent);
        return;
    }
    throw std::runtime_error("Invalid shaped font slot reached drawing");
}
} // namespace

int main(int argc, char **argv) {
    try {
        if (argc != 3) return 2;
        check(SDL_Init(0));
        struct Quit { ~Quit() { SDL_Quit(); } } quit;
        const auto path = [](std::string_view value) {
            return std::filesystem::path(std::u8string(value.begin(), value.end()));
        };
        const IcuData data(path(argv[1]));
        const FontSet fonts(Detail::readFile(path(argv[2]), Detail::maxResourceBytes));
        run(data, fonts);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Remote text rendering: " << error.what() << '\n';
        return 1;
    }
}
