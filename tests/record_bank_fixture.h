// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <initializer_list>
#include <utility>

namespace HackerElite::Test {
inline RecordBank accountRecords(std::initializer_list<SessionComputerAccount> accounts) {
    SessionComputer computer;
    for (const auto &account : accounts) computer.addAccount(account);
    return std::move(computer.records);
}
} // namespace HackerElite::Test
