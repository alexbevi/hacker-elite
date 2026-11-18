// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"

namespace HackerElite::Test {
struct PasswordChildView final : HighSecurityPresentation {
    explicit PasswordChildView(const GameSession *session = nullptr)
        : owner(session), epoch(session ? session->remoteAccessEpoch() : 0) {}
    // The fixture session outlives this borrowed proof.
    const GameSession *owner;
    std::uint64_t epoch;
    bool live = true;
    std::optional<SecurityChallengeKind> kind = SecurityChallengeKind::Password;
    bool active() const noexcept override { return live; }
    std::optional<SecurityChallengeKind> challenge() const noexcept override { return kind; }
    bool belongsTo(const GameSession &session) const noexcept override {
        return owner == &session && epoch == session.remoteAccessEpoch();
    }
};
} // namespace HackerElite::Test
