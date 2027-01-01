// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_render.h>
#include <stdexcept>

namespace HackerElite {
class RenderState {
public:
    explicit RenderState(SDL_Renderer &renderer)
        : _renderer(renderer), _clipped(SDL_RenderClipEnabled(&renderer)) {
        check(SDL_GetRenderClipRect(&_renderer, &_clip));
        check(SDL_GetRenderDrawBlendMode(&_renderer, &_blend));
        check(SDL_GetRenderDrawColorFloat(&_renderer, &_r, &_g, &_b, &_a));
    }
    RenderState(const RenderState &) = delete;
    RenderState &operator=(const RenderState &) = delete;

    ~RenderState() {
        SDL_SetRenderClipRect(&_renderer, _clipped ? &_clip : nullptr);
        SDL_SetRenderDrawBlendMode(&_renderer, _blend);
        SDL_SetRenderDrawColorFloat(&_renderer, _r, _g, _b, _a);
    }

    void restoreClip() { check(SDL_SetRenderClipRect(&_renderer, _clipped ? &_clip : nullptr)); }

    bool within(SDL_Rect bounds) {
        SDL_Rect result = bounds;
        if (_clipped && !SDL_GetRectIntersection(&_clip, &bounds, &result))
            return false;
        check(SDL_SetRenderClipRect(&_renderer, &result));
        return true;
    }

private:
    static void check(bool ok) {
        if (!ok)
            throw std::runtime_error(SDL_GetError());
    }

    SDL_Renderer &_renderer;
    bool _clipped;
    SDL_Rect _clip{};
    SDL_BlendMode _blend;
    float _r, _g, _b, _a;
};
} // namespace HackerElite
