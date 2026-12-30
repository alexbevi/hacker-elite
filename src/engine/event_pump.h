// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <optional>

namespace HackerElite::Engine {

enum class CloseEvent { Unrelated, Requested, OtherWindow };

inline CloseEvent classifyCloseEvent(const SDL_Event &event, SDL_WindowID window) {
    if (event.type == SDL_EVENT_QUIT)
        return CloseEvent::Requested;
    if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
        return event.window.windowID == window ? CloseEvent::Requested : CloseEvent::OtherWindow;
    return CloseEvent::Unrelated;
}

inline bool windowNeedsRedraw(const SDL_Event &event, SDL_WindowID window) {
    switch (event.type) {
    case SDL_EVENT_WINDOW_EXPOSED:
    case SDL_EVENT_WINDOW_SHOWN:
    case SDL_EVENT_WINDOW_RESTORED:
    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        return event.window.windowID == window;
    case SDL_EVENT_RENDER_TARGETS_RESET:
    case SDL_EVENT_RENDER_DEVICE_RESET:
        return event.render.windowID == window;
    default:
        return false;
    }
}

enum class EventWait { Received, TimedOut, Failed };

inline EventWait waitForEvent(SDL_Event &event, std::optional<int> timeout) {
    if (!timeout)
        return SDL_WaitEvent(&event) ? EventWait::Received : EventWait::Failed;

    SDL_ClearError();
    if (SDL_WaitEventTimeout(&event, *timeout))
        return EventWait::Received;
    return *SDL_GetError() ? EventWait::Failed : EventWait::TimedOut;
}

template<class Dispatch>
void dispatchPendingEvents(SDL_Event &event, Dispatch &&dispatch) {
    do {
        if (!dispatch(event))
            return;
    } while (SDL_PollEvent(&event));
}

} // namespace HackerElite::Engine
