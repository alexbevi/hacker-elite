// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view initializedComputersTarget = "hacker-elite:world.initialized-computers";
inline constexpr std::string_view fixedGatewayOpeningFeature = "fixed-gateway-opening-v1";
inline constexpr char orderedFixedLocationsFeature[] = "ordered-fixed-locations-v1";
struct CompanyWorldSource;
inline constexpr char openingRegistrationFeature[] = "opening-registration-v1";
// Borrowed synchronous resource reader. Lua chooses keys within mounted data/.
using InitializedComputerSource = std::function<std::vector<std::uint8_t>(std::string_view)>;
SessionState prepareInitializedComputers(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, bool newWorld,
                                        ScriptCancellation cancellation = {});
void recoverStockMarketRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation = {});
void recoverFixedNoticeRoles(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation = {});
void recoverIntroversionRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation = {});
void recoverProtovisionRole(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation = {});
void recoverServiceRoles(const ContentSet &content, SessionState &candidate, const ScriptCancellation &cancellation);
enum class FixedComputerOpeningPhase { Gateway, Services, WarmupServices };
SessionState prepareFixedComputerOpening(const ContentSet &content, const SessionState &state,
                                         const CompanyWorldSource &source, FixedComputerOpeningPhase phase,
                                         ScriptCancellation cancellation = {});
SessionState prepareAdministrationCypher(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation = {});
SessionState preparePasswordChallenges(const ContentSet &content, const SessionState &state,
                                        const InitializedComputerSource &source, ScriptCancellation cancellation = {});
SessionState prepareOpeningRegistration(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation);
} // namespace HackerElite
