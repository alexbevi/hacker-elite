// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/queue_reservations.h"
#include "content/content_pack.h"
#include "content/content_set.h"
#include "engine/state_key.h"
#include "engine/stateless_event.h"
#include <algorithm>
#include <optional>
#include <stdexcept>

namespace HackerElite {

bool QueueCapacity::allows(std::size_t size) const {
    return size <= ordinary || size - ordinary <= reserved;
}

bool QueueCapacity::allows(std::size_t size, std::span<const QueueReservation> reservations,
                           const std::function<bool(QueueEventKey)> &contains) const {
    if (size <= ordinary) return true;
    if (!allows(size)) return false;
    const auto used = std::ranges::count_if(reservations, [&](const auto &key) {
        return contains({key.first, key.second});
    });
    return size - ordinary <= static_cast<std::size_t>(used);
}

QueueReservationPolicy loadQueueReservations(const ContentSet &content, std::string_view target,
                                             QueueCapacity legacyCapacity, QueueEventKey hostHandledEvent) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto reserve = exports.find("reserve");
    if (selected.declaration.stateSchema || exports.size() != 1 || reserve == exports.end() ||
        !reserve->second.arguments.empty() || reserve->second.result != Nil)
        throw std::runtime_error("Invalid world-event reservation contract");

    const bool selectsCapacity = selected.requirements.contains("world-scheduler-capacity-v1");
    const auto hardLimit = legacyCapacity.ordinary + legacyCapacity.reserved;
    const auto keyLimit = selectsCapacity ? hardLimit : legacyCapacity.reserved;
    std::optional<std::size_t> ordinary;
    std::vector<QueueReservation> keys;
    std::vector<ScriptHostFunction> hosts{{"reserve_event", {String, String}, Nil, [&](auto args) -> ScriptValue {
        QueueReservation key{std::get<std::string>(args[0]), std::get<std::string>(args[1])};
        if (keys.size() == keyLimit || !validContentPackId(key.first) || !validStateKey(key.second) ||
            std::ranges::find(keys, key) != keys.end())
            throw std::runtime_error("Invalid or duplicate world-event reservation");
        if (QueueEventKey{key.first, key.second} != hostHandledEvent)
            validateStatelessEventHandler(content, statelessEventTarget(key.first, key.second));
        keys.push_back(std::move(key));
        return {};
    }}};
    if (selectsCapacity) {
        hosts.push_back({"ordinary_capacity", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto count = std::get<std::int64_t>(args[0]);
            if (ordinary || count < 0 || static_cast<std::uint64_t>(count) > hardLimit)
                throw std::runtime_error("Invalid ordinary world-event capacity");
            ordinary = static_cast<std::size_t>(count);
            return {};
        }});
    }
    content.activate(target, std::move(hosts))->invoke("reserve", {});
    if (!selectsCapacity) return {legacyCapacity, std::move(keys)};
    if (!ordinary || keys.size() > hardLimit - *ordinary)
        throw std::runtime_error("World-event capacity requires a declaration within the hard limit");
    return {{*ordinary, keys.size()}, std::move(keys)};
}

}
