// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_tracker.h"
#include "math/extended_float.h"
#include <cmath>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected observer rejection");
}
void run() {
    std::uint32_t now = 1000;
    unsigned samples = 0;
    const TaskClock clock = [&] {
        ++samples;
        return now;
    };
    TraceTrackerState state;
    TraceTrackerObservation input{true, 0, 4, 60};
    auto event = state.observe(input, 2, clock);
    require(event.beep && event.state.caption == TraceTrackerCaption::Begun,
            "Initial trace observation did not schedule its first beep");
    state = event.state;
    require(std::abs(state.highlight([&] { return 2500u; }, true) - .35f) < .00001f, "Beep-phase highlight differs");
    input.remaining = 999;
    now = 3999;
    event = state.observe(input, 2, clock);
    require(!event.beep, "Unchanged cursor refreshed prediction or beeped early");
    now = 4000;
    event = state.observe(input, 2, clock);
    require(event.beep, "Equal next-beep boundary did not beep");
    state = event.state;
    state.audio = false;
    now = 6850;
    event = state.observe(input, 2, clock);
    require(!event.beep, "Mute still emitted audio");
    state = event.state;
    state.audio = true;
    now = 9556;
    require(!state.observe(input, 2, clock).beep, "Muted interval was not advanced");
    now = 9557;
    require(state.observe(input, 2, clock).beep, "Unmute failed to retain the native beep phase");

    for (float version : {1.f, 2.f, 3.f, 4.f}) {
        now = 1000;
        input = {true, 1, 4, 60};
        TraceTrackerState initial;
        auto first = initial.observe(input, version, clock);
        const auto expected = version == 1   ? TraceTrackerCaption::Progress
                              : version == 2 ? TraceTrackerCaption::Percentage
                              : version == 3 ? TraceTrackerCaption::Seconds
                                             : TraceTrackerCaption::Estimate;
        require(first.state.caption == expected, "Installed version used the wrong caption");
        if (version == 2) require(first.state.value == 33, "Percentage was not truncated");
        if (version >= 3) require(first.state.value == 60, "Nominal remaining time changed");
        if (version == 4) require(first.state.estimate == 60, "Initial estimate differs");
        auto retained = first.state;
        retained.audio = false;
        const auto reads = samples;
        auto inactive = retained.observe({}, version, clock);
        require(inactive.state.caption == TraceTrackerCaption::None && samples == reads && !inactive.beep,
                "Inactive trace read its clock or retained the wrong caption");
        retained = inactive.state;
        retained.recreate();
        now = 1200;
        input.remaining = 999;
        auto recreated = retained.observe(input, version, clock);
        require(!recreated.beep && !recreated.state.audio && recreated.state.caption == TraceTrackerCaption::Title,
                "Recreation reset mute, previous cursor or caption throttle");
        now = 1500;
        auto refreshed = recreated.state.observe(input, version, clock);
        require(refreshed.state.caption == expected, "Equal 500-ms caption boundary did not refresh");
        if (version == 4)
            require(refreshed.state.estimate == 59,
                    "Inactive trace or recreation reset the previous cursor prediction");
        input.cursor = 3;
        require(refreshed.state.observe(input, version, clock).state.caption == TraceTrackerCaption::Traced,
                "Terminal status did not override throttling");
    }
    now = 1000;
    input = {true, 2, 4, 60};
    require(TraceTrackerState{}.observe(input, 1, clock).state.caption == TraceTrackerCaption::Imminent,
            "Version one did not warn on its penultimate hop");
    state = TraceTrackerState{}.observe({true, 1, 4, 1}, 4, clock).state;
    now = 4000;
    event = state.observe({true, 1, 4, 1}, 4, clock);
    require(event.beep && event.state.estimate == 0, "Overdue prediction was not clamped while retaining native beeps");
    now = UINT32_MAX - 1000;
    state = TraceTrackerState{}.observe({true, 0, 4, 2}, 2, clock).state;
    now = 1000;
    require(state.observe({true, 0, 4, 2}, 2, clock).beep, "Observer clock could not cross uint32 rollover");
    now = 1000;
    state = TraceTrackerState{}.observe({true, 0, 4, 60}, 2, clock).state;
    now = 999;
    rejects([&] { state.observe({true, 0, 4, 60}, 2, clock); });
    rejects([&] { state.observe({true, 1, 4, INT32_MAX}, 2, clock); });
    rejects([&] { state.observe({true, 0, 1, 1}, 2, clock); });
    rejects([&] { state.observe({}, 1.5f, clock); });
    now = 4000;
    require(state.observe({true, 0, 4, 60}, 2, clock).beep, "Discarded failures changed accepted observer state");
    for (int size = 3; size <= 256; ++size)
        for (int cursor = 1; cursor < size - 1; ++cursor) {
            const auto numerator = (ExtendedFloat::fromInteger(cursor) * ExtendedFloat::fromInteger(100)).toFloat();
            const auto native =
                (ExtendedFloat::fromDouble(numerator) / ExtendedFloat::fromInteger(size - 1)).truncate();
            const auto observed = TraceTrackerState{}.observe({true, cursor, size, 60}, 2, clock);
            require(observed.state.value == native,
                    "Bounded integer percentage differs from native x87 stores/division");
        }
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Trace Tracker versions, prediction, caption/beep boundaries, mute, recreation and clock "
                     "contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
