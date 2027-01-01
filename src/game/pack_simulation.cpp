// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/pack_simulation.h"
#include "engine/event_scheduling.h"
#include "engine/queue_flow.h"
#include "engine/queue_order.h"
#include "engine/state_key.h"
#include "engine/stateful_event.h"
#include "engine/stateless_event.h"
#include "profiles/onboarding_identity.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
NamedPackOpeningEvents::NamedPackOpeningEvents(const ContentSet &content, const WorldSchedule &queue,
        std::string_view owner, std::string_view provider, std::function<bool(const PackBehaviorId &)> allowsEvent)
    : _content(content), _queue(queue), _owner(owner), _provider(provider), _allowsEvent(std::move(allowsEvent)) {}

std::optional<NamedPackOpeningEvents::SeedTarget> NamedPackOpeningEvents::missingTarget(std::string_view id) const {
    const auto event = resolvePackBehavior(id, _owner, _provider);
    if (!event || !validStateKey(event->name) || !_allowsEvent(*event)) return {};

    auto handler = statelessEventTarget(event->owner, event->name);
    if (_seeded.contains(handler) || !_content.providers().contains(handler) || _content.eventRequiresCapture(handler) ||
        std::ranges::any_of(_queue.events, [&](const auto &queued) {
            return isStatelessPackEvent(queued, event->owner, event->name);
        }))
        return {};
    return SeedTarget{*event, std::move(handler)};
}

bool NamedPackOpeningEvents::missing(std::string_view id) const {
    return missingTarget(id).has_value();
}

std::pair<PackEvent, std::uint32_t> NamedPackOpeningEvents::seed(std::string_view id, const std::string &payload,
        std::int64_t date, const std::function<void(const PackEvent &, std::uint32_t)> &validate) {
    auto target = missingTarget(id);
    if (!target || date < 0 || date > UINT32_MAX)
        throw std::runtime_error("Unavailable stateless opening event or deadline");

    PackEvent event{std::string(target->event.owner), std::string(target->event.name), payload, true};
    const auto deadline = static_cast<std::uint32_t>(date);
    validate(event, deadline);
    _seeded.insert(std::move(target->handler));
    return {std::move(event), deadline};
}

std::uint32_t NamedPackOpeningEvents::cadence(std::string_view id, PackCadenceRequest request,
        const PackCadenceCalendar *calendar, ScriptCancellation cancellation) const {
    const auto target = requirePackBehavior(id, _owner, _provider, "Unavailable opening cadence");
    return packEventCadence(_content, target, request, calendar, std::move(cancellation));
}

namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid pack simulation state, event or provider");
}

StatefulPackHandler bindStatefulHandler(const ContentSet &content, WorldSchedule &schedule,
                                        const std::string &owner, std::string_view target,
                                        ScriptCancellation cancellation) {
    return StatefulPackHandler(content, target, schedule.records.at(owner),
        [&schedule, owner](std::string name, std::string payload, std::uint32_t date) {
            schedule.insertPack(date, {owner, std::move(name), std::move(payload)});
        }, std::move(cancellation));
}

void validatePackSimulation(const ContentSet &content, WorldSchedule &schedule,
                            const std::string &owner, std::string_view target, ScriptCancellation cancellation) {
    auto handler = bindStatefulHandler(content, schedule, owner, target, std::move(cancellation));
    handler.validate();
    for (const auto &event : schedule.events)
        if (event.pack && !event.pack->stateless && event.pack->owner == owner)
            handler.accept(event.pack->name, event.pack->payload);
}

void runSchedulingBehavior(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           std::string_view owner, PackSchedulingBehavior behavior,
                           ScriptCancellation cancellation = {}) {
    invokePackScheduling(content, behavior, now, [&](const PackScheduleRequest &request) {
        const auto target = statelessEventTarget(owner, request.name);
        if (content.eventRequiresCapture(target))
            throw std::runtime_error("Stateless event requires a prepared capture: " + target);
        schedule.insertPack(request.date, {std::string(owner), std::string(request.name), std::string(request.payload), true});
        validateStatelessEventPayload(content, target, request.payload, cancellation);
    }, cancellation);
}

}

