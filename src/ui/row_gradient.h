// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/image_texture.h"
#include <array>

namespace HackerElite {
class RowGradient {
public:
    using Color = std::array<float, 3>;
    RowGradient(SDL_Renderer &renderer, int width, int inset, Color left, Color right, Color hover, std::uint8_t alpha);
    void draw(SDL_Rect bounds, bool hovered, bool outlined, bool first, bool last) const;

private:
    int _inset;
    ImageTexture _normal, _hover, _edge;
};
} // namespace HackerElite
