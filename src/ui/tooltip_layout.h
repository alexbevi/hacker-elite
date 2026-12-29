// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL_rect.h>
#include <cstdint>

namespace HackerElite {
struct TooltipLayout {
    SDL_Rect bounds;
    int horizontalPadding, verticalPadding;
    int legacyBaseline, legacySpacing;
    std::uint32_t millisecondsPerGrapheme;
};
}
