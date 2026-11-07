// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/frontend.h"
#include <functional>
#include <stdexcept>

namespace HackerElite::Test {
inline constexpr std::uint32_t gatewayBootDuration = 10367;
// The old Desktop fixture completed three ms after boot publication.
inline constexpr std::uint32_t bootTime(std::uint32_t now) { return now-(gatewayBootDuration-3); }
inline void finishGatewayBoot(Frontend &frontend, std::uint32_t started,
                              const std::function<void()> &beforeCompletion = {}) {
    if (!frontend.boot()) throw std::runtime_error("Expected a boot prelude");
    // Publication includes measured save/preparation time. Sample the blank
    // phase late; direct controller tests retain exact 100-ms boundaries.
    frontend.update(started+1000);
    if (!frontend.boot() || !frontend.boot()->buttons.get("downloadingUOS"))
        throw std::runtime_error("Boot publication did not reach the download phase");
    for (const auto elapsed : {6000U,6101U}) frontend.update(started+elapsed);
    for (unsigned row = 0; row < 14; ++row) frontend.update(started+6602+251*row);
    frontend.update(started+10116);
    if (!frontend.boot() || !frontend.boot()->buttons.get("syscheckUOS_13") || frontend.desktop() || !frontend.session() || frontend.session()->bootComplete)
        throw std::runtime_error("Boot prelude published its destination before completion");
    if (beforeCompletion) beforeCompletion();
    frontend.update(started+gatewayBootDuration);
}
} // namespace HackerElite::Test
