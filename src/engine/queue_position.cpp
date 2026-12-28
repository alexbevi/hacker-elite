// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/queue_position.h"
#include <array>
#include <stdexcept>

namespace HackerElite {

ContentSet::BehaviorActivator retainQueuePosition(const ContentSet &content, std::string_view target) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto position = exports.find("position");
    if (selected.declaration.stateSchema || exports.size() != 1 || position == exports.end() ||
        position->second.arguments != std::vector{Integer, Integer} || position->second.result != Integer)
        throw std::runtime_error("Invalid world-event insertion contract for " + std::string(target));
    return content.retainBehavior(target);
}

std::size_t checkedQueuePosition(const ContentSet::BehaviorActivator &activate, std::size_t size,
                                 QueuePositionEntry incoming, std::uint32_t allowedSkew,
                                 const std::function<QueuePositionEntry(std::size_t)> &entryAt) {
    using enum ScriptKind;
    const auto count = static_cast<std::int64_t>(size);
    const auto queued = [&](auto args) {
        const auto index = std::get<std::int64_t>(args[0]);
        if (index < 1 || index > count)
            throw std::runtime_error("World-event insertion index is out of range");
        return entryAt(static_cast<std::size_t>(index - 1));
    };
    auto rule = activate({
        {"queued_date", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(queued(args).date);
        }},
        {"queued_first_on_tie", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return queued(args).sequence < incoming.sequence;
        }},
    }, {});
    const std::array<ScriptValue, 2> args{std::int64_t(incoming.date), count};
    const auto result = std::get<std::int64_t>(rule->invoke("position", args));
    if (result < 1 || result > count + 1)
        throw std::runtime_error("World-event insertion position is out of range");

    const auto index = static_cast<std::size_t>(result - 1);
    const auto date = std::uint64_t(incoming.date);
    for (std::size_t i = 0; i < index; ++i) {
        if (entryAt(i).date > date + allowedSkew)
            throw std::runtime_error("World-event insertion position violates date order");
    }
    for (std::size_t i = index; i < size; ++i) {
        if (date > std::uint64_t(entryAt(i).date) + allowedSkew)
            throw std::runtime_error("World-event insertion position violates date order");
    }
    return index;
}

}
