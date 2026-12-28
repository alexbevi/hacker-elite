// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include <cstddef>
#include <cstdint>
#include <functional>

namespace HackerElite {

struct QueuePositionEntry {
    std::uint32_t date;
    std::uint64_t sequence;
};

ContentSet::BehaviorActivator retainQueuePosition(const ContentSet &content, std::string_view target);

std::size_t checkedQueuePosition(const ContentSet::BehaviorActivator &activate, std::size_t size,
                                 QueuePositionEntry incoming, std::uint32_t allowedSkew,
                                 const std::function<QueuePositionEntry(std::size_t)> &entryAt);

}
