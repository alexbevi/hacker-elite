// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/world_map_viewport.h"
#include "resources/detail.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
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
int panEdge(int extent, double fraction) {
    const auto rounded = static_cast<int>(extent * fraction);
    // x87 truncates the wider product of a stored double. Correct a double
    // product rounded up to an integer, including where long double is double.
    return rounded - (std::fma(double(extent), fraction, -double(rounded)) < 0 ? 1 : 0);
}
Image mapImage(const Resources &resources, bool defcon) {
    const auto key = defcon ? "graphics/worldmaplarge_defcon.tif" : "graphics/worldmaplarge.tif";
    auto image = decodeTiff(resources.read(key), key);
    image.setAlpha(1);
    return image;
}
} // namespace
WorldMapViewport::WorldMapViewport(int screenWidth) {
    if (screenWidth <= 46)
        throw std::invalid_argument("Expanded map screen is too small");
    const int width = screenWidth - 46;
    const int height = static_cast<int>(static_cast<long double>(width) / 595 * 316);
    Detail::imageByteCount(width, height, "Expanded map");
    Detail::imageByteCount(width * 4, height * 4, "Expanded map at maximum zoom");
    _bounds = {23, 50, width, height};
}
void WorldMapViewport::setZoom(float value) {
    finite(value);
    const auto next = std::clamp(value, 1.f, 4.f);
    const auto shift = (1.0L / _zoom - 1.0L / next) * 0.5L;
    _scroll = {clampScroll(_scroll.x + shift, next), clampScroll(_scroll.y + shift, next)};
    _zoom = next;
}
void WorldMapViewport::scrollBy(float x, float y) {
    finite(x);
    finite(y);
    _scroll = {clampScroll(static_cast<long double>(_scroll.x) + x, _zoom),
               clampScroll(static_cast<long double>(_scroll.y) + y, _zoom)};
}
bool WorldMapViewport::pan(SDL_Point pointer, std::uint32_t now) {
    if (now - _lastPan <= 20 || pointer.x < _bounds.x || pointer.x > _bounds.x + _bounds.w || pointer.y < _bounds.y ||
        pointer.y > _bounds.y + _bounds.h)
        return false;
    const int x = static_cast<int>(pointer.x - _bounds.x - _bounds.w * 0.5f);
    const int y = static_cast<int>(pointer.y - _bounds.y - _bounds.h * 0.5f);
    const int edgeX = panEdge(_bounds.w, 0.42), edgeY = panEdge(_bounds.h, 0.4);
    const auto delta = [](int value, int edge) {
        return value > edge ? (value - edge) / 3500.f : value < -edge ? (value + edge) / 3500.f : 0.f;
    };
    const auto previous = _scroll;
    scrollBy(delta(x, edgeX), delta(y, edgeY));
    _lastPan = now;
    return previous.x != _scroll.x || previous.y != _scroll.y;
}
SDL_Point WorldMapViewport::project(WorldPoint location) const {
    if (location.x < 0 || location.x >= 594 || location.y < 0 || location.y >= 315)
        throw std::invalid_argument("Map location is outside virtual coordinates");
    const auto coordinate = [&](int value, int virtualSize, int extent, float scroll) {
        // GetScaledX/Y store this product as float before subtracting the wider scroll offset.
        const float scaled = static_cast<long double>(value) / virtualSize * extent * _zoom;
        return static_cast<int>(scaled - static_cast<long double>(extent) * scroll * _zoom);
    };
    return {_bounds.x + coordinate(location.x, 594, _bounds.w, _scroll.x),
            _bounds.y + coordinate(location.y, 315, _bounds.h, _scroll.y)};
}
SDL_Point WorldMapViewport::scaledSize() const {
    return {static_cast<int>(_bounds.w * _zoom), static_cast<int>(_bounds.h * _zoom)};
}
SDL_Point WorldMapViewport::imageOrigin() const {
    const auto size = scaledSize();
    return {std::clamp(static_cast<int>(_bounds.w * _scroll.x * _zoom), 0, size.x - _bounds.w),
            std::clamp(static_cast<int>(_bounds.h * _scroll.y * _zoom), 0, size.y - _bounds.h)};
}
WorldMapViewportView::WorldMapViewportView(SDL_Renderer &renderer, const Resources &resources, bool defcon,
                                           const WorldMapViewport &viewport)
    : _renderer(&renderer), _source(mapImage(resources, defcon)) {
    prepare(viewport);
}
void WorldMapViewportView::prepare(const WorldMapViewport &viewport) {
    const auto next = viewport.scaledSize();
    if (_image && next.x == _size.x && next.y == _size.y)
        return;
    auto image = std::make_unique<ImageTexture>(*_renderer, _source.scaled(next.x, next.y));
    _image = std::move(image);
    _size = next;
}
void WorldMapViewportView::draw(const WorldMapViewport &viewport) const {
    const auto size = viewport.scaledSize();
    if (!_image || size.x != _size.x || size.y != _size.y)
        throw std::logic_error("Map camera must be prepared before drawing");
    const auto bounds = viewport.bounds();
    SDL_Rect clip = bounds, previous{};
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    check(SDL_GetRenderClipRect(_renderer, &previous));
    if (clipped && !SDL_GetRectIntersection(&bounds, &previous, &clip))
        return;
    SDL_BlendMode blend;
    float r, g, b, a;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    check(SDL_GetRenderDrawColorFloat(_renderer, &r, &g, &b, &a));
    struct Restore {
        SDL_Renderer *renderer;
        SDL_Rect clip;
        bool clipped;
        SDL_BlendMode blend;
        float r, g, b, a;
        ~Restore() {
            SDL_SetRenderClipRect(renderer, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(renderer, blend);
            SDL_SetRenderDrawColorFloat(renderer, r, g, b, a);
        }
    } restore{_renderer, previous, clipped, blend, r, g, b, a};
    check(SDL_SetRenderClipRect(_renderer, &clip));
    const auto origin = viewport.imageOrigin();
    _image->draw(bounds.x - origin.x, bounds.y - origin.y, ImageDrawMode::Opaque);
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, 81, 138, 215, 255));
    const SDL_FRect border{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
    check(SDL_RenderRect(_renderer, &border));
}
} // namespace HackerElite
