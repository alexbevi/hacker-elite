// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/frontend.h"
#include <functional>
#include <stdexcept>

namespace HackerElite::Test {
// Place onboarding one connection duration earlier so destination tests keep
// their clock epoch. Samples advance through uint32 rollover without rebasing
// boot, autosave or the session clock.
inline constexpr std::uint32_t gatewayConnectionDuration = 7345;
inline constexpr std::uint32_t onboardingTime(std::uint32_t now) { return now-gatewayConnectionDuration; }

// Audio tests can clear earlier voices just before completion publication.
inline void finishGatewayConnection(Frontend &frontend, std::uint32_t started,
                                    const std::function<void()> &beforeCompletion = {}) {
    if (!frontend.connection()) throw std::runtime_error("Expected a gateway connection prelude");
    for (const auto elapsed : {801U,1402U,1902U,2403U,2903U,3404U,3514U,3624U,3734U,3844U,4544U})
        frontend.update(started+elapsed);
    if (!frontend.connection() || frontend.boot() || frontend.session())
        throw std::runtime_error("Gateway prelude published its destination before completion");
    if (beforeCompletion) beforeCompletion();
    frontend.update(started+gatewayConnectionDuration);
}
} // namespace HackerElite::Test
