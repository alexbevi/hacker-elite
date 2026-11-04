// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"
#include "ui/image_texture.h"
#include "ui/theme.h"
#include <map>

namespace HackerElite {
// Shared opposed-corner gradient used by themed controls and the fixed CPU scale.
Image makeButtonBackground(int width, int height, ThemeColor a, ThemeColor b);

class ButtonBackgrounds {
public:
    // Renderer outlives the cache; theme colors are snapshotted.
    ButtonBackgrounds(SDL_Renderer &renderer, const Theme &theme);
    void panel(SDL_Rect bounds);
    void button(SDL_Rect bounds, ButtonState state);

private:
    void background(SDL_Rect bounds, int palette);
    SDL_Renderer *_renderer;
    std::array<std::array<ThemeColor, 2>, 4> _palettes;
    std::map<std::array<int, 3>, std::unique_ptr<ImageTexture>> _backgrounds;
};
} // namespace HackerElite
