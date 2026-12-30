// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "engine/pointer_coordinates.h"
#include "engine/view.h"
#include <SDL3/SDL_events.h>

namespace HackerElite::Engine {

enum class PointerPhase { Press, Move, Release };

class PointerInput {
public:
    explicit PointerInput(bool gestures) : _gestures(gestures) {}

    bool gestures() const { return _gestures; }

    std::optional<Input> route(PointerPhase phase, SDL_Point point, bool inside) {
        switch (phase) {
        case PointerPhase::Press:
            if (!_gestures || !inside) return {};
            _pressed = true;
            return Input{"press", {}, point.x, point.y};
        case PointerPhase::Move:
            if (!_gestures || !inside) return {};
            return Input{"move", {}, point.x, point.y};
        case PointerPhase::Release:
            if (!_gestures) {
                if (inside) return Input{"click", {}, point.x, point.y};
                return {};
            }
            if (!inside) return cancel();
            if (std::exchange(_pressed, false)) return Input{"click", {}, point.x, point.y};
            return {};
        }
        return {};
    }

    std::optional<Input> cancel() {
        if (std::exchange(_pressed, false)) return Input{"cancel"};
        return {};
    }

    std::optional<Input> fromWindow(SDL_Renderer &renderer, SDL_WindowID window, const SDL_Event &event) {
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && event.window.windowID == window)
            return cancel();

        PointerPhase phase;
        SDL_FPoint position;
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            if (!_gestures || event.motion.windowID != window) return {};
            phase = PointerPhase::Move;
            position = {event.motion.x, event.motion.y};
        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (event.button.windowID != window || event.button.button != SDL_BUTTON_LEFT) return {};
            phase = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? PointerPhase::Press : PointerPhase::Release;
            if (phase == PointerPhase::Press && !_gestures) return {};
            position = {event.button.x, event.button.y};
        } else {
            return {};
        }

        const auto point = windowToCanvasPixel(renderer, position);
        return route(phase, point, insideLogicalCanvas(renderer, point));
    }

private:
    bool _gestures;
    bool _pressed = false;
};

} // namespace HackerElite::Engine
