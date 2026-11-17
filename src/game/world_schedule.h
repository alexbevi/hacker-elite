// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace HackerElite {
enum class WorldEventKind { MissionGeneration, OfferExpiry, LoanInterest, SecurityReset,
                            NpcMissionDispatch, NpcMissionAttempt };
struct WorldEvent {
    WorldEventKind kind;
    std::uint32_t date;
    std::uint64_t sequence;
    std::optional<std::string> agent{};
    bool operator==(const WorldEvent &) const = default;
};
// Sequence identifies an insertion, including equal-date successors. The native
// fast clock may move the head one second forward without sorting it again.
struct WorldSchedule {
    std::uint64_t nextSequence = 1;
    std::vector<WorldEvent> events;
    void insert(WorldEventKind kind, std::uint32_t date, std::optional<std::string> agent = {});
    std::vector<WorldEvent> detachDue(std::uint32_t now);
    void validate() const;
    bool operator==(const WorldSchedule &) const = default;
};
} // namespace HackerElite
