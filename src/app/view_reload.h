// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL.h>
#include <utility>

namespace HackerElite {
class ViewReload {
public:
    enum class Action { Pass, Discard, Reload };

    Action input(const SDL_Event &event, SDL_WindowID window) {
        if (discardRetiredRelease(event, window)) return Action::Discard;
        return isShortcut(event, window) ? Action::Reload : Action::Pass;
    }

    bool discardRetiredRelease(const SDL_Event &event, SDL_WindowID window) {
        if ((event.type != SDL_EVENT_MOUSE_BUTTON_DOWN && event.type != SDL_EVENT_MOUSE_BUTTON_UP) ||
            event.button.windowID != window || event.button.button != SDL_BUTTON_LEFT) return false;
        _pointerDown = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        return std::exchange(_discardRelease, false) && !_pointerDown;
    }

    static bool isShortcut(const SDL_Event &event, SDL_WindowID window, SDL_Keycode key = SDLK_F5) {
        return key != SDLK_UNKNOWN && event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window &&
               event.key.key == key && !event.key.repeat;
    }

    bool pointerDown() const { return _pointerDown; }
    void published() { _discardRelease = _pointerDown; }

private:
    bool _pointerDown = false, _discardRelease = false;
};
} // namespace HackerElite
