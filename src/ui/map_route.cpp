// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/map_route.h"
#include <cmath>
#include <stdexcept>
namespace HackerElite {
std::vector<SDL_FRect> mapRoutePixels(std::span<const SDL_Point> points, std::uint32_t pattern, unsigned factor) {
    if (!factor)
        throw std::invalid_argument("Map stipple factor must be positive");
    std::vector<SDL_FRect> pixels;
    unsigned phase = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        auto [x, y] = points[i - 1];
        const auto [endX, endY] = points[i];
        const int dx = std::abs(endX - x), dy = -std::abs(endY - y), sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
        int error = dx + dy;
        const bool steep = -dy > dx;
        // Walk from the submitted start, excluding the final endpoint. Pattern
        // phase continues across the strip; each sample covers two minor-axis pixels.
        while (x != endX || y != endY) {
            if (pattern & (1U << ((phase++ / factor) % 16)))
                pixels.push_back({static_cast<float>(x), static_cast<float>(y), steep ? 2.f : 1.f, steep ? 1.f : 2.f});
            const int twice = error * 2;
            if (twice >= dy) {
                error += dy;
                x += sx;
            }
            if (twice <= dx) {
                error += dx;
                y += sy;
            }
        }
    }
    return pixels;
}
} // namespace HackerElite
