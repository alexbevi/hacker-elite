// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/pack_simulation.h"
#include "game/state_key.h"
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
        using enum ScriptKind;
        const auto target = owner + std::string(simulationSuffix);
        _rule = content.activate(target, {
            {"has", {String}, Boolean, [this](Args args) -> ScriptValue {
                return _record.fields.contains(key(args));
            }},
            {"integer", {String}, Integer, [this](Args args) -> ScriptValue {
                return std::get<std::int64_t>(_record.fields.at(key(args)));
            }},
            {"text", {String}, String, [this](Args args) -> ScriptValue {
                return std::get<std::string>(_record.fields.at(key(args)));
            }},
            {"remove", {String}, Nil, [this](Args args) -> ScriptValue {
                require(_writing);
                _record.fields.erase(key(args));
                return {};
            }},
            {"set_integer", {String, Integer}, Nil, [this](Args args) -> ScriptValue {
                set(key(args), std::get<std::int64_t>(args[1]));
                return {};
            }},
            {"set_text", {String, String}, Nil, [this](Args args) -> ScriptValue {
                const auto &value = std::get<std::string>(args[1]);
                require(value.size() <= PackRecord::maxTextBytes);
                set(key(args), value);
                return {};
            }},
            {"schedule", {String, String, Integer}, Nil, [this](Args args) -> ScriptValue {
                const auto date = std::get<std::int64_t>(args[2]);
                require(_writing && date >= _earliest && date <= UINT32_MAX);
                _queue.insertPack(static_cast<std::uint32_t>(date),
                                  {_owner, key(args), std::get<std::string>(args[1])});
                return {};
            }},
        }, _cancellation);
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
    using Args = std::span<const ScriptValue>;
    const std::string &key(Args args) const {
        const auto &name = std::get<std::string>(args[0]);
        require(_rule && validStateKey(name));
        return name;
    }
    void set(const std::string &name, PackRecord::Value value) {
        require(_writing && (_record.fields.size() < PackRecord::maxFields || _record.fields.contains(name)));
        _record.fields.insert_or_assign(name, std::move(value));
    }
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
