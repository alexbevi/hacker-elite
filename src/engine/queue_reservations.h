// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace HackerElite {

class ContentSet;

using QueueEventKey = std::pair<std::string_view, std::string_view>;
using QueueReservation = std::pair<std::string, std::string>;

struct QueueCapacity {
    std::size_t ordinary;
    std::size_t reserved;

    bool allows(std::size_t size) const;
    bool allows(std::size_t size, std::span<const QueueReservation> reservations,
                const std::function<bool(QueueEventKey)> &contains) const;
};

struct QueueReservationPolicy {
    QueueCapacity capacity;
    std::vector<QueueReservation> keys;
};

QueueReservationPolicy loadQueueReservations(const ContentSet &content, std::string_view target,
                                             QueueCapacity legacyCapacity, QueueEventKey hostHandledEvent);

}
