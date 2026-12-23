// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/record_bindings.h"
#include "engine/state_key.h"

namespace HackerElite {
namespace {
using Args = std::span<const ScriptValue>;
const std::string &key(Args args) {
    const auto &name = std::get<std::string>(args[0]);
    if (!validStateKey(name)) throw std::runtime_error("Invalid pack state key");
    return name;
}
}

std::vector<ScriptHostFunction> recordReaders(const PackRecord &record) {
    using enum ScriptKind;
    return {
        {"has", {String}, Boolean, [&](Args args) { return record.fields.contains(key(args)); }},
        {"integer", {String}, Integer, [&](Args args) { return std::get<std::int64_t>(record.fields.at(key(args))); }},
        {"text", {String}, String, [&](Args args) { return std::get<std::string>(record.fields.at(key(args))); }},
    };
}

std::vector<ScriptHostFunction> recordBindings(PackRecord &record, bool &writing, ScheduleEvent schedule) {
    using enum ScriptKind;
    auto host = recordReaders(record);
    const auto check = [&] {
        if (!writing) throw std::runtime_error("Pack record is read-only");
    };
    const auto set = [&, check](Args args, PackRecord::Value value) {
        check();
        const auto &name = key(args);
        if (record.fields.size() >= PackRecord::maxFields && !record.fields.contains(name))
            throw std::runtime_error("Pack field limit exceeded");
        record.fields.insert_or_assign(name, std::move(value));
    };
    host.push_back({"remove", {String}, Nil, [&, check](Args args) -> ScriptValue {
        check();
        record.fields.erase(key(args));
        return {};
    }});
    host.push_back({"set_integer", {String, Integer}, Nil, [set](Args args) -> ScriptValue {
        set(args, std::get<std::int64_t>(args[1]));
        return {};
    }});
    host.push_back({"set_text", {String, String}, Nil, [set](Args args) -> ScriptValue {
        const auto &value = std::get<std::string>(args[1]);
        if (value.size() > PackRecord::maxTextBytes) throw std::runtime_error("Pack text limit exceeded");
        set(args, value);
        return {};
    }});
    host.push_back({"schedule", {String, String, Integer}, Nil,
                    [check, schedule = std::move(schedule)](Args args) -> ScriptValue {
        check();
        schedule(key(args), std::get<std::string>(args[1]), std::get<std::int64_t>(args[2]));
        return {};
    }});
    return host;
}
}
