// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_account.h"

namespace HackerElite::Test {
inline const SessionAccountLog &catalogAccountLog(const SessionAccountLogBank &bank, std::size_t slot) {
    return std::get<SessionAccountLog>(*bank.entries().at(slot).visible);
}
}
