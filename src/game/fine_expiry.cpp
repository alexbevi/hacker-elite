// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_expiry.h"
#include "game/fine_failure.h"
#include "engine/pack_rule.h"
#include <algorithm>
#include <array>
#include <exception>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine expiry contract or scope");
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Fine expiry cancelled");
}
ResolvedBehavior selected(const ContentSet &content, std::string_view target = fineExpiryTarget) {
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
template<class Count, class Assignment, class Expire>
std::string check(const ContentSet &content, std::string_view target, std::uint32_t now,
                  const ScriptCancellation &cancellation, Count count, Assignment assignment, Expire expire) {
    stopped(cancellation);
    const auto provider = selected(content, target);
    bool running = false;
    std::optional<ScriptFailure> nested;
    const auto active = [&] {
        stopped(cancellation);
        require(running);
    };
    const auto index = [&](const ScriptValue &value) {
        active();
        const auto i = std::get<std::int64_t>(value);
        require(i >= 0 && std::uint64_t(i) < count());
        return std::size_t(i);
    };
    using enum ScriptKind;
    std::vector<ScriptHostFunction> hosts{
        {"mission_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return std::int64_t(count());
        }},
        {"mission_type", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(assignment(index(args[0])).type);
        }},
        {"due", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto &mission = assignment(index(args[0]));
            require(mission.fine.has_value());
            return std::int64_t(mission.fine->dueDate);
        }},
        {"fail", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto i = index(args[0]);
            const auto &mission = assignment(i);
            require(mission.type == 20 && mission.fine);
            try { expire(i, mission); }
            catch (const ScriptError &error) { nested = error.reason; throw; }
            return {};
        }}
    };
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 1> args{std::int64_t(now)};
        instance->invoke("check", args, cancellation);
        stopped(cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(nested.value_or(error.reason), "Fine expiry evaluation failed: " + provider.provider);
    } catch (...) { throw std::runtime_error("Fine expiry evaluation failed: " + provider.provider); }
    return provider.provider;
}
}

void stageFineExpiry(const ContentSet &content, SessionState &after, WorldSchedule &schedule,
                     ScriptCancellation cancellation) {
    require(!after.worldSchedule);
    check(content, fineExpiryTarget, after.date, cancellation,
        [&] { return after.missions.size(); },
        [&](auto i) -> const SessionMission & { return after.missions[i]; },
        [&](auto i, const auto &mission) {
            schedule = prepareUnpaidFineRequests(content, after, schedule, PlayerActor{}, mission.fine->amount,
                                                 fineFailureTarget, cancellation);
            after.missions.erase(after.missions.begin() + i);
        });
}

FineExpiryPlan::FineExpiryPlan(const ContentSet &content, const SessionState &world,
                               std::string_view target, ScriptCancellation cancellation) {
    require(!world.worldSchedule);
    std::vector<const SessionMission *> assignments;
    assignments.reserve(world.missions.size());
    for (const auto &mission : world.missions)
        assignments.push_back(&mission);
    _provider = check(content, target, world.date, cancellation,
        [&] { return assignments.size(); },
        [&](auto i) -> const SessionMission & { return *assignments[i]; },
        [&](auto i, const auto &mission) {
            _requests.push_back({mission.id, mission.fine->amount, mission.fine->dueDate});
            assignments.erase(assignments.begin() + i);
        });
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
                             const ResolvedBehavior &handler, bool namedExpiry, bool namedFollowup) {
    using enum ScriptKind;
    const auto select = [this](std::string_view target) -> ScriptValue {
        if (std::exchange(applied, true)) throw std::runtime_error("Duplicate fine expiry preparation");
        _plan.emplace(_content, _world, target, _cancellation);
        return std::int64_t(_plan->size());
    };
    if (namedExpiry)
        hosts.push_back(packRuleOperation("select_fine_expiry", Integer, owner, handler,
                                          "Unavailable fine expiry provider", select));
    else
        hosts.push_back({"prepare_fine_expiry", {}, Integer, [select](auto) { return select(fineExpiryTarget); }});

    const auto followup = [this](std::string_view target) -> ScriptValue {
        if (!_plan) throw std::runtime_error("Fine follow-up requires a prepared expiry");
        const auto queued = _queue.events.size();
        _plan->scheduleNext(_content, _world, _queue, target, _cancellation);
        _requestCount += _queue.events.size() - queued;
        return {};
    };
    if (namedFollowup)
        hosts.push_back(packRuleOperation("select_fine_followup", Nil, owner, handler,
                                          "Unavailable fine follow-up provider", followup));
    else
        hosts.push_back({"schedule_fine_followup", {}, Nil, [followup](auto) { return followup(fineFailureTarget); }});
    hosts.push_back({"remove_expired_fine", {}, Nil, [this](auto) -> ScriptValue {
        if (!_plan) throw std::runtime_error("Fine removal requires a prepared expiry");
        _removed.push_back(_plan->removeNext(_world));
        return {};
    }});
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
    constexpr auto target = "hacker-elite:missions.fine-expiry-flow";
    const auto policy = content.behavior(target);
    const auto &exports = policy.declaration.exports;
    const auto run = exports.find("run");
    require(policy.requirements.contains("fine-expiry-flow-v1") && !policy.declaration.stateSchema &&
            exports.size() == 1 && run != exports.end() && run->second.arguments.empty() &&
            run->second.result == ScriptKind::Nil);

    FineExpiryEffects effects(content, detached, schedule, cancellation);
    std::vector<ScriptHostFunction> hosts;
    effects.bind(hosts, "hacker-elite", policy, true, true);
    std::exception_ptr childFailure;
    bool running = false;
    for (auto &host : hosts) {
        host.call = [apply = std::move(host.call), &childFailure, &running](auto args) {
            if (childFailure) std::rethrow_exception(childFailure);
            try {
                require(running);
                return apply(args);
            }
            catch (...) { childFailure = std::current_exception(); throw; }
        };
    }
    try {
        auto flow = content.activate(target, std::move(hosts), cancellation);
        running = true;
        flow->invoke("run", {}, cancellation);
    } catch (const ScriptError &error) {
        if (childFailure) std::rethrow_exception(childFailure);
        throw ScriptError(error.reason, "Fine expiry effects evaluation failed");
    }
    if (childFailure) std::rethrow_exception(childFailure);
    require(effects.applied);
    effects.finish();
    stopped(cancellation);
    detached.worldSchedule = std::move(schedule);
    detached.validate(content); return detached;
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
