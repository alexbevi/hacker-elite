// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mail_response.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view membershipFeeTarget = "hacker-elite:world.membership-fee";
struct MembershipFeeOpeningFacts {
    bool ratings = false, accounts = false, inboxes = false;

    bool complete() const { return ratings && accounts && inboxes; }
    void requireComplete() const;
};
MembershipFeeOpeningFacts membershipFeeOpeningFacts(const SessionState &state);
bool membershipFeeSeedAllowed(const ContentSet &content, std::string_view target, MembershipFeeOpeningFacts facts,
                              ScriptCancellation cancellation);
std::uint32_t membershipFeeDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                   ScriptCancellation cancellation = {});
struct WorldEvent;
class ActorAccountEffects {
public:
    ActorAccountEffects(const ContentSet &content, const SessionState &state, std::string_view target,
                        ScriptCancellation cancellation);

    std::size_t size() const { return _effects.size(); }
    bool finished() const { return _next == _effects.size(); }
    void applyNext(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation);

private:
    struct Debit {
        std::int32_t fee;
        SessionText receipt;
        std::string rawReceipt;
    };
    struct Effect {
        SessionActorReference actor;
        std::variant<Debit, MailResponse> action;
    };

    std::vector<Effect> _effects;
    std::size_t _next = 0;
};
void bindActorAccountEvent(std::vector<ScriptHostFunction> &actions, std::optional<ActorAccountEffects> &plan,
                           const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                           const ResolvedBehavior &handler, ScriptCancellation cancellation);
}
