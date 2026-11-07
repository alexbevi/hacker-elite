// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/frontend.h"
#include <stdexcept>

namespace HackerElite::Test {
// Start the real loading prelude earlier so later screen/session tests retain
// their epoch. Every sample advances through uint32 rollover without rebasing.
inline constexpr std::uint32_t initialLoadingDuration = 6995;
// The former immediate handoff published on the update one ms after New User.
inline constexpr std::uint32_t initialTime(std::uint32_t now) { return now-(initialLoadingDuration-1); }

inline void finishInitialLoading(Frontend &frontend, std::uint32_t started) {
    if (!frontend.loading()) throw std::runtime_error("Expected an initial loading prelude");
    for (const auto elapsed : {2001U,3502U,4303U,5104U,5214U,5324U,5434U,5544U,5654U,5764U,5874U,5984U,6094U})
        frontend.update(started+elapsed);
    if (!frontend.loading() || frontend.about() || frontend.session())
        throw std::runtime_error("Initial prelude published its destination before completion");
    frontend.update(started+initialLoadingDuration);
}
} // namespace HackerElite::Test
