// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_random.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view companyGrowthTarget = "hacker-elite:world.company-growth";
// Apply one selected Grow operation. Publish company fields and RNG together.
void growCompanyStock(const ContentSet &content, SessionCompany &company, std::uint32_t date,
                      std::int32_t days, SessionRandom &random, ScriptCancellation cancellation = {});
bool companyGrowthFactsKnown(const SessionState &state);
bool companyGrowthSeedAllowed(const ContentSet &content, const SessionState &state,
                              ScriptCancellation cancellation = {});
std::uint32_t companyGrowthDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                    ScriptCancellation cancellation = {});
void applyMonthlyCompanyGrowth(const ContentSet &content, SessionState &candidate,
                               ScriptCancellation cancellation = {});
void addCompanyGrowthEventBindings(std::vector<ScriptHostFunction> &actions, const ContentSet &content,
                                  SessionState &candidate, const WorldEvent &event, bool &applied,
                                  ScriptCancellation cancellation);
}
