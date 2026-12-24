// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"
#include "ui/color.h"
#include <SDL3/SDL_rect.h>

namespace HackerElite::ViewArguments {
inline const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }

inline int number(const ScriptValue &value, int minimum, int maximum) {
    const auto n = std::get<std::int64_t>(value);
    if (n < minimum || n > maximum) throw std::runtime_error("View value outside supported range");
    return static_cast<int>(n);
}

inline int scaled(int size, int reference, int extent) {
    const float scale = static_cast<float>(extent) / reference;
    return static_cast<int>(size * static_cast<double>(scale));
}

inline Rgb packedColor(const ScriptValue &value) {
    const auto rgb = number(value, 0, 0xffffff);
    return {std::uint8_t(rgb >> 16), std::uint8_t(rgb >> 8), std::uint8_t(rgb)};
}

inline SDL_Rect region(std::span<const ScriptValue> args) {
    SDL_Rect area{number(args[0], 0, 1023), number(args[1], 0, 767),
                  number(args[2], 1, 1024), number(args[3], 1, 768)};
    if (area.x + area.w > 1024 || area.y + area.h > 768)
        throw std::runtime_error("Region exceeds the canvas");
    return area;
}
} // namespace HackerElite::ViewArguments
