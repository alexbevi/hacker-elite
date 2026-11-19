// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/mail_rule.h"
#include <bit>

namespace HackerElite::Test {
// Isolated Lua-query tests supply arithmetic only. SessionMail binds the real
// selected balance/fine operation against its private world instead.
inline void bindMailArithmetic(MailInput &input) {
    input.changeBalance = [](std::int32_t current, std::int32_t amount, const SessionText &) {
        return std::bit_cast<std::int32_t>(std::uint32_t(current) + std::uint32_t(amount));
    };
}
}
