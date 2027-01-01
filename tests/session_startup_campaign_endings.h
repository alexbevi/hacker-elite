// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scheduled_event_fixture.h"
#include "resources/resources.h"

#include <array>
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

namespace Test::StartupCampaign {

inline constexpr std::array<std::string_view, 9> ordinaryNotificationNames{
    "company-growth", "mission-generation", "security-reset", "mission-due-check", "recent-hack-check",
    "npc-dispatch", "membership-fee", "offer-expiry", "loan-interest",
};

inline std::string_view fixtureNotificationName(const WorldEvent &event) {
    if (event.pack && event.pack->stateless && event.pack->owner == "hacker-elite") return event.pack->name;
    return worldEventKindName(event.kind);
}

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
void verifyContainmentReportOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                   const SessionState &recovered);
void verifyOutbreakStopOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             const SessionState &partialRecovery);
void verifyCloseWindowOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                             SessionState checkpoint);
void verifyGrandTourVictoryOrdinaryNotifications(const ContentSet &content, const Resources::Reader &reader,
                                                 SessionState checkpoint);
void verifyGeneratedArcEndingTie(const ContentSet &content, const Resources::Reader &reader,
                                 const SessionState &firstSave);
void verifyCounterAttackLaunchRelease(const ContentSet &content, const Resources::Reader &reader,
                                      const SessionState &firstSave);

} // namespace Test::StartupCampaign
} // namespace HackerElite
