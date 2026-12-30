// SPDX-License-Identifier: GPL-3.0-or-later

#include "engine/event_pump.h"
#include "engine/pointer_coordinates.h"
#include "engine/pointer_input.h"
#include "engine/presentation_deadlines.h"
#include "engine/sdl_display.h"

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_timer.h>
#include <iostream>
#include <limits>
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

void exercisePresentationDeadlines() {
    PresentationDeadlines deadlines(3);
    deadlines.schedule(100, 50);
    deadlines.schedule(100, 20);
    deadlines.schedule(100, 10);
    require(!deadlines.canSchedule(1), "A full deadline queue accepted another delay");
    require(deadlines.nextWakeDelay(100) == 11 && deadlines.nextWakeDelay(110) == 1 &&
            !deadlines.takeDue(110), "The wake policy did not preserve strict timer expiry");
    require(deadlines.takeDue(121) == 120 && deadlines.takeDue(121) == 110 && !deadlines.takeDue(121),
            "Due timers did not follow registration order past a pending timer");
    require(!deadlines.takeDue(150) && deadlines.takeDue(151) == 150 && !deadlines.nextWakeDelay(151),
            "The outstanding timer did not expire exactly once");

    constexpr auto maxTick = std::numeric_limits<std::uint32_t>::max();
    deadlines.schedule(maxTick - 2, 3);
    require(deadlines.nextWakeDelay(maxTick) == 2 && !deadlines.takeDue(maxTick) &&
            deadlines.nextWakeDelay(0) == 1 && !deadlines.takeDue(0) && deadlines.takeDue(1) == 0,
            "Timer expiry changed across a clock wrap");

    constexpr auto maxDelay = std::numeric_limits<std::int32_t>::max();
    require(!deadlines.canSchedule(0) && !deadlines.canSchedule(-1) &&
            !deadlines.canSchedule(std::int64_t{maxDelay} + 1) && deadlines.canSchedule(maxDelay),
            "Deadline delays must fit the positive clock half-range");
    deadlines.schedule(200, maxDelay);
    require(deadlines.nextWakeDelay(200) == maxDelay, "A maximum delay overflowed the SDL timeout");
    PresentationDeadlines other(1);
    other.schedule(200, 1);
    deadlines.clear();
    require(!deadlines.takeDue(200u + maxDelay + 1u) && other.takeDue(202) == 201,
            "Cancelling an owner's timers did not keep another owner's deadline");
}

void exercisePointerCoordinates() {
    const SdlDisplay display("Pointer contract", 100, 60, SDL_WINDOW_HIDDEN, SdlDisplay::Canvas{64, 48});
    auto &renderer = *display.renderer();

    const auto centre = windowToCanvasPixel(renderer, {50, 30});
    require(centre.x == 32 && centre.y == 24 && insideLogicalCanvas(renderer, centre),
            "Window centre missed the logical canvas centre");
    const auto left = windowToCanvasPixel(renderer, {9.5f, 30});
    require(left.x == -1 && !insideLogicalCanvas(renderer, left), "A letterbox fraction reached the first column");
    const auto first = windowToCanvasPixel(renderer, {10.5f, 30});
    require(first.x == 0 && insideLogicalCanvas(renderer, first), "The first logical column missed");
    const auto right = windowToCanvasPixel(renderer, {90, 30});
    require(right.x == 64 && !insideLogicalCanvas(renderer, right), "The right edge reached the canvas");

    checkSDL(SDL_SetRenderLogicalPresentation(&renderer, 100, 60, SDL_LOGICAL_PRESENTATION_DISABLED));
    const auto unscaled = windowToCanvasPixel(renderer, {10.5f, 30});
    require(unscaled.x == 10 && unscaled.y == 30 && insideLogicalCanvas(renderer, unscaled),
            "Disabled logical presentation changed the window coordinates");
}

