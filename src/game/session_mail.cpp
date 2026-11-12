// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_mail.h"
#include "game/session_creation.h"
#include <algorithm>
#include <map>
#include <set>

namespace HackerElite {
SessionState prepareMailState(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    auto result = prepareMessageSenders(content, state, cancellation);
    MailRule rule(content, cancellation);
    if (!result.mail) {
        const auto ratings = rule.initialize(state.uplinkRating, state.neuromancerRating, state.creditRating);
        std::uint32_t last = 0;
        for (const auto &message : state.messages)
            last = std::max(last, message.id);
        if (last == UINT32_MAX) throw std::runtime_error("Inbox message identities are exhausted");
        result.mail = SessionMailState{ratings.uplinkScore, ratings.neuromancerScore, 1, last + 1, {}};
        result.uplinkRating = ratings.uplink;
        result.neuromancerRating = ratings.neuromancer;
        result.creditRating = ratings.credit;
    }
    for (auto &host : result.hosts)
        if (!host.targetable) host.targetable = rule.targetable(host.address);
    if (!rule.checkActive()) throw std::runtime_error("Mail initialization is inactive");
    result.validate(content);
    return result;
}
SessionMail::SessionMail(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _rule(content, std::move(cancellation)) {}
MailDispatch SessionMail::prepare(const SessionState &state) {
    state.validate(*_content);
    if (!state.mail || !_rule.checkActive())
        throw std::runtime_error("Mail dispatch requires initialized active rules");
    try {
        MailDispatch prepared{state, 0};
        auto &after = prepared.state;
        auto &mail = *after.mail;
        // The supported native world has one recipient. Custom mailboxes use raw
        // key order, independently of queue arrival order, with one head each.
        std::map<std::string, std::uint32_t, std::less<>> heads;
        for (const auto &queued : mail.pending)
            heads.try_emplace(queued.mailbox, queued.id);
        for (const auto &[mailbox, id] : heads) {
            if (_rule.route(mailbox, after.profile.registration.name) != mailbox)
                throw std::runtime_error("Queued mailbox is unavailable in the selected world");
            const auto queued = std::ranges::find(mail.pending, id, &SessionQueuedMail::id);
            if (queued == mail.pending.end()) throw std::logic_error("Queued mail head is missing");
            MailInput input;
            input.agent = after.profile.registration.name;
            input.date = after.date;
            input.balance = after.account.balance;
            input.ratings = {mail.uplinkScore, mail.neuromancerScore, after.uplinkRating, after.neuromancerRating,
                             after.creditRating};
            input.connectionAnalysis =
                std::ranges::find(after.gateway.upgrades, "HUD_ConnectionAnalysis") != after.gateway.upgrades.end();
            input.messageCount = after.messages.size();
            input.logCount = after.account.logs.size();
            input.submission = {queued->sender, queued->mailbox, queued->draft};
            for (const auto &mission : after.missions) {
                MailMission facts{mission, {}};
                for (const auto &address : mission.links) {
                    const auto *host = after.findHost(address);
                    if (!host || !host->targetable)
                        throw std::runtime_error("Mission link targetability is unsupported");
                    if (*host->targetable) facts.targetableLinks.push_back(address);
                }
                input.missions.push_back(std::move(facts));
            }
            auto result = _rule.process(MailEvent::Recipient, input);
            if (!result) throw std::runtime_error("Selected mail outcome is unsupported");
            after.account.balance = result->balance;
            mail.uplinkScore = result->ratings.uplinkScore;
            mail.neuromancerScore = result->ratings.neuromancerScore;
            after.uplinkRating = result->ratings.uplink;
            after.neuromancerRating = result->ratings.neuromancer;
            after.creditRating = result->ratings.credit;
            for (auto &description : result->logs)
                after.account.logs.push_back({after.date, "unknown", input.agent, 1, 0, std::move(description)});
            for (const auto &address : result->hidden) {
                const auto host = std::ranges::find(after.hosts, address, &SessionHost::address);
                if (host == after.hosts.end() || host->targetable != true)
                    throw std::runtime_error("Mail result cannot hide this location");
                host->display = 0;
            }
            std::set<std::uint32_t> completed(result->completed.begin(), result->completed.end());
            if (completed.size() != result->completed.size()) throw std::runtime_error("Duplicate mission completion");
            const auto removed =
                std::erase_if(after.missions, [&](const auto &mission) { return completed.contains(mission.id); });
            if (removed != completed.size()) throw std::runtime_error("Completed mission is missing");
            prepared.completed += static_cast<std::uint32_t>(removed);
            for (auto &response : result->responses) {
                if (mail.nextMessageId == UINT32_MAX)
                    throw std::runtime_error("Inbox message identities are exhausted");
                after.messages.push_back({mail.nextMessageId++,
                                          after.date,
                                          "PLAYER",
                                          std::move(response.from),
                                          std::move(response.subject),
                                          std::move(response.body),
                                          {},
                                          {},
                                          std::move(response.sender)});
            }
            mail.pending.erase(queued);
        }
        after.validate(*_content);
        if (!_rule.checkActive()) throw std::runtime_error("Mail dispatch is inactive");
        return prepared;
    } catch (...) {
        _rule.cancel();
        throw;
    }
}
} // namespace HackerElite
