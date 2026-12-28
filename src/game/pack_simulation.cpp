// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/pack_simulation.h"
#include "engine/record_bindings.h"
#include "engine/state_key.h"
#include "profiles/onboarding_identity.h"

#include <algorithm>
#include <array>
#include <exception>
#include <stdexcept>
#include <utility>

namespace HackerElite {
std::optional<PackBehaviorId> resolvePackBehavior(std::string_view id, std::string_view defaultOwner,
                                                 std::string_view provider) {
    const auto separator = id.find(':');
    const auto owner = separator == id.npos ? defaultOwner : id.substr(0, separator);
    const auto name = separator == id.npos ? id : id.substr(separator + 1);
    const auto providerOwner = provider.substr(0, provider.find(':'));
    if ((owner != defaultOwner && owner != providerOwner) || name.empty() || name.find(':') != name.npos)
        return {};
    return PackBehaviorId{owner, name};
}

std::string requirePackBehavior(std::string_view id, std::string_view owner, std::string_view provider,
                                const char *unavailable) {
    const auto target = resolvePackBehavior(id, owner, provider);
    if (!target) throw std::runtime_error(unavailable);
    return target->qualified();
}

ScriptHostFunction packRuleOperation(std::string name, ScriptKind result, std::string_view owner,
                                     const ResolvedBehavior &handler, const char *unavailable,
                                     std::function<ScriptValue(std::string_view)> apply) {
    return {std::move(name), {ScriptKind::String}, result,
        [owner = std::string(owner), provider = handler.provider, unavailable, apply = std::move(apply)](auto args) {
            return apply(requirePackBehavior(std::get<std::string>(args[0]), owner, provider, unavailable));
        }};
}

std::int64_t packEventCadence(const ContentSet &content, std::string_view target, std::uint32_t date,
                          bool initial, bool initializesPhase, const PackCadenceCalendar *calendar,
                              ScriptCancellation cancellation) {
    using enum ScriptKind;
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
    return next;
}

NamedPackOpeningEvents::NamedPackOpeningEvents(const ContentSet &content, const WorldSchedule &queue,
        std::string_view owner, std::string_view provider, std::function<bool(const PackBehaviorId &)> allowsEvent)
    : _content(content), _queue(queue), _owner(owner), _provider(provider), _allowsEvent(std::move(allowsEvent)) {}

std::optional<NamedPackOpeningEvents::SeedTarget> NamedPackOpeningEvents::missingTarget(std::string_view id) const {
    const auto event = resolvePackBehavior(id, _owner, _provider);
    if (!event || !validStateKey(event->name) || !_allowsEvent(*event)) return {};

    auto handler = std::string(event->owner) + ":events." + std::string(event->name);
    if (_seeded.contains(handler) || !_content.providers().contains(handler) ||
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

std::int64_t NamedPackOpeningEvents::cadence(std::string_view id, std::uint32_t now, bool initial,
        bool initializesPhase, const PackCadenceCalendar *calendar, ScriptCancellation cancellation) const {
    const auto target = requirePackBehavior(id, _owner, _provider, "Unavailable opening cadence");
    return packEventCadence(_content, target, now, initial, initializesPhase, calendar, std::move(cancellation));
}

void bindLegacyRecurringEvent(std::vector<ScriptHostFunction> &actions, LegacyRecurringOperations operations,
                             std::optional<std::uint32_t> recordedDeadline) {
    using enum ScriptKind;
    const auto effect = [started = operations.started, apply = std::move(operations.apply)](auto) -> ScriptValue {
        if (started()) throw std::runtime_error("Duplicate pack event effect");
        apply();
        return {};
    };
    const auto next = [deadline = std::move(operations.deadline)](std::int64_t date) -> ScriptValue {
        if (date <= 0 || date > UINT32_MAX) throw std::runtime_error("Invalid recurring event date");
        return std::int64_t(deadline(static_cast<std::uint32_t>(date)));
    };
    actions.push_back({operations.effectName, {}, Nil, effect});
    actions.push_back({operations.deadlineName, {Integer}, Integer, [next](auto args) {
        return next(std::get<std::int64_t>(args[0]));
    }});
    if (recordedDeadline) {
        actions.push_back({"apply", {}, Nil, effect});
        actions.push_back({"next_deadline", {}, Integer,
            [next, started = std::move(operations.started), date = *recordedDeadline](auto) {
                if (!started()) throw std::runtime_error("Recurring deadline requires the event effect");
                return next(date);
            }});
    }
}

namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid pack simulation state, event or provider");
}

std::uint32_t schemaFor(const ContentSet &content, const std::string &target) {
    const auto selected = content.behavior(target);
    if (selected.provider != target) throw std::runtime_error("A simulation cannot replace another pack's state owner");
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto op = exports.find(name);
        return op != exports.end() && op->second.arguments == arguments && op->second.result == result;
    };
    using enum ScriptKind;
    require(selected.declaration.stateSchema && exports.size() == 4 &&
            matches("migrate", {Integer, Integer}, Nil) && matches("validate", {}, Boolean) &&
            matches("accepts", {String, String}, Boolean) && matches("dispatch", {String, String, Integer, Integer}, Nil));
    return *selected.declaration.stateSchema;
}

class Simulation {
public:
    Simulation(const ContentSet &content, const std::string &owner, WorldSchedule &queue, ScriptCancellation cancellation)
        : _owner(owner), _queue(queue), _record(queue.records.at(owner)), _cancellation(std::move(cancellation)) {
        auto host = recordBindings(_record, _writing, [this](std::string name, std::string payload, std::int64_t date) {
            require(date >= _earliest && date <= UINT32_MAX);
            _queue.insertPack(static_cast<std::uint32_t>(date), {_owner, std::move(name), std::move(payload)});
        });
        _rule = content.activate(owner + std::string(simulationSuffix), std::move(host), _cancellation);
    }
    Simulation(const Simulation &) = delete;
    Simulation &operator=(const Simulation &) = delete;

