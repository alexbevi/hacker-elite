// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_arguments.h"
#include <SDL3/SDL_render.h>
#include <algorithm>
#include <array>

namespace HackerElite {

class ProgressFills {
public:
    bool empty() const { return _colors.empty(); }

    ScriptHostFunction binding() {
        using enum ScriptKind;
        return {"progress_fill", {Integer, Number, Number, Number, Number, Number, Number, Number, Number},
            Nil, [this](auto values) -> ScriptValue {
                const auto width = ViewArguments::number(values[0], INT32_MIN, INT32_MAX);
                if (_colors.empty()) _firstWidth = width;
                if (width != std::int64_t(_firstWidth) + std::int64_t(_colors.size()))
                    throw std::runtime_error("Progress fills must use consecutive widths");
                _colors.push_back({color(values.subspan(1, 4)), color(values.subspan(5, 4))});
                return {};
            }};
    }

    static SDL_FColor color(std::span<const ScriptValue> values) {
        const auto channel = [](const ScriptValue &value) {
            const auto component = std::get<double>(value);
            if (!(component >= 0 && component <= 1)) throw std::runtime_error("Progress color out of range");
            return static_cast<float>(component);
        };
        return {channel(values[0]), channel(values[1]), channel(values[2]), channel(values[3])};
    }

    void draw(SDL_Renderer &renderer, const SDL_Rect &bounds, bool hovered) const {
        SDL_Rect viewport{};
        check(SDL_GetRenderViewport(&renderer, &viewport));
        const auto edge = std::int64_t(bounds.x) + bounds.w;
        const auto left = std::max<std::int64_t>(0, std::min<std::int64_t>(bounds.x, edge));
        const auto right = std::min<std::int64_t>(viewport.w, std::max<std::int64_t>(bounds.x, edge));
        if (right <= left) return;

        const auto offset = std::int64_t(bounds.w) - _firstWidth;
        const auto index = std::clamp(offset, std::int64_t{0}, std::int64_t(_colors.size() - 1));
        const auto &fill = _colors[index][hovered];
        check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND));
        check(SDL_SetRenderDrawColorFloat(&renderer, fill.r, fill.g, fill.b, fill.a));
        const SDL_FRect rectangle{float(left), float(bounds.y), float(right - left), float(bounds.h)};
        check(SDL_RenderFillRect(&renderer, &rectangle));
    }

private:
    static void check(bool ok) {
        if (!ok) throw std::runtime_error(SDL_GetError());
    }

    int _firstWidth = 0;
    std::vector<std::array<SDL_FColor, 2>> _colors;
};

} // namespace HackerElite
