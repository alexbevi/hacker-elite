// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_user_mission.h"
#include "game/mission_text.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid trace-user query contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
TraceUserMissionOutcome evaluateTraceUserMission(const ContentSet &content, std::string_view hacker,
                                                 const std::optional<std::string> &receiver,
                                                 std::string_view body, ScriptCancellation cancellation) {
    require(!hacker.empty());
    text(hacker, 63);
    if (receiver)
        text(*receiver, 63);
    text(body, 32768);
    const auto selected = content.behavior(traceUserMissionTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("trace-user-mission-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("evaluate") &&
            exports.at("evaluate").arguments == std::vector{ScriptKind::String, ScriptKind::Boolean,
                                                            ScriptKind::String, ScriptKind::String} &&
            exports.at("evaluate").result == ScriptKind::String);
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Trace-user query cancelled");
    };
    try {
        stopped();
        bool invoking = false;
        auto instance = content.activate(traceUserMissionTarget,
                                         {{"ascii_contains",
                                           {ScriptKind::String, ScriptKind::String},
                                           ScriptKind::Boolean,
                                           [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                                               stopped();
                                               require(invoking);
                                               const auto &value = std::get<std::string>(arguments[0]),
                                                          &needle = std::get<std::string>(arguments[1]);
                                               text(value, 32768);
                                               text(needle, 63);
                                               return missionAsciiContains(value, needle);
                                           }}},
                                         cancellation);
        invoking = true;
        const std::array<ScriptValue, 4> arguments{std::string(hacker), receiver.has_value(),
                                                   receiver.value_or(""), std::string(body)};
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        stopped();
        constexpr std::array outcomes{"completed", "receiver-only", "not-responsible", "unsupported"};
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end());
        return static_cast<TraceUserMissionOutcome>(found - outcomes.begin());
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Trace-user query failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Trace-user query failed: " + selected.provider);
    }
}
} // namespace HackerElite