    void migrate(std::uint32_t schema, std::uint32_t now) {
        require(_record.schema < schema);
        _earliest = now;
        _writing = true;
        _rule->invoke("migrate", std::array<ScriptValue, 2>{std::int64_t(_record.schema), std::int64_t(now)}, _cancellation);
        _record.schema = schema;
    }

    void dispatch(const WorldEvent &event, std::uint32_t now) {
        accept(*event.pack);
        _earliest = std::int64_t(event.date) + 1;
        _writing = true;
        const std::array<ScriptValue, 4> args{event.pack->name, event.pack->payload, std::int64_t(event.date), std::int64_t(now)};
        _rule->invoke("dispatch", args, _cancellation);
    }

    void validate() {
        require(std::get<bool>(_rule->invoke("validate", {}, _cancellation)));
        for (const auto &event : _queue.events)
            if (event.pack && !event.pack->stateless && event.pack->owner == _owner) accept(*event.pack);
    }

private:
    void accept(const PackEvent &event) {
        const std::array<ScriptValue, 2> args{event.name, event.payload};
        require(std::get<bool>(_rule->invoke("accepts", args, _cancellation)));
    }

    const std::string &_owner;
    WorldSchedule &_queue;
    PackRecord &_record;
    ScriptCancellation _cancellation;
    std::int64_t _earliest = 0;
    bool _writing = false;
    std::unique_ptr<BehaviorInstance> _rule;
};
std::string scheduledTarget(const PackEvent &event) {
    return event.owner + ":events." + event.name;
}

bool checkScheduledEvent(const ContentSet &content, const PackEvent &event,
                         ScriptCancellation cancellation) {
    const auto target = scheduledTarget(event);
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const auto accepts = exports.find("accepts");
    const auto dispatch = exports.find("dispatch");
    require(!selected.declaration.stateSchema && exports.size() == 2 && accepts != exports.end() && dispatch != exports.end() &&
            accepts->second.arguments == std::vector{String} && accepts->second.result == Boolean &&
            dispatch->second.arguments == std::vector{String, Integer, Integer} && dispatch->second.result == Nil);
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{event.payload};
    require(std::get<bool>(rule->invoke("accepts", args, cancellation)));
    return content.oneShotEvent(target);
}

struct SchedulingBehavior {
    std::string_view target, owner, feature, entry;
};

void runSchedulingBehavior(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           SchedulingBehavior behavior, ScriptCancellation cancellation = {}) {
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
        require(running && date >= now && date <= UINT32_MAX);
        const WorldEvent event{.kind = WorldEventKind::Pack, .pack = PackEvent{
            std::string(behavior.owner), std::get<std::string>(args[0]), std::get<std::string>(args[1]), true}};
        require(!isPersonLegalEvent(event) && !isGatewayExchangeEvent(event) && !isHardwareOrderEvent(event) &&
                !isBankRobberyEvent(event) && !isPlotSceneEvent(event) && !isGatewaySeizureEvent(event));
        schedule.insertPack(static_cast<std::uint32_t>(date), *event.pack);
        checkScheduledEvent(content, *event.pack, cancellation);
        return {};
    }}}, cancellation);
    running = true;
    rule->invoke(behavior.entry, std::array<ScriptValue, 1>{std::int64_t(now)}, cancellation);
}

}

