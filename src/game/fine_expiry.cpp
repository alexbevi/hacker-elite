// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_expiry.h"
#include "game/fine_failure.h"
#include "engine/pack_rule.h"
#include <algorithm>
#include <array>
#include <numeric>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine expiry contract or scope");
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Fine expiry cancelled");
}
ResolvedBehavior selected(const ContentSet &content, std::string_view target) {
    const auto result = content.behavior(target);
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
} // namespace

FineExpiryPlan::FineExpiryPlan(const ContentSet &content, const SessionState &world,
                               std::string_view target, ScriptCancellation cancellation) {
    require(!world.worldSchedule);
    stopped(cancellation);
    const auto policy = selected(content, target);
    _provider = policy.provider;
    const bool stable = policy.requirements.contains("fine-expiry-indices-v1");
    const auto &assignments = world.missions;
    std::vector<std::size_t> compacted;
    if (!stable) {
        compacted.resize(assignments.size());
        std::iota(compacted.begin(), compacted.end(), std::size_t{0});
    }
    std::vector<bool> requested(assignments.size());

    const auto count = [&] { return stable ? assignments.size() : compacted.size(); };
    const auto slot = [&](const ScriptValue &value) {
        const auto index = std::get<std::int64_t>(value);
        require(index >= 0 && std::uint64_t(index) < count());
        return std::size_t(index);
    };
    const auto assignmentIndex = [&](std::size_t index) { return stable ? index : compacted[index]; };
    using enum ScriptKind;
    std::vector<ScriptHostFunction> hosts{
        {"mission_count", {}, Integer, [&](auto) -> ScriptValue {
            return std::int64_t(count());
        }},
        {"mission_type", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(assignments[assignmentIndex(slot(args[0]))].type);
        }},
        {"due", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto &mission = assignments[assignmentIndex(slot(args[0]))];
            require(mission.fine.has_value());
            return std::int64_t(mission.fine->dueDate);
        }},
        {"fail", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto position = slot(args[0]);
            const auto index = assignmentIndex(position);
            const auto &mission = assignments[index];
            require(mission.type == 20 && mission.fine && !requested[index]);
            _requests.push_back({mission.id, mission.fine->amount, mission.fine->dueDate});
            requested[index] = true;
            if (!stable) compacted.erase(compacted.begin() + position);
            return {};
        }},
    };
    try {
        const std::array<ScriptValue, 1> args{std::int64_t(world.date)};
        invokeCheckedPackFlow(content, target, "check", std::move(hosts), cancellation, args);
        stopped(cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine expiry evaluation failed: " + _provider);
    } catch (...) {
        throw std::runtime_error("Fine expiry evaluation failed: " + _provider);
    }
}

std::size_t FineExpiryPlan::locateNext(const SessionState &world) const {
    require(!finished());
    const auto &request = _requests[_next];
    const auto mission = std::ranges::find(world.missions, request.id, &SessionMission::id);
    require(mission != world.missions.end() && mission->type == 20 && mission->fine &&
            mission->fine->amount == request.amount && mission->fine->dueDate == request.dueDate);
    return static_cast<std::size_t>(mission - world.missions.begin());
}

void FineExpiryPlan::scheduleNext(const ContentSet &content, const SessionState &world, WorldSchedule &queue,
                                  std::string_view target, ScriptCancellation cancellation) {
    require(!_scheduled);
    const auto index = locateNext(world);
    queue = prepareUnpaidFineRequests(content, world, queue, PlayerActor{}, world.missions[index].fine->amount,
                                     target, cancellation);
    _scheduled = true;
}

std::uint32_t FineExpiryPlan::removeNext(SessionState &world) {
    require(_scheduled);
    const auto index = locateNext(world);
    const auto id = world.missions[index].id;
    world.missions.erase(world.missions.begin() + index);
    ++_next;
    _scheduled = false;
    return id;
}

FineExpiryEffects::FineExpiryEffects(const ContentSet &content, SessionState &world, WorldSchedule &queue,
                                     ScriptCancellation cancellation)
    : _content(content), _world(world), _queue(queue), _cancellation(std::move(cancellation)) {}

