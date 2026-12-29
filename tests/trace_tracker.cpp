// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_tracker.h"
#include "game/task_panel_presentation.h"
#include "content/content_set.h"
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
void run(const ContentSet &content) {
    TraceTrackerRule rule(content);
    std::uint32_t now = 1000;
    const TaskClock clock = [&] { return now; };
    const TraceTrackerObservation input{true, 0, 4, 60};
    auto state = rule.observe({}, input, 2, clock).state;
    constexpr TaskPanelSignalStyle style{100, .8f, .7f};
    require(std::abs(state.highlight([] { return 2500u; }, true, style) - .35f) < .00001f,
            "Beep-phase highlight differs");
    constexpr TaskPanelSignalStyle customPulse{100, .2f, .4f};
    require(std::abs(state.highlight([] { return 2500u; }, true, customPulse) - .2f) < .00001f,
            "Highlight ignored the supplied pulse scale");
    constexpr TaskPanelSignalStyle customSteady{INT32_MAX, .25f, .4f};
    require(state.highlight({}, true, customSteady) == .25f && state.highlight({}, false, customSteady) == 0.f,
            "Steady highlight ignored its settings or active state");

    now = UINT32_MAX - 1000;
    auto beforeWrap = rule.observe({}, {true, 0, 4, 2}, 2, clock).state;
    now = 1000;
    require(rule.observe(beforeWrap, {true, 0, 4, 2}, 2, clock).beep, "Observer clock could not cross uint32 rollover");
    now = 999;
    TraceTrackerRule regressing(content);
    rejects([&] { regressing.observe(state, input, 2, clock); });
    now = 1000;
    TraceTrackerRule overflowing(content);
    rejects([&] { overflowing.observe(state, {true, 1, 4, INT32_MAX}, 2, clock); });
    rejects([&] { rule.observe(state, {true, 0, 1, 1}, 2, clock); });
    rejects([&] { rule.observe(state, {}, 1.5f, clock); });
    now = 4000;
    rejects([&] { regressing.observe(state, input, 2, clock); });
    require(rule.observe(state, input, 2, clock).beep, "Discarded failures changed accepted observer state");

    for (int size = 3; size <= 256; ++size)
        for (int cursor = 1; cursor < size - 1; ++cursor) {
            const auto numerator = (ExtendedFloat::fromInteger(cursor) * ExtendedFloat::fromInteger(100)).toFloat();
            const auto native =
                (ExtendedFloat::fromDouble(numerator) / ExtendedFloat::fromInteger(size - 1)).truncate();
            const auto observed = rule.observe({}, {true, cursor, size, 60}, 2, clock);
            require(observed.state.value == native,
                    "Bounded integer percentage differs from native x87 stores/division");
        }
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        require(argc == 3, "Expected ICU data and base pack paths");
        const IcuData data(argv[1]);
        run(ContentSet::load({argv[2]}, &data));
        std::cout << "Trace Tracker clock, checked state and x87 percentage contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
