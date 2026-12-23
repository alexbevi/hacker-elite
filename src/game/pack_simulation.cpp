// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/pack_simulation.h"
#include "engine/record_bindings.h"
#include "profiles/onboarding_identity.h"

#include <array>
#include <stdexcept>

namespace HackerElite {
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
            if (event.pack && event.pack->owner == _owner) accept(*event.pack);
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
}

void preparePackSimulations(const ContentSet &content, WorldSchedule &schedule, std::uint32_t now,
                            ScriptCancellation cancellation) {
    for (const auto &event : schedule.events)
        if (event.pack && !content.providers().contains(event.pack->owner + std::string(simulationSuffix)))
            throw std::runtime_error("Missing scheduled event provider for " + event.pack->owner);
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

void dispatchPackEvent(const ContentSet &content, WorldSchedule &schedule, const WorldEvent &event,
                       std::uint32_t now, ScriptCancellation cancellation) {
    const auto &owner = event.pack->owner;
    require(schedule.records.at(owner).schema == schemaFor(content, owner + std::string(simulationSuffix)));
    Simulation(content, owner, schedule, cancellation).dispatch(event, now);
    Simulation(content, owner, schedule, cancellation).validate();
}
}
