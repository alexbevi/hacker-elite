// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/queue_order.h"
#include "content/content_set.h"
#include <array>
#include <exception>
#include <stdexcept>

namespace HackerElite {

void invokeQueueOrder(const ContentSet &content, std::string_view target, std::size_t size,
                      const ScriptCancellation &cancellation,
                      const std::function<QueueOrderEntry(std::size_t)> &entryAt,
                      const std::function<void(std::size_t)> &dispatch) {
    if (size == 0) return;

    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("order");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{Integer} || operation->second.result != Nil)
        throw std::runtime_error("Invalid due world-event order contract");

    const auto indexOf = [size](auto args) {
        const auto index = std::get<std::int64_t>(args[0]);
        if (index < 1 || index > static_cast<std::int64_t>(size))
            throw std::runtime_error("Due world-event order index is out of range");
        return static_cast<std::size_t>(index - 1);
    };
    const bool direct = selected.requirements.contains("world-scheduler-dispatch-v1");
    std::vector<std::size_t> legacyOrder;
    std::vector<bool> visited(size, false);
    std::size_t count = 0;
    std::exception_ptr failure;
    auto rule = content.activate(target, {
        {"event_key", {Integer}, String, [&](auto args) -> ScriptValue {
            const auto entry = entryAt(indexOf(args));
            std::string key(entry.owner);
            key.append(":");
            key.append(entry.name);
            return key;
        }},
        {"event_deadline", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(entryAt(indexOf(args)).deadline);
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
                dispatch(index);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 1> args{static_cast<std::int64_t>(size)};
    try {
        rule->invoke("order", args, cancellation);
    } catch (const ScriptError &) {
        if (failure) std::rethrow_exception(failure);
        throw;
    }
    if (count != size) throw std::runtime_error("Due world-event order omits an event");
    for (const auto index : legacyOrder) dispatch(index);
}

}
