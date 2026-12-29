// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <optional>

namespace HackerElite::Engine {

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