void seedPackOpeningEvents(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                           ScriptCancellation cancellation) {
    constexpr std::string_view suffix = ":opening-events";
    for (const auto &[target, provider] : content.providers()) {
        if (!target.ends_with(suffix)) continue;
        const auto owner = target.substr(0, target.size() - suffix.size());
        runSchedulingBehavior(content, schedule, now, {target, owner, "pack-opening-events-v1", "seed"}, cancellation);
    }
}

void runPackAction(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                   std::string_view owner, std::string_view name) {
    require(validContentPackId(owner) && validStateKey(name));
    const auto target = std::string(owner) + ":actions." + std::string(name);
    runSchedulingBehavior(content, schedule, now, {target, owner, "pack-session-actions-v1", "run"});
}

void preparePackSimulations(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                            ScriptCancellation cancellation) {
    for (const auto &event : schedule.events) {
        if (!event.pack) continue;
        if (event.pack->stateless)
            checkScheduledEvent(content, *event.pack, cancellation);
        else if (!content.providers().contains(event.pack->owner + std::string(simulationSuffix)))
            throw std::runtime_error("Missing scheduled event provider for " + event.pack->owner);
    }
    for (const auto &[target, provider] : content.providers()) {
        if (!target.ends_with(simulationSuffix)) continue;
        const auto schema = schemaFor(content, target);
        const auto owner = target.substr(0, target.size() - simulationSuffix.size());
        auto &record = schedule.records[owner];
        require(schedule.records.size() <= PackRecord::maxOwners);
        if (record.schema != schema)
            Simulation(content, owner, schedule, cancellation).migrate(schema, now);
        Simulation(content, owner, schedule, cancellation).validate();
    }
}

std::optional<std::uint32_t> dispatchPackEvent(
    const ContentSet &content, WorldSchedule &schedule, const WorldEvent &event, std::uint32_t now,
    ScriptCancellation cancellation, std::vector<ScriptHostFunction> actions) {
    const auto &owner = event.pack->owner;
    const auto simulation = owner + std::string(simulationSuffix);
    if (!event.pack->stateless) {
        require(actions.empty() && schedule.records.at(owner).schema == schemaFor(content, simulation));
        Simulation(content, owner, schedule, cancellation).dispatch(event, now);
        Simulation(content, owner, schedule, cancellation).validate();
        return std::nullopt;
    }

    std::exception_ptr nestedFailure;
    for (auto &action : actions) {
        action.call = [call = std::move(action.call), &nestedFailure](auto args) -> ScriptValue {
            if (nestedFailure) std::rethrow_exception(nestedFailure);
            try {
                return call(args);
            } catch (const ScriptError &) {
                nestedFailure = std::current_exception();
                throw;
            }
        };
    }
    std::optional<std::uint32_t> successor;
    using enum ScriptKind;
    try {
        if (!checkScheduledEvent(content, *event.pack, cancellation)) {
            actions.push_back({"reschedule", {Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto date = std::get<std::int64_t>(args[0]);
                require(!successor && date > event.date && date <= UINT32_MAX);
                successor = static_cast<std::uint32_t>(date);
                return {};
            }});
        }
        auto rule = content.activate(scheduledTarget(*event.pack), std::move(actions), cancellation);
        const std::array<ScriptValue, 3> args{event.pack->payload, std::int64_t(event.date), std::int64_t(now)};
        rule->invoke("dispatch", args, cancellation);
    } catch (const ScriptError &error) {
        if (!nestedFailure)
            throw ScriptError(error.reason, "Scheduled pack event evaluation failed");
    } catch (...) {
        if (!nestedFailure)
            throw std::runtime_error("Scheduled pack event evaluation failed");
    }
    if (nestedFailure) std::rethrow_exception(nestedFailure);
    if (successor) schedule.insertPack(*successor, *event.pack);
    return successor;
}

namespace {
void dispatchDueBatch(const ContentSet &content, std::span<const WorldEvent> due, std::string_view target,
                      const ScriptCancellation &cancellation, const std::function<void(const WorldEvent &)> &dispatchEvent) {
    if (due.empty()) return;
    if (std::ranges::any_of(due, [](const WorldEvent &event) { return !event.pack; }))
        throw std::runtime_error("World dispatch requires pack event identities");

    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("order");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{Integer} || operation->second.result != Nil)
        throw std::runtime_error("Invalid due world-event order contract");

