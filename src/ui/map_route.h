// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <SDL3/SDL_render.h>
#include <array>
#include <cstdint>
#include <optional>
#include <span>


namespace HackerElite {
struct MapAnimation {
    unsigned phase = 0;
    std::uint32_t boundary = 0;
};
inline constexpr std::array mapRoutePatterns{0x1111U, 0x1111U, 0x2222U, 0x2222U, 0x4444U, 0x4444U, 0x8888U, 0x8888U};
// Two-pixel strip with a shared stipple phase. Segments starting at the boundary or later are red.
void drawMapRoute(SDL_Renderer &renderer, std::span<const SDL_Point> points, std::uint32_t pattern,
                  unsigned factor, std::optional<std::size_t> traceBoundary = {});
} // namespace HackerElite
