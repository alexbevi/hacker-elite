// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_point.h"
#include "resources/resources.h"
#include "ui/image_texture.h"

namespace HackerElite {
// Transient UI state. The map owner retains this value across mode changes and
// does not call pan while hidden/paused. It contains no session or rule ownership.
class WorldMapViewport {
public:
    explicit WorldMapViewport(int screenWidth);
    SDL_Rect bounds() const { return _bounds; }
    float zoom() const { return _zoom; }
    SDL_FPoint scroll() const { return _scroll; }
    void setZoom(float zoom);
    void scrollBy(float x, float y);
    bool pan(SDL_Point pointer, std::uint32_t now);
    SDL_Point project(WorldPoint location) const;
    SDL_Point scaledSize() const;
    SDL_Point imageOrigin() const;

private:
    SDL_Rect _bounds;
    float _zoom = 1;
    SDL_FPoint _scroll{0, 0};
    std::uint32_t _lastPan = 0;
};

class WorldMapViewportView {
public:
    // Main thread. Renderer outlives the view. Only the selected large-map image
    // is loaded; owned pixels support later zoom preparation without resource I/O.
    WorldMapViewportView(SDL_Renderer &renderer, const Resources &resources, bool defcon,
                         const WorldMapViewport &viewport);
    // Prepare a candidate camera before assigning it to the live map. Allocation
    // failure retains the preceding texture; panning alone needs no preparation.
    void prepare(const WorldMapViewport &viewport);
    void draw(const WorldMapViewport &viewport) const;

private:
    SDL_Renderer *_renderer;
    Image _source;
    SDL_Point _size{0, 0};
    std::unique_ptr<ImageTexture> _image;
};
} // namespace HackerElite
