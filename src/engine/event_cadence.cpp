// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/event_cadence.h"
#include "content/content_set.h"
#include "engine/event_queue.h"
#include <stdexcept>
#include <utility>
#include <vector>

namespace HackerElite {

std::uint32_t packEventCadence(const ContentSet &content, std::string_view target, PackCadenceRequest request,
                              const PackCadenceCalendar *calendar, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto [date, initial, operation] = request;
    const bool initializesPhase = operation == PackCadenceOperation::InitializePhase;
    const auto exportName = initializesPhase ? "initialize" : "next_deadline";
    const auto provider = content.behavior(target);
    const auto deadline = provider.declaration.exports.find(exportName);
    if (provider.declaration.stateSchema || deadline == provider.declaration.exports.end() ||
        deadline->second.result != Integer)
        throw std::runtime_error("Invalid event cadence");
    const auto &arguments = deadline->second.arguments;
    const bool usesCalendar = calendar && !initializesPhase &&
        arguments == std::vector{Integer, Integer, Integer, Integer, Boolean};
    if (!usesCalendar && arguments != std::vector{Integer, Boolean})
        throw std::runtime_error("Invalid event cadence");

    bool invoking = false;
    std::vector<ScriptHostFunction> bindings;
    if (usesCalendar) bindings.push_back(calendar->dateBinding(invoking));
    auto cadence = content.activate(target, std::move(bindings), cancellation);
    const std::array<ScriptValue, 2> inputs{std::int64_t(date), initial};
    invoking = true;
    const auto result = usesCalendar
        ? cadence->invoke(exportName, calendar->deadlineInputs(date, initial), cancellation)
        : cadence->invoke(exportName, inputs, cancellation);
    const auto next = std::get<std::int64_t>(result);
    if (initializesPhase && next == 0) return 0;
    const bool mustAdvance = !initial || usesCalendar;
    const auto earliest = initializesPhase ? 1 : std::int64_t(date) + mustAdvance;
    if (!validEventDeadline(next, earliest))
        throw std::runtime_error("Invalid event deadline");
    return static_cast<std::uint32_t>(next);
}

}
