// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/trace_tracker_panel.h"
#include "game/game_session.h"
#include "game/trace_tracker.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {

const TraceTrackerState &requireTracker(const GameSession &session, TaskHandle task) {
    const auto *tracker = session.traceTracker(task);
    if (!tracker) throw std::runtime_error("Trace Tracker task is not current");
    return *tracker;
}

}

TaskPanel::Driver traceTrackerPanelDriver(GameSession &session, TaskHandle task, TaskClock clock) {
    const auto tracing = [&session] {
        const auto *security = session.security();
        return security && security->progress.tracing;
    };
    return {
        traceTrackerPhases,
        [&session, task](bool opening) {
            auto status = requireTracker(session, task);
            if (opening) status.recreate();
            return status.panelStatus();
        },
        [&session, task](auto view) { session.attachTraceTracker(task, std::move(view)); },
        tracing,
        [&session, task, tracing, clock = std::move(clock)] {
            const auto &state = requireTracker(session, task);
            return std::pair{state.highlight(clock, tracing()), state.audio};
        },
        [&session, task](std::string_view name) {
            if (name != "toggle-audio") throw std::runtime_error("Unknown Trace Tracker command");
            session.toggleTraceTrackerAudio(task);
        },
    };
}

}
