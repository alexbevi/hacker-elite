// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/color.h"
#include <SDL3/SDL_render.h>
#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace HackerElite {
struct MapAnimation {
    unsigned phase = 0;
    std::uint32_t boundary = 0;
};
inline constexpr std::array mapRoutePatterns{0x1111U, 0x1111U, 0x2222U, 0x2222U, 0x4444U, 0x4444U, 0x8888U, 0x8888U};
struct MapRouteStyle {
    std::size_t visible, prefix;
    Rgb base, accent;
    unsigned factor;
};
// Include the final path endpoint, with one sample per shared vertex.
std::vector<SDL_Point> rasterizePath(std::span<const SDL_Point> vertices);
void drawStippledPoints(SDL_Renderer &renderer, std::span<const SDL_Point> samples, SDL_Point origin,
                        unsigned pattern, Rgb color);
void drawMapRoute(SDL_Renderer &renderer, std::span<const SDL_Point> points, std::uint32_t pattern,
                  MapRouteStyle style, std::optional<float> markerRadius = {});
} // namespace HackerElite
