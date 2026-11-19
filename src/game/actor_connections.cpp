// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/actor_connections.h"
#include "game/actor_history.h"
#include "content/content_set.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid actor connection contract or candidate"); }
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"Actor connection preparation cancelled");
}
std::string kindName(ActorConnectionKind kind) {
    switch (kind) {
    case ActorConnectionKind::Person: return "person";
    case ActorConnectionKind::Agent: return "agent";
    case ActorConnectionKind::Mailbox: return "mailbox";
    }
    throw std::runtime_error("Invalid actor connection kind");
}
ResolvedBehavior connectionPolicy(const ContentSet &content) {
    const auto selected = content.behavior(actorConnectionsTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("actor-connections-v1") && !selected.declaration.stateSchema &&
            (exports.size() == 2 || (exports.size() == 3 && declaresActorHistoryPreservation(selected))));
    for (const auto entry : {"create", "prepare"}) {
        const auto found = exports.find(entry);
        require(found != exports.end() && found->second.arguments == std::vector{ScriptKind::String} &&
            found->second.result == ScriptKind::Nil);
    }
    return selected;
}
std::optional<SessionActorConnection> evaluate(const ContentSet &content, const SessionState &world,
    ActorConnectionKind kind, std::optional<std::string_view> localHost, bool creation, ScriptCancellation cancellation) {
    stopped(cancellation);
    const auto name = kindName(kind);
    require(world.hosts.size() <= maxWorldHosts && (!localHost || world.findHost(*localHost)));
    const auto selected = connectionPolicy(content);
    bool running = false;
    std::optional<SessionActorConnection> result;
    const auto active = [&] { stopped(cancellation); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"local_host_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return localHost.has_value();
        }},
        {"local_host", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(localHost.has_value()); return std::string(*localHost);
        }},
        {"host_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(world.hosts.size());
        }},
        {"host_address", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); const auto index = std::get<std::int64_t>(args[0]);
            require(index >= 0 && std::uint64_t(index) < world.hosts.size()); return world.hosts[std::size_t(index)].address;
        }},
        {"connection", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); const auto trace = std::get<std::int64_t>(args[0]), cursor = std::get<std::int64_t>(args[1]);
                require(!result && trace >= 0 && trace <= UINT8_MAX && cursor >= INT32_MIN && cursor <= INT32_MAX);
                result = SessionActorConnection{std::uint8_t(trace), std::int32_t(cursor), {}}; return {};
            }},
        {"hop", {ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); const auto &address = std::get<std::string>(args[0]);
            require(result && result->route.size() < 256 && world.findHost(address));
            result->route.push_back(address); return {};
        }}
    };
    try {
        auto instance = content.activate(actorConnectionsTarget,std::move(hosts),cancellation); running = true;
        const std::array<ScriptValue,1> args{name};
        (void)instance->invoke(creation ? "create" : "prepare",args,cancellation);
        running = false; stopped(cancellation); require(!creation || result.has_value()); return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason,"Actor connection policy failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Actor connection policy failed: " + selected.provider); }
}
}
SessionActorConnection createActorConnection(const ContentSet &content, const SessionState &world,
    ActorConnectionKind kind, std::optional<std::string_view> localHost, ScriptCancellation cancellation) {
    return *evaluate(content,world,kind,localHost,true,std::move(cancellation));
}
SessionState prepareActorConnectionHistory(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    ActorHistoryPreparation preparation(content, state, std::move(cancellation));
    preparation.prepareConnections();
    return preparation.takeState();
}
void ActorHistoryPreparation::prepareConnections() try {
    const auto &content = *_content;
    const auto &state = candidate();
    const auto &cancellation = _cancellation;
    stopped(cancellation);
    if (!state.actorWorld) return;
    auto &after = candidate();
    std::optional<bool> preserve;
    for (const auto &actor : state.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        std::optional<SessionActorConnection> *connection;
        ActorConnectionKind kind;
        if (const auto *reference = std::get_if<PersonActor>(&actor)) {
            auto *person = after.findPerson(reference->person); require(person);
            connection = &person->connection; kind = person->agent ? ActorConnectionKind::Agent : ActorConnectionKind::Person;
        } else {
            const auto &mailboxReference = std::get<MailboxActor>(actor);
            const auto mailbox = std::ranges::find(after.actorWorld->mailboxes,mailboxReference.company,&SessionMailboxPerson::company);
            require(mailbox != after.actorWorld->mailboxes.end()); connection = &mailbox->connection; kind = ActorConnectionKind::Mailbox;
        }
        if (!*connection) {
            if (!preserve.has_value()) {
                (void)connectionPolicy(content);
                preserve = preservesHistory(actorConnectionsTarget);
            }
            if (*preserve) break;
            const auto facts = state.actorFacts(actor); require(facts.has_value());
            *connection = evaluate(content,state,kind,facts->localHost,false,cancellation);
        }
    }
    stopped(cancellation);
} catch (...) {
    _state.reset();
    throw;
}
}
