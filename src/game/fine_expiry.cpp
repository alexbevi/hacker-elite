// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_expiry.h"
#include "game/fine_failure.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine expiry contract or scope");
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Fine expiry cancelled");
}
ResolvedBehavior selected(const ContentSet &content) {
    const auto result = content.behavior(fineExpiryTarget);
    const auto &exports = result.declaration.exports;
    require(result.requirements.contains("fine-expiry-v2") && !result.declaration.stateSchema &&
        exports.size() == 3 && exports.contains("initialize") &&
        exports.at("initialize").arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("initialize").result == ScriptKind::Integer && exports.contains("check") && exports.contains("next_deadline") &&
        exports.at("check").arguments == std::vector{ScriptKind::Integer} &&
        exports.at("check").result == ScriptKind::Nil &&
        exports.at("next_deadline").arguments == std::vector{ScriptKind::Integer, ScriptKind::Boolean} &&
        exports.at("next_deadline").result == ScriptKind::Integer);
    return result;
}
}
FineExpiryCandidate prepareFineExpiry(const ContentSet &content, const SessionState &state,
        const WorldSchedule &sourceSchedule, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); sourceSchedule.validate(); require(!state.worldSchedule);
    const auto provider = selected(content);
    auto after = state;
    auto schedule = sourceSchedule;
    bool running = false;
    std::optional<ScriptFailure> nested;
    const auto active = [&] { stopped(cancellation); require(running); };
    const auto index = [&](const ScriptValue &value) {
        active(); const auto i = std::get<std::int64_t>(value);
        require(i >= 0 && std::uint64_t(i) < after.missions.size()); return std::size_t(i);
    };
    std::vector<ScriptHostFunction> hosts{
        {"mission_count", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(after.missions.size()); }},
        {"mission_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(after.missions[index(a[0])].type); }},
        {"due", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &mission = after.missions[index(a[0])]; require(mission.fine.has_value());
                return std::int64_t(mission.fine->dueDate);
            }},
        {"fail", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto i = index(a[0]); const auto &mission = after.missions[i];
                require(mission.type == 20 && mission.fine);
                try { schedule = prepareUnpaidFineRequests(content, after, schedule, PlayerActor{}, mission.fine->amount, cancellation); }
                catch (const ScriptError &error) { nested = error.reason; throw; }
                after.missions.erase(after.missions.begin() + i); return {};
            }}
    };
    try {
        auto instance = content.activate(fineExpiryTarget, std::move(hosts), cancellation); running = true;
        const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
        instance->invoke("check", args, cancellation); running = false;
        stopped(cancellation); after.validate(content); schedule.validate();
        return {std::move(after), std::move(schedule)};
    } catch (const ScriptError &error) {
        throw ScriptError(nested.value_or(error.reason), "Fine expiry evaluation failed: " + provider.provider);
    } catch (...) { throw std::runtime_error("Fine expiry evaluation failed: " + provider.provider); }
}
SessionState prepareFineExpiry(const ContentSet &content, const SessionState &state,
        ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); require(state.worldSchedule.has_value());
    auto detached = state;
    auto schedule = std::move(*detached.worldSchedule); detached.worldSchedule.reset();
    auto result = prepareFineExpiry(content, detached, schedule, cancellation);
    result.state.worldSchedule = std::move(result.schedule);
    result.state.validate(content); return std::move(result.state);
}
std::optional<std::uint32_t> fineExpiryInitialDeadline(const ContentSet &content, std::uint32_t now,
        bool newWorld, ScriptCancellation cancellation) {
    stopped(cancellation); require(now); const auto provider = selected(content);
    try {
        auto instance = content.activate(fineExpiryTarget, {}, cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(now), newWorld};
        const auto value = instance->invoke("initialize", args, cancellation); stopped(cancellation);
        const auto n = std::get<std::int64_t>(value); require(n >= 0 && std::uint64_t(n) <= UINT32_MAX);
        return n ? std::optional(std::uint32_t(n)) : std::nullopt;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine expiry initialization failed: " + provider.provider);
    } catch (...) { throw std::runtime_error("Fine expiry initialization failed: " + provider.provider); }
}
std::uint32_t fineExpiryDeadline(const ContentSet &content, std::uint32_t previous, bool initial,
        ScriptCancellation cancellation) {
    stopped(cancellation); require(previous); const auto provider = selected(content);
    try {
        auto instance = content.activate(fineExpiryTarget, {}, cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(previous), initial};
        const auto value = instance->invoke("next_deadline", args, cancellation); stopped(cancellation);
        const auto n = std::get<std::int64_t>(value); require(n > 0 && std::uint64_t(n) <= UINT32_MAX);
        return std::uint32_t(n);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine expiry deadline failed: " + provider.provider);
    } catch (...) { throw std::runtime_error("Fine expiry deadline failed: " + provider.provider); }
}
}