void exercisePointerInput() {
    const SdlDisplay display("Pointer input contract", 100, 60, SDL_WINDOW_HIDDEN, SdlDisplay::Canvas{64, 48});
    const auto window = SDL_GetWindowID(display.window());
    auto &renderer = *display.renderer();
    PointerInput gestures(true);
    PointerInput legacy(false);

    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    event.button.windowID = window;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = 9.5f;
    event.button.y = 30;
    require(!gestures.fromWindow(renderer, window, event), "A press began in the letterbox");
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.x = 50;
    require(!gestures.fromWindow(renderer, window, event), "Release after an outside press reached the view");
    const auto click = legacy.fromWindow(renderer, window, event);
    require(click && click->kind == "click" && click->x == 32, "Legacy left release changed");

    event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    const auto press = gestures.fromWindow(renderer, window, event);
    require(press && press->kind == "press" && press->x == 32 && press->y == 24, "Missing logical press");
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = window;
    event.motion.x = 55;
    event.motion.y = 35;
    const auto move = gestures.fromWindow(renderer, window, event);
    require(move && move->kind == "move" && move->x == 36 && move->y == 28, "Missing logical motion");
    require(!legacy.fromWindow(renderer, window, event), "Legacy entry received pointer motion");
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event.window.windowID = window + 1;
    require(!gestures.fromWindow(renderer, window, event), "Another window interrupted the gesture");
    event.window.windowID = window;
    const auto cancel = gestures.fromWindow(renderer, window, event);
    require(cancel && cancel->kind == "cancel", "Focus loss did not cancel the press");
    require(!gestures.fromWindow(renderer, window, event), "Focus loss delivered cancellation twice");
}

void exerciseWindowRedraw() {
    constexpr SDL_WindowID window = 1;
    SDL_Event event{};
    event.type = SDL_EVENT_WINDOW_EXPOSED;
    event.window.windowID = window;
    require(windowNeedsRedraw(event, window), "Exposure did not request a frame");
    require(!windowNeedsRedraw(event, window + 1), "Exposure of another window requested a frame");
    event.type = SDL_EVENT_RENDER_TARGETS_RESET;
    event.render.windowID = window;
    require(windowNeedsRedraw(event, window), "Renderer reset did not request a frame");
    event.type = SDL_EVENT_CLIPBOARD_UPDATE;
    require(!windowNeedsRedraw(event, window), "Unrelated input required a frame");
}

void exerciseCloseRequests() {
    constexpr SDL_WindowID window = 1;
    SDL_Event close{};
    close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    close.window.windowID = 2;
    require(classifyCloseEvent(close, window) == CloseEvent::OtherWindow, "Unexpected classification for another window's close");
    checkSDL(SDL_PushEvent(&close));
    close.window.windowID = window;
    checkSDL(SDL_PushEvent(&close));
    checkSDL(SDL_PushEvent(&close));
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    checkSDL(SDL_PushEvent(&quit));

    SDL_Event event{};
    require(waitForEvent(event, 0) == EventWait::Received, "Missing close batch");
    int attempts = 0;
    dispatchPendingEvents(event, [&](const SDL_Event &next) {
        if (classifyCloseEvent(next, window) != CloseEvent::Requested) return true;
        require(next.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED, "Quit reached a closed application");
        return ++attempts < 2;
    });
    require(attempts == 2, "A rejected close prevented a second attempt");
    require(waitForEvent(event, 0) == EventWait::Received && event.type == SDL_EVENT_QUIT &&
            classifyCloseEvent(event, window) == CloseEvent::Requested,
            "Acceptance consumed a later process quit or quit required a matching window");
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
        exercisePresentationDeadlines();
        exercisePointerCoordinates();
        exercisePointerInput();
        checkSDL(SDL_Init(SDL_INIT_EVENTS));
        const struct Lifetime {
            ~Lifetime() { SDL_Quit(); }
        } lifetime;
        exerciseWindowRedraw();
        exercisePump();
        exerciseCloseRequests();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
