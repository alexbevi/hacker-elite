// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/map_route.h"
#include <cmath>
#include <stdexcept>
#include <vector>
namespace HackerElite {
void drawMapRoute(SDL_Renderer &renderer, std::span<const SDL_Point> points, std::uint32_t pattern,
                  unsigned factor, std::optional<std::size_t> traceBoundary) {
    if (!factor)
        throw std::invalid_argument("Map stipple factor must be positive");
    std::vector<SDL_FRect> pixels;
    std::size_t white = 0;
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
        if (!traceBoundary || i <= *traceBoundary)
            white = pixels.size();
    }
    const auto draw = [&](std::span<const SDL_FRect> strip, Uint8 greenBlue) {
        if (strip.empty()) return;
        if (!SDL_SetRenderDrawColor(&renderer, 255, greenBlue, greenBlue, 255) ||
            !SDL_RenderFillRects(&renderer, strip.data(), static_cast<int>(strip.size())))
            throw std::runtime_error(SDL_GetError());
    };
    const std::span<const SDL_FRect> strip(pixels);
    draw(strip.first(white), 255);
    draw(strip.subspan(white), 0);
}
} // namespace HackerElite
