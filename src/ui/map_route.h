// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <SDL3/SDL_rect.h>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace HackerElite {
struct MapAnimation {
    unsigned phase = 0;
    std::uint32_t boundary = 0;
};
inline constexpr std::array mapRoutePatterns{0x1111U, 0x1111U, 0x2222U, 0x2222U, 0x4444U, 0x4444U, 0x8888U, 0x8888U};
// Two-pixel strip, excluding each final endpoint. Pattern phase spans segments.
std::vector<SDL_FRect> mapRoutePixels(std::span<const SDL_Point> points, std::uint32_t pattern, unsigned factor);
} // namespace HackerElite
