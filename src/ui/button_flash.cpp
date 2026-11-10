// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/button_flash.h"
#include <array>
#include <cmath>
#include <stdexcept>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void drawHalo(SDL_Renderer &renderer, SDL_Rect rect, float intensity) {
    constexpr float border = 3;
    constexpr SDL_FColor dark{0, 0, 0, .85f};
    const SDL_FColor bright{intensity, intensity, intensity * .5f, .85f};
    const float l = static_cast<float>(rect.x), t = static_cast<float>(rect.y);
    const float r = l + rect.w, b = t + rect.h;
    const std::array<SDL_Vertex, 12> vertices{{
        {{l, t}, bright, {}},
        {{r, t}, bright, {}},
        {{r, b}, bright, {}},
        {{l, b}, bright, {}},
        {{l, t - border}, dark, {}},
        {{r, t - border}, dark, {}},
        {{r + border, t}, dark, {}},
        {{r + border, b}, dark, {}},
        {{r, b + border}, dark, {}},
        {{l, b + border}, dark, {}},
        {{l - border, b}, dark, {}},
        {{l - border, t}, dark, {}},
    }};
    constexpr std::array indices{
        4, 5, 1, 4, 1, 0, 6, 7, 2, 6, 2, 1, 8, 9, 3, 8, 3, 2, 10, 11, 0, 10, 0, 3, 4, 0, 11, 5, 6, 1, 7, 8, 2, 9, 10, 3,
    };
    check(SDL_RenderGeometry(&renderer, nullptr, vertices.data(), static_cast<int>(vertices.size()), indices.data(),
                             static_cast<int>(indices.size())));
}
} // namespace

void ButtonFlash::draw(SDL_Renderer &renderer, std::span<const SDL_Rect> targets, std::uint32_t now) {
    if (targets.empty())
        return;
    constexpr std::uint32_t period = 2000;
    const auto elapsed = _cycleStart ? now - *_cycleStart : period;
    // Native restarts its shared deadline on the first draw after expiry.
    if (elapsed >= period)
        _cycleStart = now;
    const float intensity = elapsed >= period ? 0.f : 1.f - std::abs(static_cast<float>(elapsed) - 1000.f) / 1000.f;
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
    struct RestoreBlend {
        SDL_Renderer &renderer;
        SDL_BlendMode mode;
        ~RestoreBlend() { SDL_SetRenderDrawBlendMode(&renderer, mode); }
    } restore{renderer, blend};
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND));
    for (const auto bounds : targets)
        if (bounds.w > 0 && bounds.h > 0)
            drawHalo(renderer, bounds, intensity);
}
} // namespace HackerElite