void seedPackOpeningEvents(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           ScriptCancellation cancellation) {
    constexpr std::string_view suffix = ":opening-events";
    std::vector<std::string_view> seeders;
    for (const auto &[target, provider] : content.providers()) {
        if (target.ends_with(suffix)) seeders.push_back(target);
    }
    if (seeders.empty()) return;

    const auto seed = [&](std::string_view target) {
        const auto owner = target.substr(0, target.size() - suffix.size());
        runSchedulingBehavior(content, schedule, now, owner, {target, "pack-opening-events-v1", "seed"}, cancellation);
    };
    constexpr PackNameOrder policy{"hacker-elite:session.opening-seeder-order", "opening-seeder-order-v1", "name_compare"};
    if (!content.providers().contains(policy.target)) {
        for (const auto target : seeders) seed(target);
        return;
    }
    for (const auto index : selectPackNameOrder(content, policy, seeders, cancellation))
        seed(seeders[index]);
}

void runPackAction(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                   std::string_view owner, std::string_view name) {
    require(validContentPackId(owner) && validStateKey(name));
    const auto target = std::string(owner) + ":actions." + std::string(name);
    runSchedulingBehavior(content, schedule, now, owner, {target, "pack-session-actions-v1", "run"});
}

void preparePackSimulations(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                            ScriptCancellation cancellation) {
    for (const auto &event : schedule.events) {
        if (!event.pack) continue;
        if (event.pack->stateless)
            validateStatelessEventPayload(content, statelessEventTarget(event.pack->owner, event.pack->name),
                                          event.pack->payload, cancellation);
        else if (!content.providers().contains(event.pack->owner + std::string(simulationSuffix)))
            throw std::runtime_error("Missing scheduled event provider for " + event.pack->owner);
    }
    for (const auto &[target, provider] : content.providers()) {
        if (!target.ends_with(simulationSuffix)) continue;
        const auto schema = statefulPackSchema(content, target);
        const auto owner = target.substr(0, target.size() - simulationSuffix.size());
        auto &record = schedule.records[owner];
        require(schedule.records.size() <= PackRecord::maxOwners);
        if (record.schema != schema)
            bindStatefulHandler(content, schedule, owner, target, cancellation).migrate(schema, now);
        validatePackSimulation(content, schedule, owner, target, cancellation);
    }
}

std::optional<std::uint32_t> dispatchPackEvent(
    const ContentSet &content, WorldSchedule &schedule, const WorldEvent &event, std::uint32_t now,
    ScriptCancellation cancellation, std::vector<ScriptHostFunction> actions) {
    const auto &owner = event.pack->owner;
    const auto simulation = owner + std::string(simulationSuffix);
    if (!event.pack->stateless) {
        require(actions.empty() && schedule.records.at(owner).schema == statefulPackSchema(content, simulation));
        bindStatefulHandler(content, schedule, owner, simulation, cancellation)
            .dispatch({event.pack->name, event.pack->payload, event.date}, now);
        validatePackSimulation(content, schedule, owner, simulation, cancellation);
        return std::nullopt;
    }

    const auto target = statelessEventTarget(owner, event.pack->name);
    const auto successor = invokeStatelessEvent(content, {target, event.pack->payload, event.date, now},
                                                std::move(cancellation), std::move(actions));
    if (successor) schedule.insertPack(*successor, *event.pack);
    return successor;
}

namespace {
void dispatchDueBatch(const ContentSet &content, std::span<const WorldEvent> due, std::string_view target,
                      const ScriptCancellation &cancellation, const std::function<void(const WorldEvent &)> &dispatchEvent) {
    if (std::ranges::any_of(due, [](const WorldEvent &event) { return !event.pack; }))
        throw std::runtime_error("World dispatch requires pack event identities");

    invokeQueueOrder(content, target, due.size(), cancellation,
                     [due](std::size_t index) {
                         const auto &event = due[index];
                         return QueueOrderEntry{event.pack->owner, event.pack->name, event.date};
                     },
                     [&](std::size_t index) { dispatchEvent(due[index]); });
}
} // namespace

bool dispatchPackBatches(const ContentSet &content, WorldSchedule &schedule, std::uint32_t before,
                         std::string_view selector, const ScriptCancellation &cancellation,
                         const std::function<void(const WorldEvent &)> &dispatchEvent) {
    auto firstBatch = schedule.detachDue(before);
    if (firstBatch.empty()) return false;

    invokeQueueFlow(content, selector, cancellation, [&] { return schedule.events.size(); },
                    [&](unsigned batch, std::string_view rule) {
                        auto due = batch == 1 ? std::move(firstBatch) : schedule.detachDue(before);
                        const auto remaining = schedule.events.size();
                        dispatchDueBatch(content, due, rule, cancellation, dispatchEvent);
                        return QueueBatchResult{remaining, !due.empty()};
                    });
    return true;
}
}