void FineExpiryEffects::bind(std::vector<ScriptHostFunction> &hosts, std::string_view owner,
                             const ResolvedBehavior &handler, std::function<std::string_view()> legacyExpiry,
                             std::function<std::string_view()> legacyFollowup) {
    using enum ScriptKind;
    const auto select = [this](std::string_view target) -> ScriptValue {
        if (std::exchange(applied, true)) throw std::runtime_error("Duplicate fine expiry preparation");
        _plan.emplace(_content, _world, target, _cancellation);
        return std::int64_t(_plan->size());
    };
    if (!legacyExpiry)
        hosts.push_back(packRuleOperation("select_fine_expiry", Integer, owner, handler,
                                          "Unavailable fine expiry provider", select));
    else
        hosts.push_back({"prepare_fine_expiry", {}, Integer, [select, legacyExpiry = std::move(legacyExpiry)](auto) {
            return select(legacyExpiry());
        }});

    const auto followup = [this](std::string_view target) -> ScriptValue {
        if (!_plan) throw std::runtime_error("Fine follow-up requires a prepared expiry");
        const auto queued = _queue.events.size();
        _plan->scheduleNext(_content, _world, _queue, target, _cancellation);
        _requestCount += _queue.events.size() - queued;
        return {};
    };
    if (!legacyFollowup)
        hosts.push_back(packRuleOperation("select_fine_followup", Nil, owner, handler,
                                          "Unavailable fine follow-up provider", followup));
    else
        hosts.push_back({"schedule_fine_followup", {}, Nil, [followup, legacyFollowup = std::move(legacyFollowup)](auto) {
            return followup(legacyFollowup());
        }});
    hosts.push_back({"remove_expired_fine", {}, Nil, [this](auto) -> ScriptValue {
        if (!_plan) throw std::runtime_error("Fine removal requires a prepared expiry");
        _removed.push_back(_plan->removeNext(_world));
        return {};
    }});
}

void FineExpiryEffects::run(std::string_view target, std::string_view feature,
                            std::function<std::string_view()> legacyExpiry,
                            std::function<std::string_view()> legacyFollowup) {
    const auto policy = _content.behavior(target);
    const auto &exports = policy.declaration.exports;
    const auto run = exports.find("run");
    require(policy.requirements.contains(std::string(feature)) && !policy.declaration.stateSchema &&
            exports.size() == 1 && run != exports.end() && run->second.arguments.empty() &&
            run->second.result == ScriptKind::Nil);

    std::vector<ScriptHostFunction> hosts;
    bind(hosts, "hacker-elite", policy, std::move(legacyExpiry), std::move(legacyFollowup));
    invokeCheckedPackFlow(_content, target, "run", std::move(hosts), _cancellation, {}, "Fine expiry effects evaluation failed");
    require(applied);
    finish();
    stopped(_cancellation);
}

void FineExpiryEffects::finish() const {
    if (_plan && !_plan->finished()) throw std::runtime_error("Prepared fine expiry was not completed");
}

SessionState prepareFineExpiry(const ContentSet &content, const SessionState &state,
        ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content); require(state.worldSchedule.has_value());
    auto detached = state;
    auto schedule = std::move(*detached.worldSchedule);
    detached.worldSchedule.reset();
    schedule.selectInsertion(content);
    FineExpiryEffects effects(content, detached, schedule, cancellation);
    effects.run("hacker-elite:missions.fine-expiry-flow", "fine-expiry-flow-v1");
    detached.worldSchedule = std::move(schedule);
    detached.validate(content); return detached;
}
std::uint32_t fineExpiryDeadline(const ContentSet &content, std::string_view target, std::uint32_t previous,
        bool initial, ScriptCancellation cancellation) {
    stopped(cancellation); require(previous); const auto provider = selected(content, target);
    try {
        auto instance = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(previous), initial};
        const auto value = instance->invoke("next_deadline", args, cancellation); stopped(cancellation);
        const auto n = std::get<std::int64_t>(value); require(n > 0 && std::uint64_t(n) <= UINT32_MAX);
        return std::uint32_t(n);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine expiry deadline failed: " + provider.provider);
    } catch (...) { throw std::runtime_error("Fine expiry deadline failed: " + provider.provider); }
}
}
