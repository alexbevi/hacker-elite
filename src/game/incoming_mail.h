// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"
#include "game/mail_response.h"

namespace HackerElite {
inline constexpr std::string_view incomingMailTarget = "hacker-elite:world.incoming-mail";
// The content outlives this query owner. Queries use fresh selected VMs.
class IncomingMailRule {
public:
    explicit IncomingMailRule(const ContentSet &content, ScriptCancellation cancellation = {});
    bool prepare(std::string_view kind) const;
    bool consume(std::string_view kind) const;
private:
    bool query(std::string_view operation, std::string_view kind) const;
    const ContentSet *_content;
    ScriptCancellation _cancellation;
};
SessionState prepareActorNotice(const ContentSet &content, const SessionState &state,
    const SessionActorReference &recipient, MailResponse notice, ScriptCancellation cancellation = {},
    MailGrants grants = {});
// Append to a private candidate. The caller validates and publishes the complete batch.
void appendPlayerNotice(SessionState &candidate, SessionText from, SessionText subject, SessionText body,
                        std::string sender = {});
class PlayerNoticeDraft {
public:
    void bind(std::vector<ScriptHostFunction> &actions, SessionState &candidate, const std::string &producer,
              const std::set<std::string> &features);
    void finish() const;

private:
    MailResponse _pending;
};
void appendActorNotice(SessionState &candidate, const SessionActorReference &recipient,
                       MailResponse notice, MailGrants grants = {}, std::optional<FileData> attachment = {});
SessionText authoredMailText(std::string value);
SessionDraft capturedPlayerSubmission(const SessionMessage &message);
void validateIncomingMailGameplay(const SessionState &state);
std::string incomingMailKind(const SessionState &state, const SessionActorReference &actor);
// Selected policy may capture an empty missing queue; known queues never activate it.
SessionState prepareIncomingMail(const ContentSet &content, const SessionState &state,
                                ScriptCancellation cancellation = {});
}
