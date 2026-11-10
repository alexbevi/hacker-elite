// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL_rect.h>
#include <optional>
#include <utility>

namespace HackerElite {
// The task view validates its handle and applies the returned origin
// to its controls.
class TaskWindowMovement {
public:
    void press(SDL_Point pointer, SDL_Point origin) {
        _press = pointer;
        _offset = {pointer.x - origin.x, pointer.y - origin.y};
    }
    void pickUp() {
        _press.reset();
        _following = true;
        _dragging = false;
    }
    bool motion(SDL_Point pointer) {
        if (!_press || (pointer.x == _press->x && pointer.y == _press->y))
            return false;
        _press.reset();
        _following = false;
        _dragging = true;
        return true;
    }
    bool release() {
        _press.reset();
        return std::exchange(_dragging, false);
    }
    bool dragging() const { return _dragging; }
    bool capturing() const { return _dragging || _press.has_value(); }
    std::optional<SDL_Point> destination(std::optional<SDL_Point> pointer, bool enabled) const {
        if (!pointer || !enabled)
            return {};
        if (_dragging)
            return SDL_Point{pointer->x - _offset.x, pointer->y - _offset.y};
        if (_following)
            return SDL_Point{pointer->x + 3, pointer->y};
        return {};
    }

private:
    std::optional<SDL_Point> _press;
    SDL_Point _offset{};
    bool _following = false, _dragging = false;
};
} // namespace HackerElite
