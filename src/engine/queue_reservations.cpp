// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/queue_reservations.h"
#include "content/content_pack.h"
#include "content/content_set.h"
#include "engine/state_key.h"
#include <algorithm>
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

std::vector<QueueReservation> loadQueueReservations(const ContentSet &content, std::string_view target,
                                                    std::size_t limit, QueueEventKey hostHandledEvent) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto reserve = exports.find("reserve");
    if (selected.declaration.stateSchema || exports.size() != 1 || reserve == exports.end() ||
        !reserve->second.arguments.empty() || reserve->second.result != Nil)
        throw std::runtime_error("Invalid world-event reservation contract");

    std::vector<QueueReservation> keys;
    auto rule = content.activate(target, {{"reserve_event", {String, String}, Nil, [&](auto args) -> ScriptValue {
        QueueReservation key{std::get<std::string>(args[0]), std::get<std::string>(args[1])};
        if (keys.size() == limit || !validContentPackId(key.first) || !validStateKey(key.second) ||
            std::ranges::find(keys, key) != keys.end())
            throw std::runtime_error("Invalid or duplicate world-event reservation");
        if (QueueEventKey{key.first, key.second} != hostHandledEvent) {
            const auto event = content.behavior(key.first + ":events." + key.second);
            const auto &handlerExports = event.declaration.exports;
            const auto accepts = handlerExports.find("accepts");
            const auto dispatch = handlerExports.find("dispatch");
            if (event.declaration.stateSchema || handlerExports.size() != 2 ||
                accepts == handlerExports.end() || dispatch == handlerExports.end() ||
                accepts->second.arguments != std::vector{String} || accepts->second.result != Boolean ||
                dispatch->second.arguments != std::vector{String, Integer, Integer} || dispatch->second.result != Nil)
                throw std::runtime_error("Reservation requires a stateless event handler");
        }
        keys.push_back(std::move(key));
        return {};
    }}});
    rule->invoke("reserve", {});
    return keys;
}

}
