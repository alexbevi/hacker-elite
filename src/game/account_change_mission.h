// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view accountChangeMissionTarget = "org.hackerelite.base:missions.account-change";
struct AccountChangeObjective {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0, sourceBalance = 0, destinationBalance = 0;
    bool operator==(const AccountChangeObjective &) const = default;
};
struct AccountChangeMissionValues {
    std::int32_t balance = 0;
    AccessLogBank logs;
    bool operator==(const AccountChangeMissionValues &) const = default;
};
enum class AccountChangeMissionOutcome { Completed, NotTransferred, IncorrectAmount, Unsupported };
// The caller captures canonical account facts. No authority, payment, settlement
// or investigation is granted by this read-only result.
AccountChangeMissionOutcome evaluateAccountChangeMission(
    const ContentSet &content, const AccountChangeObjective &objective,
    const std::optional<AccountChangeMissionValues> &source,
    const std::optional<AccountChangeMissionValues> &destination, ScriptCancellation cancellation = {});
} // namespace HackerElite
