// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "resources/image.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view companyWorldTarget = "org.hackerelite.base:world.companies";
// Borrowed callbacks run synchronously only for an unknown world. The caller
// chooses the mounted dataset; Lua chooses keys within its data/ resources.
struct CompanyWorldSource {
    std::function<Image()> mask;
    std::function<std::vector<std::uint8_t>(std::string_view)> read;
};
// Stages the whole population and RNG together. Known facts, including a known
// empty world, never activate generation or read its source again.
SessionState prepareCompanyWorld(const ContentSet &content, const SessionState &state,
                                const CompanyWorldSource &source, ScriptCancellation cancellation = {});
} // namespace HackerElite
