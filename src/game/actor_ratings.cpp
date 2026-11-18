// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_ratings.h"
#include "game/actor_history.h"
#include "content/content_set.h"
#include <algorithm>
#include <array>
#include <set>

namespace HackerElite {
namespace {
constexpr std::array fields{
    std::pair{"uplink", &SessionRatings::uplink}, std::pair{"neuromancer", &SessionRatings::neuromancer},
    std::pair{"credit", &SessionRatings::credit}, std::pair{"uplink_score", &SessionRatings::uplinkScore},
    std::pair{"neuromancer_score", &SessionRatings::neuromancerScore}};
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid actor rating contract or candidate");
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Actor rating preparation cancelled");
}
bool complete(const SessionRatings &ratings) {
    return std::ranges::all_of(fields, [&](const auto &field) { return (ratings.*field.second).has_value(); });
}
std::string kindName(ActorRatingKind kind) {
    switch (kind) {
    case ActorRatingKind::Person: return "person";
    case ActorRatingKind::Agent: return "agent";
    case ActorRatingKind::Mailbox: return "mailbox";
    }
    throw std::runtime_error("Invalid actor rating kind");
}
ResolvedBehavior ratingPolicy(const ContentSet &content) {
    const auto selected = content.behavior(actorRatingsTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("actor-ratings-v1") && !selected.declaration.stateSchema &&
            (exports.size() == 2 || (exports.size() == 3 && declaresActorHistoryPreservation(selected))));
    for (const auto &entry : {"create", "prepare"}) {
        const auto found = exports.find(entry);
        require(found != exports.end() && found->second.arguments ==
            (std::string_view(entry) == "create" ? std::vector{ScriptKind::String, ScriptKind::Integer} : std::vector{ScriptKind::String}) &&
            found->second.result == ScriptKind::Nil);
    }
    return selected;
}
SessionRatings evaluate(const ContentSet &content, ActorRatingKind kind, const SessionRatings &input,
                        std::optional<std::int32_t> rank, ScriptCancellation cancellation) {
    const auto name = kindName(kind);
    stopped(cancellation);
    const auto selected = ratingPolicy(content);
    auto after = input;
    std::set<std::string> written;
    bool running = false;
    const auto field = [&](const ScriptValue &value) {
        stopped(cancellation); require(running);
        const auto &key = std::get<std::string>(value);
        const auto found = std::ranges::find(fields, key, [](const auto &entry) { return std::string_view(entry.first); });
        require(found != fields.end()); return found->second;
    };
    std::vector<ScriptHostFunction> hosts{
        {"known", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
            return (input.*field(a[0])).has_value();
        }},
        {"value", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &value = input.*field(a[0]); require(value.has_value()); return std::int64_t(*value);
        }},
        {"set", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto member = field(a[0]);
                const auto value = std::get<std::int64_t>(a[1]);
                require(written.emplace(std::get<std::string>(a[0])).second && value >= INT32_MIN && value <= INT32_MAX &&
                        (rank.has_value() || !(input.*member)));
                after.*member = std::int32_t(value); return {};
            }}
    };
    try {
        auto instance = content.activate(actorRatingsTarget, std::move(hosts), cancellation);
        running = true;
        if (rank) {
            const std::array<ScriptValue, 2> args{name, std::int64_t(*rank)};
            (void)instance->invoke("create", args, cancellation);
            require(complete(after));
        } else {
            const std::array<ScriptValue, 1> args{name};
            (void)instance->invoke("prepare", args, cancellation);
        }
        stopped(cancellation); running = false;
        require(kind != ActorRatingKind::Agent || (after.uplink && *after.uplink >= 0));
        return after;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Actor rating policy failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Actor rating policy failed: " + selected.provider);
    }
}
}
SessionRatings createActorRatings(const ContentSet &content, const ActorRatingCreation &creation,
                                 ScriptCancellation cancellation) {
    if (creation.kind == ActorRatingKind::Agent) require(creation.rank >= 0 && complete(creation.prior));
    else require(creation.rank == 0 && std::ranges::none_of(fields,
        [&](const auto &field) { return (creation.prior.*field.second).has_value(); }));
    return evaluate(content, creation.kind, creation.prior, creation.rank, std::move(cancellation));
}
SessionState prepareActorRatingHistory(const ContentSet &content, const SessionState &state,
                                      ScriptCancellation cancellation) {
    ActorHistoryPreparation preparation(content, state, std::move(cancellation));
    preparation.prepareRatings();
    return preparation.takeState();
}
void ActorHistoryPreparation::prepareRatings() try {
    const auto &content = *_content;
    const auto &state = candidate();
    const auto &cancellation = _cancellation;
    stopped(cancellation);
    if (!state.actorWorld) return;
    auto &after = candidate();
    std::optional<bool> preserve;
    for (const auto &actor : state.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        SessionRatings *ratings;
        ActorRatingKind kind;
        if (const auto *person = std::get_if<PersonActor>(&actor)) {
            auto *owner = after.findPerson(person->person); require(owner);
            ratings = &owner->ratings; kind = owner->agent ? ActorRatingKind::Agent : ActorRatingKind::Person;
        } else {
            const auto &reference = std::get<MailboxActor>(actor);
            const auto owner = std::ranges::find(after.actorWorld->mailboxes, reference.company, &SessionMailboxPerson::company);
            require(owner != after.actorWorld->mailboxes.end()); ratings = &owner->ratings; kind = ActorRatingKind::Mailbox;
        }
        if (!complete(*ratings)) {
            if (!preserve.has_value()) {
                (void)ratingPolicy(content);
                preserve = preservesHistory(actorRatingsTarget);
            }
            if (*preserve) break;
            *ratings = evaluate(content, kind, *ratings, {}, cancellation);
        }
    }
    stopped(cancellation);
} catch (...) {
    _state.reset();
    throw;
}
} // namespace HackerElite