    const auto indexOf = [due](auto args) {
        const auto index = std::get<std::int64_t>(args[0]);
        if (index < 1 || index > static_cast<std::int64_t>(due.size()))
            throw std::runtime_error("Due world-event order index is out of range");
        return static_cast<std::size_t>(index - 1);
    };
    const bool direct = selected.requirements.contains("world-scheduler-dispatch-v1");
    std::vector<std::size_t> legacyOrder;
    std::vector<bool> visited(due.size(), false);
    std::size_t count = 0;
    std::exception_ptr failure;
    auto rule = content.activate(target, {
        {"event_key", {Integer}, String, [&](auto args) -> ScriptValue {
            const auto &event = *due[indexOf(args)].pack;
            return event.owner + ":" + event.name;
        }},
        {"event_deadline", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(due[indexOf(args)].date);
        }},
        {direct ? "dispatch_event" : "append_event", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto index = indexOf(args);
            if (visited[index]) throw std::runtime_error("Due world-event order repeats an index");
            visited[index] = true;
            ++count;
            if (!direct) {
                legacyOrder.push_back(index);
                return {};
            }
            try {
                dispatchEvent(due[index]);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 1> args{static_cast<std::int64_t>(due.size())};
    try {
        rule->invoke("order", args, cancellation);
    } catch (const ScriptError &) {
        if (failure) std::rethrow_exception(failure);
        throw;
    }
    if (count != due.size()) throw std::runtime_error("Due world-event order omits an event");
    for (const auto index : legacyOrder) dispatchEvent(due[index]);
}
} // namespace

void dispatchPackBatches(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                         const PackSchedulerRules &rules, const ScriptCancellation &cancellation,
                         const std::function<void(const WorldEvent &)> &dispatchEvent) {
    const auto firstBatch = schedule.detachDue(now);
    if (firstBatch.empty()) return;

    using enum ScriptKind;
    const auto selected = content.behavior(rules.flow);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("run");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        !operation->second.arguments.empty() || operation->second.result != Nil)
        throw std::runtime_error("Invalid world scheduler flow contract");

    const auto remaining = schedule.events.size();
    unsigned batches = 0;
    bool consulted = false;
    const bool selectsRules = selected.requirements.contains("world-scheduler-flow-rules-v1");
    std::exception_ptr failure;
    const auto checked = [&](auto action) {
        return [&, action](std::string_view rule) -> ScriptValue {
            try {
                return action(rule);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
        };
    };
    const auto dispatch = checked([&](std::string_view rule) -> ScriptValue {
        switch (++batches) {
        case 1:
            dispatchDueBatch(content, firstBatch, rule, cancellation, dispatchEvent);
            break;
        case 2:
            dispatchDueBatch(content, schedule.detachDue(now), rule, cancellation, dispatchEvent);
            break;
        default:
            throw std::runtime_error("World scheduler flow exceeds two batches");
        }
        return {};
    });
    const auto followUp = checked([&](std::string_view rule) {
        if (batches != 1 || std::exchange(consulted, true))
            throw std::runtime_error("World scheduler flow consulted the pass rule out of sequence");
        if (selectsRules) {
            const auto policy = content.behavior(rule);
            const auto &exports = policy.declaration.exports;
            const auto decision = exports.find("second_pass");
            if (policy.declaration.stateSchema || exports.size() != 1 || decision == exports.end() ||
                decision->second.arguments != std::vector{Integer, Integer} || decision->second.result != Boolean)
                throw std::runtime_error("World scheduler flow selected an invalid pass rule");
        }
        const std::array<ScriptValue, 2> counts{std::int64_t(remaining), std::int64_t(schedule.events.size())};
        return content.activate(rule, {}, cancellation)->invoke("second_pass", counts, cancellation);
    });

    std::vector<ScriptHostFunction> hosts;
    if (selectsRules) {
        const auto owner = rules.flow.substr(0, rules.flow.find(':'));
        hosts.push_back(packRuleOperation("dispatch_ordered_batch", Nil, owner, selected,
                                          "World scheduler flow selected an unavailable order rule", dispatch));
        hosts.push_back(packRuleOperation("should_dispatch_follow_up", Boolean, owner, selected,
                                          "World scheduler flow selected an unavailable pass rule", followUp));
    } else {
        hosts.push_back({"dispatch_batch", {}, Nil, [dispatch, order = rules.legacyOrder](auto) {
            return dispatch(order);
        }});
        hosts.push_back({"follow_up_requested", {}, Boolean, [followUp, pass = rules.legacyPass](auto) {
            return followUp(pass);
        }});
    }
    try {
        auto flow = content.activate(rules.flow, std::move(hosts), cancellation);
        flow->invoke("run", {}, cancellation);
    } catch (const ScriptError &error) {
        if (failure) std::rethrow_exception(failure);
        throw ScriptError(error.reason, "World scheduler flow evaluation failed");
    }
    if (batches == 0) throw std::runtime_error("World scheduler flow omitted the first batch");
}
}
