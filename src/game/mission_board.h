// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
void grantPlayerMissionAccess(SessionState &state, const SessionMission &mission);
inline constexpr std::string_view missionBoardTarget = "hacker-elite:missions.board";
SessionState prepareMissionBoard(const ContentSet &content, const SessionState &state,
                                 ScriptCancellation cancellation = {});
SessionState prepareMissionContributions(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation = {});
enum class MissionAdmissionOutcome { Accepted, ContactRequired, InsufficientRating, Denied, Unsupported };
std::string_view missionAdmissionName(MissionAdmissionOutcome value);
struct MissionAdmission {
    MissionAdmissionOutcome outcome;
    std::optional<std::int32_t> payment;
    SessionText paymentDescription;
};
// Shared checked transfer mechanism for automatic Accept and Contact agreement.
// Callers stage into a copied world; Lua supplies the optional upfront amount.
void assignMissionOffer(const ContentSet &content, SessionState &state, std::uint32_t id,
                        std::optional<std::int32_t> upfront, SessionText paymentDescription,
                        ScriptCancellation cancellation = {});
class GameSession;
// The session/content outlive this owned candidate. Commit rechecks the captured
// world and access; moving the preparation consumes its previous handle.
class SessionMissionAdmission {
  public:
    SessionMissionAdmission(SessionMissionAdmission &&) noexcept;
    ~SessionMissionAdmission();
    SessionMissionAdmission(const SessionMissionAdmission &) = delete;
    SessionMissionAdmission &operator=(const SessionMissionAdmission &) = delete;
    const SessionState &state() const;
    MissionAdmissionOutcome outcome() const;
  private:
    friend class GameSession;
    struct Data;
    explicit SessionMissionAdmission(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};

// Selected game permission only; the caller owns presentation and publication.
class MissionBoardRule {
  public:
    explicit MissionBoardRule(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionBoardRule(const MissionBoardRule &) = delete;
    MissionBoardRule &operator=(const MissionBoardRule &) = delete;
    bool visible(unsigned rank, std::int32_t minimum);
    MissionAdmission admit(unsigned rank, const SessionMissionOffer &offer);
    bool checkActive();
    const ScriptCancellation &cancellation() const { return _cancellation; }

  private:
    void fail() noexcept;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
    bool _admitting = false;
    std::optional<std::int32_t> _payment;
    SessionText _paymentDescription;
};
} // namespace HackerElite
