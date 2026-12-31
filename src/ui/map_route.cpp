// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/map_route.h"
#include <cmath>
#include <stdexcept>
#include <vector>
namespace HackerElite {
namespace {
template <typename Plot>
void walkSegment(SDL_Point from, SDL_Point to, Plot plot) {
    auto [x, y] = from;
    const auto [endX, endY] = to;
    const int dx = std::abs(endX - x), dy = -std::abs(endY - y);
    const int sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
    int error = dx + dy;
    const bool steep = -dy > dx;
    while (x != endX || y != endY) {
        plot(x, y, steep);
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
} // namespace

std::vector<SDL_Point> rasterizePath(std::span<const SDL_Point> vertices) {
    std::vector<SDL_Point> samples;
    for (std::size_t i = 1; i < vertices.size(); ++i)
        walkSegment(vertices[i - 1], vertices[i], [&](int x, int y, bool) { samples.push_back({x, y}); });
    if (!vertices.empty())
        samples.push_back(vertices.back());
    return samples;
}

void drawStippledPoints(SDL_Renderer &renderer, std::span<const SDL_Point> samples, SDL_Point origin,
                        unsigned pattern, Rgb color) {
    std::array<SDL_FPoint, 64> batch;
    int count = 0;
    const auto flush = [&] {
        if (count && !SDL_RenderPoints(&renderer, batch.data(), count))
            throw std::runtime_error(SDL_GetError());
        count = 0;
    };
    if (!SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255))
        throw std::runtime_error(SDL_GetError());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (!(pattern & (1U << (i % 16))))
            continue;
        batch[count++] = {float(origin.x + samples[i].x), float(origin.y + samples[i].y)};
        if (count == static_cast<int>(batch.size()))
            flush();
    }
    flush();
}

void drawMapRoute(SDL_Renderer &renderer, std::span<const SDL_Point> points, std::uint32_t pattern,
                  MapRouteStyle style, std::optional<float> markerRadius) {
    if (!style.factor || style.visible > points.size() || style.prefix > style.visible)
        throw std::invalid_argument("Invalid route style");
    points = points.first(style.visible);
    std::vector<SDL_FRect> pixels;
    std::size_t split = 0;
    unsigned phase = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        // Phase continues across segments; each sample covers two minor-axis pixels.
        walkSegment(points[i - 1], points[i], [&](int x, int y, bool steep) {
            if (pattern & (1U << ((phase++ / style.factor) % 16)))
                pixels.push_back({float(x), float(y), steep ? 2.f : 1.f, steep ? 1.f : 2.f});
        });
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
