// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_renderer.h"
#include "ui/text_paragraph.h"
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

SDL_Rect visible(SDL_Renderer &renderer) {
    SDL_Rect viewport{};
    checkSdl(SDL_GetRenderViewport(&renderer, &viewport), "Read text viewport");
    std::int64_t left = 0, top = 0, right = viewport.w, bottom = viewport.h;
    if (SDL_RenderClipEnabled(&renderer)) {
        SDL_Rect clip{};
        checkSdl(SDL_GetRenderClipRect(&renderer, &clip), "Read text clip");
        left = std::max(left, std::int64_t{clip.x});
        top = std::max(top, std::int64_t{clip.y});
        right = std::min(right, std::int64_t{clip.x} + clip.w);
        bottom = std::min(bottom, std::int64_t{clip.y} + clip.h);
    }
    if (right <= left || bottom <= top) return {0, 0, 0, 0};
    return {static_cast<int>(left), static_cast<int>(top), static_cast<int>(right - left), static_cast<int>(bottom - top)};
}

std::int64_t floorPixel(std::int64_t value) {
    return value / 64 - (value % 64 < 0);
}

} // namespace

TextRenderer::TextRenderer(SDL_Renderer &renderer, const Font &font)
    : _renderer(&renderer), _fonts{&font}, _glyphs(1) {}

TextRenderer::TextRenderer(SDL_Renderer &renderer, const FontCascade &fonts) : _renderer(&renderer), _glyphs(fonts.size()) {
    for (std::size_t i = 0; i < fonts.size(); ++i) _fonts.push_back(&fonts.get(i));
}

void TextRenderer::drawLegacy(std::string_view bytes, int baselineX, int baselineY, Rgb color, std::uint8_t opacity) {
    const auto clip = visible(*_renderer);
    if (!clip.w || !clip.h) return;
    const auto layout = _fonts[0]->layoutLegacy(bytes);
    for (const auto &position : layout.glyphs) {
        drawGlyph(0, _fonts[0]->glyph(position.codepoint), std::int64_t{baselineX} + position.x,
                  std::int64_t{baselineY} + position.y, color, clip, opacity);
    }
}

void TextRenderer::drawShaped(std::span<const ShapedParagraphRun> runs, int baselineX, int baselineY, Rgb color, std::uint8_t opacity) {
    std::size_t count = 0;
    for (const auto &run : runs) {
        if (run.font >= _fonts.size()) throw std::invalid_argument("Shaped text font slot exceeds retained face count");
        if (run.shaped.glyphs.size() > 262144 - count)
            throw std::invalid_argument("Shaped text draw exceeds 262144 glyphs");
        count += run.shaped.glyphs.size();
    }
    struct Placement { std::size_t font; const Glyph *glyph; std::int64_t x, y; };
    std::vector<Placement> placed;
    placed.reserve(count);
    std::int64_t x = 0, y = 0;
    // Validate/load all masks before painting. The glyph-count cap bounds signed pen sums.
    for (const auto &run : runs) {
        for (const auto &position : run.shaped.glyphs) {
            const auto &glyph = _fonts[run.font]->glyphByIndex(position.index);
            placed.push_back({run.font, &glyph,
                baselineX + floorPixel(x + position.xOffset) + glyph.left,
                baselineY + floorPixel(-y - position.yOffset) - glyph.top});
            x += position.xAdvance;
            y += position.yAdvance;
        }
    }
    const auto clip = visible(*_renderer);
    if (!clip.w || !clip.h) return;
    for (const auto &position : placed)
        drawGlyph(position.font, *position.glyph, position.x, position.y, color, clip, opacity);
}

void TextRenderer::drawGlyph(std::size_t font, const Glyph &glyph, std::int64_t x, std::int64_t y,
                           Rgb color, const SDL_Rect &clip, std::uint8_t opacity) {
    // Cull in wide coordinates before SDL's float conversion, preserving partial clips.
    if (!glyph.width || !glyph.height || x + glyph.width <= clip.x || x >= std::int64_t{clip.x} + clip.w
        || y + glyph.height <= clip.y || y >= std::int64_t{clip.y} + clip.h)
        return;
    auto &cache = _glyphs[font];
    auto entry = cache.find(glyph.index);
    if (entry == cache.end()) {
        Image image{glyph.width, glyph.height, {}};
        image.rgba.assign(Detail::imageByteCount(image.width, image.height, "Glyph texture"), 255);
        for (std::size_t i = 0; i < glyph.mask.size(); ++i) image.rgba[i * 4 + 3] = glyph.mask[i];
        entry = cache.try_emplace(glyph.index, *_renderer, image, ImageSampling::Nearest, TexturePurpose::GlyphMask).first;
    }
    // Per-draw opacity multiplies glyph coverage; every draw resets the cached texture modulation.
    entry->second.draw(static_cast<int>(x), static_cast<int>(y), ImageDrawMode::Blend, color, opacity);
}

} // namespace HackerElite
