// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/mission_contribution.h"
#include "game/all_file_theft.h"
#include "game/account_change_mission.h"
#include "game/file_delete_mission.h"
#include "game/mail_response.h"
#include "game/file_mission.h"
#include "game/financial_mission.h"
#include "game/fine_payment.h"
#include "game/record_change_mission.h"
#include "game/trace_user_mission.h"
#include "game/remove_computer_mission.h"
#include <set>

namespace HackerElite {
inline constexpr std::string_view mailRuleTarget = "hacker-elite:world.mail";
struct MailRatings {
    std::int32_t uplinkScore = 0, neuromancerScore = 0;
    std::uint32_t uplink = 0, neuromancer = 0, credit = 0;
    bool operator==(const MailRatings &) const = default;
};
struct MailSubmission {
    std::string sender, mailbox;
    SessionDraft draft;
};
struct MailMission {
    SessionMission mission;
    std::vector<std::string> targetableLinks;
    std::string employerName;
    std::optional<FinancialMissionValues> financialAccount{};
    bool targetKnown = false;
    // Borrowed capture, invoked only for a matched fine during process().
    std::function<FinePaymentSource()> fineSource{};
    // Borrowed delivery-time source, valid through synchronous process().
    std::function<AllFileTheftInput()> theftSource{};
    // Borrowed account lookup over the private delivery-time world.
    std::function<std::optional<AccountChangeMissionValues>(const FinancialAccountReference &)> accountChangeSource{};
};
struct MailRatingDelta {
    std::int32_t uplink, neuromancer;
};
struct MailEvaluation;
struct CampaignAssignmentResult {
    bool removed;
    std::int32_t balance;
    MailRatings ratings;
    std::size_t messageCount, logCount;
};
enum class MailCompletionEffect { Settlement, Consequence };
struct MailInput {
    std::string agent;
    std::uint32_t date = 0;
    std::int32_t balance = 0;
    MailRatings ratings;
    std::optional<MailRatingDelta> ratingDelta;
    bool connectionAnalysis = false;
    std::size_t messageCount = 0, logCount = 0;
    MailSubmission submission;
    std::vector<MailMission> missions;
    // One owned snapshot per completion computer, captured at delivery.
    std::map<std::string, RecordBank, std::less<>> recordBanks{};
    std::optional<std::vector<MissionNews>> news{};
    // Resolve an exact title in the private world at the time of the claim.
    std::function<std::optional<bool>(std::string_view, std::string_view)> filePresence{};
    // Invocation-local legal request composition for the captured fine amount.
    std::function<void(std::int32_t, std::string_view)> refuseFine{};
    // Synchronous mechanisms over the private parent candidate, borrowed only
    // during process. Payment is required and returns after its child effects.
    std::function<std::int32_t(std::int32_t, std::int32_t, const SessionText &)> changeBalance{};
    std::function<std::int32_t(const MailEvaluation &, const SessionMission &, MailCompletionEffect)> completion{};
    // Identification precedes rewards; the caught consequence follows ratings.
    std::function<void(const MailEvaluation &, const SessionMission &)> recordLifeRuined{};
    std::function<std::int32_t(const MailEvaluation &, const SessionMission &)> traceConsequence{};
    // A full destruction is recorded before the common reward path.
    std::function<void(const MailEvaluation &, const SessionMission &)> recordDestruction{};
    std::function<CampaignAssignmentResult(MailEvaluation &, const SessionMission &)> campaignAssignment{};
};
enum class MailEvent { Recipient, Bounce, Abandon, GatewayEscape };
struct MailEvaluation {
    std::int32_t balance;
    MailRatings ratings;
    std::vector<std::uint32_t> completed;
    std::vector<std::string> hidden;
    std::vector<SessionText> logs; // Captions of pay requests already applied by the mechanism.
    std::vector<MailResponse> responses;
    std::vector<std::uint32_t> failed;
    std::vector<std::pair<std::uint32_t, std::int64_t>> contributionStates{};
};

// Candidate evaluation only. ContentSet outlives this owner. Dispatch/publication
// must bind these copied facts to the live session and queue before committing.
class MailRule {
  public:
    explicit MailRule(const ContentSet &content, ScriptCancellation cancellation = {});
    MailRule(const MailRule &) = delete;
    MailRule &operator=(const MailRule &) = delete;
    MailRatings initialize(std::uint32_t uplink, std::uint32_t neuromancer, std::uint32_t credit);
    // Empty means unknown, PLAYER means the player's inbox; other strings are
    // canonical person mailbox IDs, independent of the current mission list.
    std::string route(std::string_view recipient, std::string_view agent,
                      std::span<const std::string> mailboxes = {}, bool knownPerson = false);
    // nullopt means explicitly unsupported. No partial candidate is returned.
    std::optional<MailEvaluation> process(MailEvent event, const MailInput &input);
    // Unknown is distinct from a protected computer; persisted facts win on reload.
    std::optional<bool> targetable(std::string_view address);
    bool checkActive();
    bool supportsCampaignAssignments() const { return _campaignAssignments; }
    void cancel() noexcept { fail(); }

  private:
    enum class Phase { Idle, Initialize, Route, Process };
    void fail() noexcept;
    void idle() noexcept;
    void active() const;
    const MailMission &mission(const ScriptValue &index) const;
    MailText &messageText(std::string_view slot);
    void validateReplies() const;
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::unique_ptr<FileMissionRule> _files;
    std::unique_ptr<FileDeleteMissionRule> _deletions;
    std::unique_ptr<BehaviorInstance> _instance;
    const MailInput *_input = nullptr;
    std::optional<MailEvaluation> _pending;
    std::vector<std::size_t> _remaining;
    std::size_t _messageCount = 0, _logCount = 0;
    std::map<std::uint32_t, AllFileTheftResult> _theftResults;
    std::set<std::uint32_t> _transferConsequences, _fileConsequences, _completedAllDeletions;
    std::set<std::uint32_t> _traceAccepted, _livesRuined, _traceConsequences;
    std::map<std::uint32_t, MissionNewsOutcome> _newsResults;
    std::map<std::uint32_t, ContributionEvaluation> _contributionClaims;
    std::set<std::uint32_t> _destructions;
    std::vector<std::string> _mailboxes;
    bool _knownPerson = false;
    Phase _phase = Phase::Idle;
    MailEvent _event = MailEvent::Recipient;
    bool _failed = false, _initialized = false, _gatewayEscape = false;
    bool _fineAbandonment = false, _fineFailureRequested = false;
    bool _traceUsers = false;
    bool _frameUsers = false, _removeUsers = false, _removeComputers = false;
    bool _campaignAssignments = false, _explicitFileConsequences = false;
    std::optional<ScriptFailure> _nestedFailure;
};
} // namespace HackerElite
