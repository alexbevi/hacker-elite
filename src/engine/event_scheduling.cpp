// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/event_scheduling.h"
#include "content/content_set.h"
#include "engine/event_queue.h"
#include <array>
#include <stdexcept>
#include <vector>

namespace HackerElite {

void invokePackScheduling(const ContentSet &content, PackSchedulingBehavior behavior, std::uint32_t now,
                          const std::function<void(const PackScheduleRequest &)> &schedule,
                          ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto selected = content.behavior(behavior.target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find(std::string(behavior.entry));
    if (selected.provider != behavior.target || !selected.requirements.contains(std::string(behavior.feature)) ||
        selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
        entry->second.arguments != std::vector{Integer} || entry->second.result != Nil)
        throw std::runtime_error("Invalid pack scheduling behavior");

    bool running = false;
    auto rule = content.activate(behavior.target, {{"schedule", {String, String, Integer}, Nil, [&](auto args) -> ScriptValue {
        const auto date = std::get<std::int64_t>(args[2]);
        if (!running || !validEventDeadline(date, now))
            throw std::runtime_error("Invalid pack scheduling request");
        schedule({std::get<std::string>(args[0]), std::get<std::string>(args[1]), static_cast<std::uint32_t>(date)});
        return {};
    }}}, cancellation);
    running = true;
    rule->invoke(behavior.entry, std::array<ScriptValue, 1>{std::int64_t(now)}, cancellation);
}

}
