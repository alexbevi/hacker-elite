// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <stdexcept>

namespace HackerElite {
class RestoreClip {
public:
    explicit RestoreClip(SDL_Renderer *renderer)
        : _renderer(renderer), _enabled(SDL_RenderClipEnabled(renderer)) {
        if (!SDL_GetRenderClipRect(_renderer, &_bounds))
            throw std::runtime_error(SDL_GetError());
    }
    RestoreClip(const RestoreClip &) = delete;
    RestoreClip &operator=(const RestoreClip &) = delete;

    ~RestoreClip() { SDL_SetRenderClipRect(_renderer, previous()); }

    const SDL_Rect *previous() const { return _enabled ? &_bounds : nullptr; }

    bool intersect(SDL_Rect &bounds) const {
        return !_enabled || SDL_GetRectIntersection(&bounds, &_bounds, &bounds);
    }

private:
    SDL_Renderer *_renderer;
    bool _enabled;
    SDL_Rect _bounds{};
};
} // namespace HackerElite
