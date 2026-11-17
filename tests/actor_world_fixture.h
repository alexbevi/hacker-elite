// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"

namespace HackerElite::Test {
// Financial-world fixtures supply these canonical owners and hosts.
inline void addActorWorld(SessionState &state) {
    state.actorWorld = SessionActorWorld{
        {MailboxActor{"Fixture Company"}, PersonActor{7}, PlayerActor{}, PersonActor{9}},
        {{"Fixture Company", "10.20.30.41", INT32_MIN}}};
}
}
