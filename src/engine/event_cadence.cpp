// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/event_cadence.h"
#include "content/content_set.h"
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
    const bool invalidCadence = next == 0 || next < date || ((!initial || usesCalendar) && next == date);
    if (next < 0 || next > UINT32_MAX || (!initializesPhase && invalidCadence))
        throw std::runtime_error("Invalid event deadline");
    return static_cast<std::uint32_t>(next);
}

}
