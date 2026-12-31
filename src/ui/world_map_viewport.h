// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_point.h"
#include "ui/image_texture.h"

namespace HackerElite {
// Transient viewport geometry. The map owner retains it across mode changes.
class WorldMapViewport {
public:
    struct Settings {
        SDL_Point worldExtent;
        float minZoom, maxZoom;
    };

    WorldMapViewport(SDL_Rect bounds, Settings settings);
    SDL_Rect bounds() const { return _bounds; }
    const Settings &settings() const { return _settings; }
    void restoreView(const WorldMapViewport &previous);
    float zoom() const { return _zoom; }
    SDL_FPoint scroll() const { return _scroll; }
    void setZoom(float zoom);
    bool scrollBy(float x, float y);
    SDL_Point project(WorldPoint location) const;
    SDL_Point projectUnzoomed(WorldPoint location) const;
    SDL_Point scaledSize() const;
    SDL_Point imageOrigin() const;

private:
    SDL_Point project(WorldPoint location, float zoom, SDL_FPoint scroll) const;
    SDL_Rect _bounds;
    Settings _settings;
    float _zoom = 1;
    SDL_FPoint _scroll{0, 0};
};

class WorldMapViewportView {
public:
    // Main thread. Renderer outlives the view. Only the selected large-map image
    // is loaded; owned pixels support later zoom preparation without resource I/O.
    WorldMapViewportView(SDL_Renderer &renderer, Image source, const WorldMapViewport &viewport);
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
