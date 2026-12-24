// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/row_gradient.h"

namespace HackerElite {
namespace {
Image gradient(int width, RowGradient::Color left, RowGradient::Color right, std::uint8_t alpha) {
    Image image{static_cast<std::uint32_t>(width), 1, std::vector<std::uint8_t>(width * 4)};
    for (int x = 0; x < width; ++x) {
        const float weight = (x + .125f) / width;
        for (int i = 0; i < 3; ++i)
            image.rgba[4 * x + i] = std::uint8_t((left[i] + (right[i] - left[i]) * weight) * 255 + .5f);
        image.rgba[4 * x + 3] = alpha;
    }
    return image;
}
} // namespace

RowGradient::RowGradient(SDL_Renderer &renderer, int width, int inset, Color left, Color right, Color hover,
                         std::uint8_t alpha)
    : _inset(inset), _normal(renderer, gradient(width - inset, left, right, alpha)),
      _hover(renderer, gradient(width - inset, left, hover, alpha)), _edge(renderer, Image{1, 1, {255, 255, 255, alpha}}) {}

void RowGradient::draw(SDL_Rect bounds, bool hovered, bool outlined, bool first, bool last) const {
    const int x = bounds.x + _inset, w = bounds.w - _inset;
    (hovered ? _hover : _normal).draw(x, bounds.y, w, bounds.h, ImageDrawMode::Blend);
    if (!outlined) return;
    _edge.draw(x, bounds.y, 1, bounds.h, ImageDrawMode::Blend);
    _edge.draw(x + w - 1, bounds.y, 1, bounds.h, ImageDrawMode::Blend);
    if (first) _edge.draw(x, bounds.y, w - 1, 1, ImageDrawMode::Blend);
    if (last) _edge.draw(x, bounds.y + bounds.h - 1, w - 1, 1, ImageDrawMode::Blend);
}
} // namespace HackerElite
