// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/map_route.h"
#include <cmath>
#include <stdexcept>
#include <vector>
namespace HackerElite {
void drawMapRoute(SDL_Renderer &renderer, std::span<const SDL_Point> points, std::uint32_t pattern,
                  MapRouteStyle style, std::optional<float> markerRadius) {
    if (!style.factor || style.visible > points.size() || style.prefix > style.visible)
        throw std::invalid_argument("Invalid route style");
    points = points.first(style.visible);
    std::vector<SDL_FRect> pixels;
    std::size_t split = 0;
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
            if (pattern & (1U << ((phase++ / style.factor) % 16)))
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
        if (i < style.prefix)
            split = pixels.size();
    }
    const auto color = [&](Rgb rgb) {
        if (!SDL_SetRenderDrawColor(&renderer, rgb.r, rgb.g, rgb.b, 255))
            throw std::runtime_error(SDL_GetError());
    };
    const auto draw = [&](std::span<const SDL_FRect> strip, Rgb rgb) {
        if (strip.empty()) return;
        color(rgb);
        if (!SDL_RenderFillRects(&renderer, strip.data(), static_cast<int>(strip.size())))
            throw std::runtime_error(SDL_GetError());
    };
    const std::span<const SDL_FRect> strip(pixels);
    draw(strip.first(split), style.base);
    draw(strip.subspan(split), style.accent);
    if (!markerRadius) return;

    const float radius = *markerRadius, side = 2 * radius + 1;
    color(style.base);
    for (std::size_t i = 0; i < points.size(); ++i) {
        if (i == style.prefix) color(style.accent);
        const SDL_FRect marker{points[i].x - radius, points[i].y - radius, side, side};
        if (!SDL_RenderFillRect(&renderer, &marker))
            throw std::runtime_error(SDL_GetError());
    }
}
} // namespace HackerElite
