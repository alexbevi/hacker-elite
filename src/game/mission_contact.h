// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view missionContactTarget = "hacker-elite:missions.contact";
enum class MissionContactQuestion { MoneyReason, Target, Security, MoreMoney, HalfUpfront, AllUpfront, Agree, Refuse };
std::string_view missionQuestionName(MissionContactQuestion question);
MissionContactQuestion missionQuestion(std::string_view name);
enum class MissionContactOutcome { Eligible, CriminalRefusal, InsufficientRating, Answered, Agreed, Refused,
                                   Unavailable, Unsupported, Denied };
std::string_view missionContactName(MissionContactOutcome value);
struct MissionContactProgress {
    bool moneyRequested = false, upfrontRequested = false;
    bool operator==(const MissionContactProgress &) const = default;
};
struct MissionContactTerms {
    std::int32_t payment, status;
    MissionContactProgress progress;
};
struct MissionContactResult {
    MissionContactOutcome outcome;
    std::vector<SessionText> replies;
    std::optional<MissionContactTerms> terms;
    std::optional<std::int32_t> upfront;
    SessionText paymentDescription;
    SessionRandomState randomSeed;
};
// Borrowed input is used only during a synchronous question invocation.
struct MissionContactInput {
    const SessionMissionOffer &offer;
    unsigned rank;
    SessionRandomState randomSeed;
    std::int32_t originalPayment, originalStatus;
    MissionContactProgress progress;
};
class MissionContactRule {
  public:
    explicit MissionContactRule(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionContactRule(const MissionContactRule &) = delete;
    MissionContactRule &operator=(const MissionContactRule &) = delete;
    MissionContactOutcome eligible(unsigned rank, std::int32_t minimum, const std::optional<std::string> &convictions,
        std::uint32_t type = 0, std::string_view hacker = {});
    MissionContactResult question(MissionContactQuestion question, const MissionContactInput &input);
    bool checkActive();
    const ScriptCancellation &cancellation() const { return _cancellation; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
// Transient C++ state. Destroying an interrupted conversation does not roll back
// saved mission terms. Explicit refusal is a separately prepared game action.
struct MissionContactState {
    const ContentSet *content;
    std::uint64_t revision, access;
    std::uint32_t id;
    std::int32_t originalPayment, originalStatus;
    MissionContactOutcome eligibility;
    MissionContactProgress progress;
    std::unique_ptr<MissionContactRule> rule;
};
class GameSession;
// Session and content outlive this move-only candidate. The caller preflights
// presentation, then commit rechecks world, access and conversation identity.
class SessionContactChange {
  public:
    SessionContactChange(SessionContactChange &&) noexcept;
    ~SessionContactChange();
    SessionContactChange(const SessionContactChange &) = delete;
    SessionContactChange &operator=(const SessionContactChange &) = delete;
    const SessionState &state() const;
    MissionContactOutcome outcome() const;
    const std::vector<SessionText> &replies() const;
  private:
    friend class GameSession;
    struct Data;
    explicit SessionContactChange(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
