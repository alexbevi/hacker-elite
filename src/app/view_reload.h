// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL.h>
#include <utility>

namespace HackerElite {
class ViewReload {
public:
    enum class Action { Pass, Discard, Reload };

    Action input(const SDL_Event &event, SDL_WindowID window) {
        if ((event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
            event.button.windowID == window && event.button.button == SDL_BUTTON_LEFT) {
            _pointerDown = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            if (std::exchange(_discardRelease, false) && !_pointerDown) return Action::Discard;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window && event.key.key == SDLK_F5 &&
            !event.key.repeat)
            return Action::Reload;
        return Action::Pass;
    }

    bool pointerDown() const { return _pointerDown; }
    void published() { _discardRelease = _pointerDown; }

private:
    bool _pointerDown = false, _discardRelease = false;
};
} // namespace HackerElite
