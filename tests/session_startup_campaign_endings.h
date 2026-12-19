// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "resources/resources.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace HackerElite {

class ContentSet;
class SessionRandom;
class SessionStorage;
struct PlotScene;
struct SessionState;
struct WorldEvent;

namespace Test::StartupCampaign {

inline void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}

void isolateComputerActivity(SessionState &state);
const WorldEvent &campaignEvent(const SessionState &state, PlotScene plot);
std::uint32_t scaledCampaignDraw(SessionRandom &random, std::size_t bound);
SessionStorage saveCampaignBranch(const ContentSet &content, SessionState checkpoint, std::string_view name);

void verifySignedOutbreakHandoff(const ContentSet &content, const Resources::Reader &reader,
                                const SessionState &firstSave);
void verifyArcLaunchOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                          const SessionState &firstSave);
void verifyGeneratedArcEndingTie(const ContentSet &content, const Resources::Reader &reader,
                                 const SessionState &firstSave);
void verifyCounterAttackLaunchRelease(const ContentSet &content, const Resources::Reader &reader,
                                      const SessionState &firstSave);

} // namespace Test::StartupCampaign
} // namespace HackerElite
