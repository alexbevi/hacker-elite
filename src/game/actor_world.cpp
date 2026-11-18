// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_world.h"
#include "game/actor_ratings.h"
#include "content/content_set.h"
#include <algorithm>
#include <set>

namespace HackerElite {
SessionState prepareActorWorld(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation, ActorWorldContext context) {
    if (!state.companyWorld || !state.population) return state;
    if (context.newMailboxes && state.actorWorld) throw std::runtime_error("Mailbox construction requires an unknown cohort");
    if (state.actorWorld && std::ranges::all_of(state.actorWorld->mailboxes,
        [](const auto &mailbox) { return mailbox.localHost.has_value() && mailbox.status.has_value(); })) return state;
    const auto require = [](bool value) {
        if (!value) throw std::runtime_error("Invalid actor-world preparation contract or declaration");
    };
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Actor preparation cancelled");
    };
    state.validate(content); stopped();
    const auto selected = content.behavior(actorWorldTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("actor-world-v1") && !selected.declaration.stateSchema && exports.size() == 1 &&
        exports.contains("prepare") && exports.at("prepare").arguments.empty() && exports.at("prepare").result == ScriptKind::Nil);
    auto candidate = state;
    const bool knownOrder = state.actorWorld.has_value();
    std::vector<SessionActorReference> inventory{PlayerActor{}};
    for (const auto &person : state.population->people) inventory.push_back(PersonActor{person.id});
    for (const auto &company : state.companyWorld->companies)
        if (!company.mailbox.empty()) inventory.push_back(MailboxActor{company.name});
    if (!candidate.actorWorld) {
        candidate.actorWorld.emplace();
        for (const auto &company : state.companyWorld->companies)
            if (!company.mailbox.empty()) candidate.actorWorld->mailboxes.push_back({company.name, {}, {}, context.newMailboxes ?
                createActorRatings(content, {ActorRatingKind::Mailbox}, cancellation) : SessionRatings{},
                context.newMailboxes ? std::optional(SessionIncomingMail{}) : std::nullopt});
    }
    bool running = false;
    std::set<std::size_t> appended;
    const auto active = [&] { stopped(); require(running); };
    const auto index = [&](const ScriptValue &value) {
        active(); const auto n = std::get<std::int64_t>(value);
        require(n >= 0 && std::uint64_t(n) < inventory.size()); return std::size_t(n);
    };
    const auto mailbox = [&](const ScriptValue &value) -> SessionMailboxPerson & {
        const auto *reference = std::get_if<MailboxActor>(&inventory[index(value)]);
        require(reference);
        const auto found = std::ranges::find(candidate.actorWorld->mailboxes, reference->company, &SessionMailboxPerson::company);
        require(found != candidate.actorWorld->mailboxes.end()); return *found;
    };
    const auto company = [&](const ScriptValue &value) -> const SessionCompany & {
        const auto &facts = mailbox(value);
        const auto found = std::ranges::find(state.companyWorld->companies, facts.company, &SessionCompany::name);
        require(found != state.companyWorld->companies.end()); return *found;
    };
    const auto facts = [&](const ScriptValue &value) {
        const auto result = candidate.actorFacts(inventory[index(value)]); require(result.has_value()); return *result;
    };
    std::vector<ScriptHostFunction> hosts{
        {"actor_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue { active(); return std::int64_t(inventory.size()); }},
        {"order_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue { active(); return knownOrder; }},
        {"actor_kind", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &reference = inventory[index(a[0])];
            return std::string(std::holds_alternative<PlayerActor>(reference) ? "player" :
                std::holds_alternative<PersonActor>(reference) ? "person" : "mailbox");
        }},
        {"actor_name", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::string(facts(a[0]).name); }},
        {"company_name", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return company(a[0]).name; }},
        {"public_host", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return company(a[0]).publicHost; }},
        {"host_known", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return facts(a[0]).localHost.has_value(); }},
        {"local_host", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto value = facts(a[0]).localHost; require(value.has_value()); return std::string(*value);
        }},
        {"status_known", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return facts(a[0]).status.has_value(); }},
        {"status", {ScriptKind::Integer}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto value = facts(a[0]).status; require(value.has_value()); return std::int64_t(*value);
        }},
        {"roles_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue { active(); return state.initializedWorld.has_value(); }},
        {"role_address", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); require(state.initializedWorld.has_value());
            const auto role = initializedComputerRole(std::get<std::string>(a[0])); require(role.has_value());
            const auto found = state.initializedWorld->roles.find(*role);
            return found == state.initializedWorld->roles.end() ? std::string{} : found->second;
        }},
        {"computer_address", {ScriptKind::String}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active(); const auto found = std::ranges::find(state.companyWorld->computers, std::get<std::string>(a[0]), &SessionComputer::name);
            return found == state.companyWorld->computers.end() ? std::string{} : found->address;
        }},
        {"append_actor", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto at = index(a[0]); require(!knownOrder && appended.emplace(at).second);
            candidate.actorWorld->order.push_back(inventory[at]); return {};
        }},
        {"set_host", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            auto &value = mailbox(a[0]); const auto &address = std::get<std::string>(a[1]);
            require(!value.localHost && candidate.findHost(address)); value.localHost = address; return {};
        }},
        {"set_status", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            auto &value = mailbox(a[0]); const auto status = std::get<std::int64_t>(a[1]);
            require(!value.status && status >= INT32_MIN && status <= INT32_MAX); value.status = std::int32_t(status); return {};
        }}
    };
    try {
        auto instance = content.activate(actorWorldTarget, std::move(hosts), cancellation);
        running = true;
        (void)instance->invoke("prepare", {}, cancellation);
        running = false; stopped(); candidate.validate(content); stopped();
        return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Actor-world preparation failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Actor-world preparation failed: " + selected.provider);
    }
}
void validateActorConnectionsGameplay(const SessionState &state) {
    const auto check = [](const std::optional<SessionActorConnection> &connection,
                          std::optional<std::string_view> localHost) {
        if (!connection) return;
        if (connection->trace || connection->cursor || (!connection->route.empty() &&
            (connection->route.size() != 1 || !localHost || connection->route.front() != *localHost)))
            throw std::runtime_error("Non-Player connection activity is unavailable");
    };
    if (state.population) for (const auto &person : state.population->people)
        check(person.connection, person.localHost);
    if (state.actorWorld) for (const auto &mailbox : state.actorWorld->mailboxes)
        check(mailbox.connection, mailbox.localHost ? std::optional<std::string_view>(*mailbox.localHost) : std::nullopt);
}

}
