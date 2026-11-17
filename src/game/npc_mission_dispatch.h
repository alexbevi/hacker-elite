// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"
#include <optional>
#include <span>

namespace HackerElite {
struct NpcInvestigator {
    std::string name;
    bool targetable;
    std::int32_t rating;
    std::optional<std::int32_t> status;
};
struct NpcMissionOffer {
    std::uint32_t id, date, type, difficulty;
    std::int32_t minimumRating;
    std::string hacker;
    bool priority;
};
struct NpcInvestigatorChoice {
    // Captured creation-order index, or -1 to request an agent factory.
    std::int32_t person;
    std::uint32_t randomSeed;
    bool operator==(const NpcInvestigatorChoice &) const = default;
};
struct NpcMissionChoice {
    // Zero means that the selected rule did not request assignment.
    std::uint32_t mission, attemptDate, randomSeed;
    bool operator==(const NpcMissionChoice &) const = default;
};
// Inputs are borrowed only for synchronous preparation. These candidates do not
// move a board entry, grant codes/payment, create an agent or publish an event.
class NpcMissionDispatchRule {
  public:
    explicit NpcMissionDispatchRule(const ContentSet &content, ScriptCancellation cancellation = {});
    NpcMissionDispatchRule(const NpcMissionDispatchRule &) = delete;
    NpcMissionDispatchRule &operator=(const NpcMissionDispatchRule &) = delete;
    SessionNpcWorld initialize(const SessionPopulation &population);
    NpcInvestigatorChoice chooseAgent(std::span<const NpcInvestigator> people, std::uint32_t seed);
    NpcMissionChoice chooseMission(std::span<const NpcMissionOffer> offers, std::string_view investigator,
        std::int32_t rating, std::uint32_t now, std::uint32_t notificationDate, std::uint32_t seed);
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
    const std::string &provider() const { return _provider; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
// Missing population remains unknown. Known NPC facts skip selected preparation.
SessionState prepareNpcWorld(const ContentSet &content, const SessionState &state,
                             ScriptCancellation cancellation = {});
} // namespace HackerElite
