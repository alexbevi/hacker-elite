// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <span>
#include <string>
#include <vector>

namespace HackerElite::Test {
// Partition each insertion list at its first name. Later computer births add
// leaves and retain the relative order of the previously created bank nodes.
inline void openingBankOrder(const SessionState &state, std::span<const SessionComputer *const> computers,
                             std::vector<std::string> &banks) {
    if (computers.empty()) return;
    const auto &root = *computers.front();
    if (state.findFinancialBank(root.address) && root.running && root.company != "Government" &&
        state.findHost(root.address)->targetable.value())
        banks.push_back(root.address);
    std::vector<const SessionComputer *> left, right;
    for (const auto *computer : computers.subspan(1))
        (computer->name <= root.name ? left : right).push_back(computer);
    openingBankOrder(state, left, banks);
    openingBankOrder(state, right, banks);
}
} // namespace HackerElite::Test
