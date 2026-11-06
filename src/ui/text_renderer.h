// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font.h"
#include "ui/image_texture.h"

#include <span>
#include <unordered_map>

namespace HackerElite {

class FontCascade;
struct ShapedParagraphRun;

class TextRenderer {
public:
    // Main thread only. The renderer and font/cascade must outlive this glyph cache.
    TextRenderer(SDL_Renderer &renderer, const Font &font);
    TextRenderer(SDL_Renderer &renderer, const FontCascade &fonts);
    TextRenderer(const TextRenderer &) = delete;
    TextRenderer &operator=(const TextRenderer &) = delete;

    void drawLegacy(std::string_view bytes, int baselineX, int baselineY, Rgb color, std::uint8_t opacity = 255);
    // Visual-order runs from the exact retained font/cascade. Origin is the line's left baseline.
    // Accumulate 26.6 positions, then floor each bitmap origin. Positive shaping Y is upward.
    void drawShaped(std::span<const ShapedParagraphRun> runs, int baselineX, int baselineY, Rgb color, std::uint8_t opacity = 255);

private:
    void drawGlyph(std::size_t font, const Glyph &glyph, std::int64_t x, std::int64_t y,
                   Rgb color, const SDL_Rect &clip, std::uint8_t opacity);
    SDL_Renderer *_renderer;
    std::vector<const Font *> _fonts;
    std::vector<std::unordered_map<std::uint32_t, ImageTexture>> _glyphs;
};

} // namespace HackerElite
