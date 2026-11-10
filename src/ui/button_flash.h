// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL_render.h>
#include <cstdint>
#include <optional>
#include <span>

namespace HackerElite {
// One phase for all visible targets on a screen. Bounds come from their views.
class ButtonFlash {
public:
    void draw(SDL_Renderer &renderer, std::span<const SDL_Rect> targets, std::uint32_t now);

private:
    std::optional<std::uint32_t> _cycleStart;
};
} // namespace HackerElite
