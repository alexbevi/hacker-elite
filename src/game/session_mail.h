// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/mail_rule.h"
#include "game/mission_generation.h"
#include "game/plot.h"
#include <span>

namespace HackerElite {
// Missing fields are initialized through selected rules. Existing scores and
// known targetability survive provider changes; this operation never saves.
SessionState prepareMailState(const ContentSet &content, const SessionState &state,
                              ScriptCancellation cancellation = {});
struct MailDispatch {
    struct Investigation {
        std::uint32_t sourceMission;
        std::string target;
        TraceAdmissionResult result;
        unsigned sourceType = 0;
    };
    SessionState state;
    std::uint32_t completed = 0;
    std::vector<Investigation> investigations{};
    std::uint32_t traceConsequences = 0;
    PlotEffects plot{};
};
struct MailRecipient {
    std::string mailbox;
    std::optional<SessionActorReference> actor;
};
struct MailRecipientOrder {
    std::vector<MailRecipient> recipients;
    std::size_t beforePlayer = 0;
};
MailRecipientOrder captureMailRecipientOrder(const ContentSet &content, const SessionState &state,
                                             const ScriptCancellation &cancellation);
using MissionCompletionCallback = std::function<TraceAdmissionCandidate(const SessionState &, const SessionMission &)>;
using TraceUserCompletionCallback = std::function<SessionState(const SessionState &, const SessionMission &)>;
enum class MailAdmission { Queued, Delivered, Bounced, MissionAbandoned };
struct MailSendResult {
    SessionState state;
    MailAdmission outcome;
};
class GameSession;
// The session outlives this candidate. A move consumes the old handle; publication
// rechecks the captured world and never reevaluates selected rules.
class SessionMailSend {
  public:
    SessionMailSend(SessionMailSend &&) noexcept;
    SessionMailSend &operator=(SessionMailSend &&) noexcept;
    ~SessionMailSend();
    SessionMailSend(const SessionMailSend &) = delete;
    SessionMailSend &operator=(const SessionMailSend &) = delete;
    const SessionState &state() const;
    MailAdmission outcome() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionMailSend(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
// ContentSet outlives this owner. The session binds copied send/update candidates
// to the live world and queue before publication.
class SessionMail {
  public:
    explicit SessionMail(const ContentSet &content, ScriptCancellation cancellation = {});
    MailDispatch prepare(const SessionState &state, const MissionCompletionCallback &completion = {},
                         const TraceUserCompletionCallback &traceCompletion = {},
                         std::optional<std::span<const MailRecipient>> recipients = {});
    // Canonical delivery stamps IDs/date/recipient and imports grants at arrival.
    SessionState prepareNotice(const SessionState &state, const SessionActorReference &recipient,
                               MailResponse notice, MailGrants grants = {});
    SessionState prepareGatewayEscape(const SessionState &state, MailRatingDelta delta);
    MailSendResult prepareAbandonment(const SessionState &state, std::uint32_t id);
    MailSendResult prepareSend(const SessionState &state, SessionDraft draft, std::string_view locale);
    MailSendResult prepareDocument(const SessionState &state, const SessionHost &source, std::string_view id);
    bool active() { return _rule.checkActive(); }
    void cancel() noexcept { _rule.cancel(); }

  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    MailRule _rule;
};
} // namespace HackerElite
