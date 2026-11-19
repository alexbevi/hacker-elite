// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_assignment.h"
#include "game/player_balance_change.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine assignment contract or scope");
}
std::int32_t amount(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX); return std::int32_t(number);
}
}
SessionState prepareFineAssignment(const ContentSet &content, const SessionState &state,
        const FineGenerationRequest &request, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Fine assignment cancelled");
    };
    stopped(); state.validate(content);
    require(std::holds_alternative<PlayerActor>(request.payer) && state.missionBoard && state.missions.size() < 256);
    const auto selected = content.behavior(fineAssignmentTarget);
    const auto entry = selected.declaration.exports.find("assign");
    require(selected.requirements.contains("fine-assignment-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
        entry->second.result == ScriptKind::Nil);
    const auto generated = generateFine(content, state, request, cancellation);
    auto after = state;
    after.missions.push_back(generated.mission);
    ++after.missionBoard->nextMissionId;
    after.randomSeed = generated.randomSeed;
    bool running = false, paid = false;
    std::optional<ScriptFailure> nestedFailure;
    std::vector<ScriptHostFunction> hosts{
        {"pay", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                stopped(); require(running && !paid); paid = true;
                const auto delta = amount(a[0]);
                SessionText description{std::string(fineAssignmentTarget), std::get<std::string>(a[1]), {}};
                try { after = preparePlayerBalanceChange(content, after, delta, description, cancellation); }
                catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
                return {};
            }}
    };
    try {
        auto instance = content.activate(fineAssignmentTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 2> args{std::int64_t(generated.mission.payment),
            std::int64_t(generated.mission.paymentStatus)};
        (void)instance->invoke("assign", args, cancellation);
        running = false; stopped(); after.validate(content); stopped(); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason), "Fine assignment failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Fine assignment failed: " + selected.provider); }
}

}
