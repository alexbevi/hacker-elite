// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_viewport.h"
#include "resources/detail.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <stdexcept>

namespace HackerElite {
namespace {
void finite(float value) {
    if (!std::isfinite(value))
        throw std::invalid_argument("Map camera values must be finite");
}
float clampScroll(long double value, float zoom) {
    auto stored = static_cast<float>(value);
    const long double visible = 1.0L / zoom;
    if (value < 0)
        stored = 0;
    // Native upper-bound comparison reloads the stored float offset.
    if (stored + visible > 1)
        stored = static_cast<float>(1 - visible);
    return stored;
}
} // namespace
WorldMapViewport::WorldMapViewport(SDL_Rect bounds, Settings settings) : _bounds(bounds), _settings(settings) {
    if (settings.worldExtent.x <= 0 || settings.worldExtent.y <= 0)
        throw std::invalid_argument("Invalid expanded map world extent");
    finite(settings.minZoom);
    finite(settings.maxZoom);
    if (settings.minZoom < 1.f || settings.maxZoom <= settings.minZoom)
        throw std::invalid_argument("Invalid expanded map zoom range");

    const double maxWidth = bounds.w * settings.maxZoom, maxHeight = bounds.h * settings.maxZoom;
    if (bounds.x < 0 || bounds.y < 0 || bounds.w < 2 || bounds.h < 2 ||
        bounds.x + maxWidth > INT_MAX || bounds.y + maxHeight > INT_MAX)
        throw std::invalid_argument("Invalid expanded map bounds");
    Detail::imageByteCount(static_cast<int>(maxWidth), static_cast<int>(maxHeight), "Expanded map at maximum zoom");
    setZoom(settings.minZoom);
}
void WorldMapViewport::restoreView(const WorldMapViewport &previous) {
    _zoom = previous._zoom;
    _scroll = previous._scroll;
    if (_zoom < _settings.minZoom || _zoom > _settings.maxZoom)
        setZoom(_zoom);
}
void WorldMapViewport::setZoom(float value) {
    finite(value);
    const auto next = std::clamp(value, _settings.minZoom, _settings.maxZoom);
    const auto shift = (1.0L / _zoom - 1.0L / next) * 0.5L;
    _scroll = {clampScroll(_scroll.x + shift, next), clampScroll(_scroll.y + shift, next)};
    _zoom = next;
}
bool WorldMapViewport::scrollBy(float x, float y) {
    finite(x);
    finite(y);
    const auto previous = _scroll;
    _scroll = {clampScroll(static_cast<long double>(_scroll.x) + x, _zoom),
               clampScroll(static_cast<long double>(_scroll.y) + y, _zoom)};
    return previous.x != _scroll.x || previous.y != _scroll.y;
}
SDL_Point WorldMapViewport::project(WorldPoint location) const {
    return project(location, _zoom, _scroll);
}
SDL_Point WorldMapViewport::projectUnzoomed(WorldPoint location) const {
    return project(location, 1.f, {});
}
SDL_Point WorldMapViewport::project(WorldPoint location, float zoom, SDL_FPoint scroll) const {
    if (location.x < 0 || location.x >= _settings.worldExtent.x ||
        location.y < 0 || location.y >= _settings.worldExtent.y)
        throw std::invalid_argument("Map location is outside virtual coordinates");
    const auto coordinate = [&](int value, int virtualSize, int extent, float offset) {
        // GetScaledX/Y store this product as float before subtracting the wider scroll offset.
        const float scaled = static_cast<long double>(value) / virtualSize * extent * zoom;
        return static_cast<int>(scaled - static_cast<long double>(extent) * offset * zoom);
    };
    return {_bounds.x + coordinate(location.x, _settings.worldExtent.x, _bounds.w, scroll.x),
            _bounds.y + coordinate(location.y, _settings.worldExtent.y, _bounds.h, scroll.y)};
}
SDL_Point WorldMapViewport::scaledSize() const {
    return {static_cast<int>(_bounds.w * _zoom), static_cast<int>(_bounds.h * _zoom)};
}
SDL_Point WorldMapViewport::imageOrigin() const {
    const auto size = scaledSize();
    return {std::clamp(static_cast<int>(_bounds.w * _scroll.x * _zoom), 0, size.x - _bounds.w),
            std::clamp(static_cast<int>(_bounds.h * _scroll.y * _zoom), 0, size.y - _bounds.h)};
}
} // namespace HackerElite
