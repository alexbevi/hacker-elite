// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "record_bank_fixture.h"
#include <algorithm>

namespace HackerElite::Test {
inline void addCaughtTestMachine(SessionState &state) {
    if (!state.companyWorld) state.companyWorld.emplace();
    if (state.findComputer("128.185.0.4")) return;
    std::ranges::find(state.hosts,"128.185.0.4",&SessionHost::address)->targetable=true;
    SessionCompany owner{"Caught fixture", "", "", 0, 0, 0, 0, false};
    owner.administrator="";
    state.companyWorld->companies.push_back(std::move(owner));
    SessionComputer computer{"128.185.0.4","Fixture test machine","Caught fixture",{0,30,1,{{4,1,true,false}}},0,true,true,
        accountRecords({{"admin","rosebud",1}})};
    computer.logs.emplace();state.companyWorld->computers.push_back(std::move(computer));
}
// Capture the required native owners before a test starts borrowing views.
inline void captureCaughtTestMachine(GameSession &session,const ContentSet &content,const SessionStorage &storage) {
    addCaughtTestMachine(*session.state());session.state()->validate(content);session.save(storage,content);
    auto opening=prepareSession(storage,content,session.state()->profile,{});
    session.publish(opening,content);
}
}
