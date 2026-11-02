// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_renderer.h"
#include "resources/detail.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace HackerElite {
namespace {

void checkSdl(bool success, const char *operation) {
    if (!success)
        throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}

} // namespace

TextRenderer::TextRenderer(SDL_Renderer &renderer, const Font &font) : _renderer(&renderer), _font(&font) {}

void TextRenderer::drawLegacy(std::string_view bytes, int baselineX, int baselineY, Rgb color) {
    SDL_Rect viewport{};
    checkSdl(SDL_GetRenderViewport(_renderer, &viewport), "Read text viewport");
    std::int64_t left = 0, top = 0, right = viewport.w, bottom = viewport.h;
    if (SDL_RenderClipEnabled(_renderer)) {
        SDL_Rect clip{};
        checkSdl(SDL_GetRenderClipRect(_renderer, &clip), "Read text clip");
        left = std::max(left, std::int64_t{clip.x});
        top = std::max(top, std::int64_t{clip.y});
        right = std::min(right, std::int64_t{clip.x} + clip.w);
        bottom = std::min(bottom, std::int64_t{clip.y} + clip.h);
    }
    if (right <= left || bottom <= top)
        return;

    const auto layout = _font->layoutLegacy(bytes);
    for (const auto &position : layout.glyphs) {
        const auto &glyph = _font->glyph(position.codepoint);
        const auto x = std::int64_t{baselineX} + position.x;
        const auto y = std::int64_t{baselineY} + position.y;
        // Cull in wide coordinates before SDL's float conversion, preserving partial clips.
        if (!glyph.width || !glyph.height || x + glyph.width <= left || x >= right
            || y + glyph.height <= top || y >= bottom)
            continue;
        auto entry = _glyphs.find(glyph.index);
        if (entry == _glyphs.end()) {
            Image image{glyph.width, glyph.height, {}};
            image.rgba.assign(Detail::imageByteCount(image.width, image.height, "Glyph texture"), 255);
            for (std::size_t i = 0; i < glyph.mask.size(); ++i)
                image.rgba[i * 4 + 3] = glyph.mask[i];
            entry = _glyphs.try_emplace(glyph.index, *_renderer, image).first;
        }
        // Alpha is binary coverage: ink writes RGB unchanged, holes leave the target alone.
        entry->second.draw(static_cast<int>(x), static_cast<int>(y), ImageDrawMode::Blend, color);
    }
}

} // namespace HackerElite
