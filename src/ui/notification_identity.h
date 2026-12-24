// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace HackerElite {
enum class NotificationKind { Message, Mission };
struct NotificationIdentity {
    NotificationKind kind;
    std::uint32_t index, id;
    bool operator==(const NotificationIdentity &) const = default;
};
} // namespace HackerElite
