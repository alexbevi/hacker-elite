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
        _gesture = Gesture::Pressed;
    }
    void pickUp() {
        _gesture = Gesture::Idle;
        _following = true;
    }
    template<class Accept>
    void motion(SDL_Point pointer, Accept accept) {
        if (!clickPending() || (pointer.x == _press.x && pointer.y == _press.y)) return;
        if (accept()) {
            _following = false;
            _gesture = Gesture::Dragging;
        } else {
            _gesture = Gesture::Ignored;
        }
    }
    bool release() {
        return std::exchange(_gesture, Gesture::Idle) == Gesture::Dragging;
    }
    bool clickPending() const { return _gesture == Gesture::Pressed; }
    bool dragging() const { return _gesture == Gesture::Dragging; }
    bool capturing() const { return _gesture != Gesture::Idle; }
    std::optional<SDL_Point> destination(std::optional<SDL_Point> pointer, bool enabled) const {
        if (!pointer || !enabled)
            return {};
        if (dragging())
            return SDL_Point{pointer->x - _offset.x, pointer->y - _offset.y};
        if (_following)
            return SDL_Point{pointer->x + 3, pointer->y};
        return {};
    }

private:
    enum class Gesture { Idle, Pressed, Dragging, Ignored };
    SDL_Point _press{}, _offset{};
    Gesture _gesture = Gesture::Idle;
    bool _following = false;
};
} // namespace HackerElite
