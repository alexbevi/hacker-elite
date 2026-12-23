// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite::Test {
inline void stageLanMainServer(SessionComputer &target) {
    target.security.type = 0x40;
    target.externallyOpen = true;
    target.layout = ComputerLayout::LanRouter;
    target.passwordChallenge = SessionPasswordChallenge{"lan-fixture-password", 500};
    target.lanTopology = LanTopology{{
        {3, LanNodeKind::Router, 0, 0, 2},
        {7, LanNodeKind::Hub, 100, 0, 2},
        {15, LanNodeKind::MainServer, 200, 0, 2}
    }, {{3, 7, 3}, {7, 15, 3}}};
}
} // namespace HackerElite::Test
