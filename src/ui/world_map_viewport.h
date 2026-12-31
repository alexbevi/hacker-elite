// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_point.h"
#include <SDL3/SDL_rect.h>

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

} // namespace HackerElite
