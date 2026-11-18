// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/rating_change.h"
#include "game/incoming_mail.h"
#include "game/mail_response.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid rating change contract or facts"); }
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Rating change cancelled");
}
constexpr std::array fields{
    std::pair{"uplink", &SessionRatings::uplink}, std::pair{"neuromancer", &SessionRatings::neuromancer},
    std::pair{"credit", &SessionRatings::credit}, std::pair{"uplink_score", &SessionRatings::uplinkScore},
    std::pair{"neuromancer_score", &SessionRatings::neuromancerScore}};
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value); require(number >= INT32_MIN && number <= INT32_MAX);
    return std::int32_t(number);
}
}
SessionState prepareRatingChange(const ContentSet &content, const SessionState &state,
    const SessionActorReference &actor, RatingScore score, std::int32_t delta, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content);
    require(score == RatingScore::Uplink || score == RatingScore::Neuromancer);
    const auto facts = state.actorFacts(actor); require(facts.has_value());
    const auto &input = facts->ratings;
    require(std::ranges::all_of(fields, [&](const auto &field) { return (input.*field.second).has_value(); }));
    const bool player = std::holds_alternative<PlayerActor>(actor);
    const auto selected = content.behavior(ratingChangeTarget);
    const auto entry = selected.declaration.exports.find("change");
    require(selected.requirements.contains("rating-change-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean} &&
        entry->second.result == ScriptKind::Nil);
    std::size_t occupied = state.messages.size();
    if (!player) {
        const auto *inbox = state.findIncomingMail(actor);
        occupied = inbox && *inbox ? (*inbox)->messages.size() : 0;
    }
    bool running = false, written = false;
    auto ratings = input;
    std::vector<MailResponse> notices;
    const auto active = [&] { stopped(cancellation); require(running); };
    auto hosts = mailReplyHosts({&content, std::string(ratingChangeTarget), active,
        [&]() -> std::vector<MailResponse> & { return notices; }, [occupied] { return occupied; }});
    hosts.push_back({"rating", {ScriptKind::String}, ScriptKind::Integer,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); const auto &key = std::get<std::string>(args[0]);
            const auto found = std::ranges::find(fields, key, [](const auto &field) { return std::string_view(field.first); });
            require(found != fields.end()); return std::int64_t(*(input.*found->second));
        }});
    hosts.push_back({"ratings", std::vector(5, ScriptKind::Integer), ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); require(!written); written = true;
            ratings = {integer(args[2]), integer(args[3]), integer(args[4]), integer(args[0]), integer(args[1])};
            return {};
        }});
    hosts.push_back({"agent", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
        active(); return player ? state.profile.registration.name : std::string(facts->name);
    }});
    hosts.push_back({"analysis", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
        active(); require(player);
        return std::ranges::find(state.gateway.upgrades, "HUD_ConnectionAnalysis") != state.gateway.upgrades.end();
    }});
    try {
        auto instance = content.activate(ratingChangeTarget, std::move(hosts), cancellation); running = true;
        const std::array<ScriptValue, 3> args{
            std::string(score == RatingScore::Uplink ? "uplink" : "neuromancer"), std::int64_t(delta), player};
        (void)instance->invoke("change", args, cancellation); running = false; stopped(cancellation); require(written);
        for (const auto &notice : notices) for (const auto *text : {&notice.from, &notice.subject, &notice.body})
            (void)formatMailText(content, "en", *text);
        auto after = state;
        if (player) {
            require(*ratings.uplink >= 0 && *ratings.uplink <= 65535 && *ratings.neuromancer >= 0 &&
                    *ratings.neuromancer <= 65535 && *ratings.credit >= 0 && *ratings.credit <= 65535 && after.mail);
            after.uplinkRating = std::uint32_t(*ratings.uplink); after.neuromancerRating = std::uint32_t(*ratings.neuromancer);
            after.creditRating = std::uint32_t(*ratings.credit);
            after.mail->uplinkScore = *ratings.uplinkScore; after.mail->neuromancerScore = *ratings.neuromancerScore;
        } else if (const auto *person = std::get_if<PersonActor>(&actor)) {
            after.findPerson(person->person)->ratings = ratings;
        } else {
            const auto &mailbox = std::get<MailboxActor>(actor);
            std::ranges::find(after.actorWorld->mailboxes, mailbox.company, &SessionMailboxPerson::company)->ratings = ratings;
        }
        after.validate(content);
        for (auto &notice : notices) after = prepareActorNotice(content, after, actor, std::move(notice), cancellation);
        stopped(cancellation); return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Rating change policy failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Rating change policy failed: " + selected.provider); }
}
}
