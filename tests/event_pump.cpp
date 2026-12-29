// SPDX-License-Identifier: GPL-3.0-or-later

#include "engine/event_pump.h"

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace HackerElite::Engine;

void require(bool result, const char *message) {
    if (!result) throw std::runtime_error(message);
}

void checkSDL(bool result) {
    require(result, SDL_GetError());
}

Uint32 SDLCALL signalWait(void *data, SDL_TimerID, Uint32) {
    SDL_PushEvent(static_cast<SDL_Event *>(data));
    return 0;
}

void exercisePump() {
    const auto type = SDL_RegisterEvents(1);
    require(type != 0, SDL_GetError());

    SDL_Event event{};
    SDL_SetError("stale diagnostic");
    require(waitForEvent(event, 0) == EventWait::TimedOut, "An empty timed wait confused a stale error with failure");

    static SDL_Event signal{};
    signal.type = type;
    checkSDL(SDL_AddTimer(10, signalWait, &signal) != 0);
    require(waitForEvent(event, std::nullopt) == EventWait::Received && event.type == type,
            "Untimed wait did not receive the wake event");
    // Finish the current SDL poll batch before queueing the next one.
    dispatchPendingEvents(event, [](const SDL_Event &) { return true; });

    for (int code = 1; code <= 4; ++code) {
        SDL_Event queued{};
        queued.type = type;
        queued.user.code = code;
        checkSDL(SDL_PushEvent(&queued));
    }
    require(waitForEvent(event, 0) == EventWait::Received, "Timed wait missed a queued event");
    std::vector<int> delivered;
    dispatchPendingEvents(event, [&](const SDL_Event &next) {
        require(next.type == type, "Unexpected queued event");
        delivered.push_back(next.user.code);
        return next.user.code != 2;
    });
    require(delivered == std::vector{1, 2}, "Dispatch did not stop after acceptance");
    require(waitForEvent(event, 0) == EventWait::Received, "Stopped dispatch removed pending input");
    dispatchPendingEvents(event, [&](const SDL_Event &next) {
        require(next.type == type, "Unexpected queued event");
        delivered.push_back(next.user.code);
        return true;
    });
    require(delivered == std::vector{1, 2, 3, 4}, "Dispatch skipped or reordered input");
    require(waitForEvent(event, 0) == EventWait::TimedOut, "Empty queue did not time out after dispatch");
}
} // namespace

int main(int, char **) {
    try {
        checkSDL(SDL_Init(SDL_INIT_EVENTS));
        const struct Lifetime {
            ~Lifetime() { SDL_Quit(); }
        } lifetime;
        exercisePump();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
