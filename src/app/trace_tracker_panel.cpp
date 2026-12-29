// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/trace_tracker_panel.h"
#include "game/game_session.h"
#include "game/trace_tracker.h"
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {

constexpr TaskPanelSignalStyle legacyHighlight{100, .8f, .7f};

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
        [&session, task, tracing, clock = std::move(clock)](const auto &style) {
            const auto &state = requireTracker(session, task);
            return std::pair{state.highlight(clock, tracing(), style ? *style : legacyHighlight), state.audio};
        },
        [&session, task] { return requireTracker(session, task).audio; },
        [&session, task](std::string_view name, std::string_view argument) {
            if (name == "toggle-audio" && argument.empty()) {
                session.setTraceTrackerAudio(task, !requireTracker(session, task).audio);
                return;
            }
            if (name != "set-audio" || (argument != "on" && argument != "off"))
                throw std::runtime_error("Invalid Trace Tracker audio command");
            session.setTraceTrackerAudio(task, argument == "on");
        },
    };
}

}
