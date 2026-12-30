// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/snapshot_form.h"
#include "game/game_session.h"

namespace HackerElite {
inline constexpr std::string_view bankOverviewOperation = "bank.account-overview";

std::unique_ptr<SnapshotForm> prepareBankOverview(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<FinancialAccountReference> remote = {},
    ScriptCancellation cancellation = {}, const ContentSet *views = nullptr,
    std::string_view operation = bankOverviewOperation);
} // namespace HackerElite
