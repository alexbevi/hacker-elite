// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_manager.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"

namespace HackerElite {
struct MeterStrip {
    enum class Kind { Mask, Label, Scale, Meter, Arrow };
    struct Part {
        Kind kind;
        std::shared_ptr<Button> button;
        std::optional<TextBox> shaped;
    };
    std::vector<Part> parts;
    std::optional<std::size_t> meter;
    int width = 0, start = 0, target = 0;
    std::uint32_t duration = 0, started = 0;
    double displayedFraction() const;
    void settle(double fraction);
    void update(double fraction, std::uint32_t now);
    bool animating() const;
};

class MeterPainter {
public:
    struct Gradient {
        int width, height;
        ThemeColor first, second;
    };
    struct Palette {
        Gradient scale;
        std::array<Gradient, 3> arrows;
    };

    MeterPainter(SDL_Renderer &renderer, const FontSet &fonts, const Palette &palette);
    void draw(const MeterStrip &strip, const ButtonManager &buttons);

private:
    SDL_Renderer &_renderer;
    TextRenderer _legacy, _shaped;
    ImageTexture _scale;
    std::array<ImageTexture, 3> _arrows;
};
} // namespace HackerElite
