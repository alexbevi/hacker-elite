// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font.h"
#include "ui/image_texture.h"

#include <unordered_map>

namespace HackerElite {

class TextRenderer {
public:
    // Main thread only. The renderer and font must outlive this glyph cache.
    TextRenderer(SDL_Renderer &renderer, const Font &font);
    TextRenderer(const TextRenderer &) = delete;
    TextRenderer &operator=(const TextRenderer &) = delete;

    void drawLegacy(std::string_view bytes, int baselineX, int baselineY, Rgb color);

private:
    SDL_Renderer *_renderer;
    const Font *_font;
    std::unordered_map<std::uint32_t, ImageTexture> _glyphs;
};

} // namespace HackerElite
