// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/stateful_event.h"
#include "content/content_set.h"
#include "engine/event_queue.h"
#include "engine/record_bindings.h"
#include <array>
#include <stdexcept>
#include <utility>
#include <vector>

namespace HackerElite {
namespace {

void require(bool value) {
    if (!value) throw std::runtime_error("Invalid pack simulation state, event or provider");
}

}

std::uint32_t statefulPackSchema(const ContentSet &content, std::string_view target) {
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

StatefulPackHandler::StatefulPackHandler(const ContentSet &content, std::string_view target, PackRecord &record,
                                         std::function<void(std::string, std::string, std::uint32_t)> schedule,
                                         ScriptCancellation cancellation)
    : _record(record), _cancellation(std::move(cancellation)) {
    auto host = recordBindings(_record, _writing,
        [this, schedule = std::move(schedule)](std::string name, std::string payload, std::int64_t date) {
            require(validEventDeadline(date, _earliest));
            schedule(std::move(name), std::move(payload), static_cast<std::uint32_t>(date));
        });
    _rule = content.activate(target, std::move(host), _cancellation);
}

StatefulPackHandler::~StatefulPackHandler() = default;

void StatefulPackHandler::migrate(std::uint32_t schema, std::uint32_t now) {
    require(_record.schema < schema);
    _earliest = now;
    const std::array<ScriptValue, 2> args{std::int64_t(_record.schema), std::int64_t(now)};
    write("migrate", args);
    _record.schema = schema;
}

void StatefulPackHandler::dispatch(StatefulPackEvent event, std::uint32_t now) {
    accept(event.name, event.payload);
    _earliest = std::int64_t(event.deadline) + 1;
    const std::array<ScriptValue, 4> args{
        std::string(event.name), std::string(event.payload), std::int64_t(event.deadline), std::int64_t(now)};
    write("dispatch", args);
}

void StatefulPackHandler::validate() {
    require(std::get<bool>(_rule->invoke("validate", {}, _cancellation)));
}

void StatefulPackHandler::accept(std::string_view name, std::string_view payload) {
    const std::array<ScriptValue, 2> args{std::string(name), std::string(payload)};
    require(std::get<bool>(_rule->invoke("accepts", args, _cancellation)));
}

void StatefulPackHandler::write(std::string_view entry, std::span<const ScriptValue> args) {
    _writing = true;
    struct ReadOnly {
        bool &writing;
        ~ReadOnly() { writing = false; }
    } readOnly{_writing};
    _rule->invoke(entry, args, _cancellation);
}

}
