// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_render.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace HackerElite::Engine {

inline SDL_FPoint windowToCanvas(SDL_Renderer &renderer, SDL_FPoint position) {
    SDL_FPoint point{};
    if (!SDL_RenderCoordinatesFromWindow(&renderer, position.x, position.y, &point.x, &point.y))
        throw std::runtime_error(SDL_GetError());
    if (!std::isfinite(point.x) || !std::isfinite(point.y))
        throw std::invalid_argument("Invalid logical pointer coordinates");
    return point;
}

inline SDL_Point windowToCanvasPixel(SDL_Renderer &renderer, SDL_FPoint position) {
    const auto point = windowToCanvas(renderer, position);
    const auto pixel = [](float coordinate) {
        const double value = std::floor(coordinate);
        if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
            throw std::invalid_argument("Pointer coordinate exceeds the logical pixel range");
        return static_cast<int>(value);
    };
    return {pixel(point.x), pixel(point.y)};
}

inline bool insideLogicalCanvas(SDL_Renderer &renderer, SDL_Point point) {
    int width = 0, height = 0;
    SDL_RendererLogicalPresentation mode;
    if (!SDL_GetRenderLogicalPresentation(&renderer, &width, &height, &mode))
        throw std::runtime_error(SDL_GetError());
    return mode == SDL_LOGICAL_PRESENTATION_DISABLED ||
           (point.x >= 0 && point.y >= 0 && point.x < width && point.y < height);
}

} // namespace HackerElite::Engine
