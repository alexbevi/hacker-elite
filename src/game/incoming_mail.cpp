// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/incoming_mail.h"
#include <array>
#include <algorithm>

namespace HackerElite {
namespace {
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Incoming mail cancelled");
}
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid incoming-mail contract or actor");
}
}
IncomingMailRule::IncomingMailRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(incomingMailTarget);
    require(selected.requirements.contains("incoming-mail-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2);
    for (const auto name : {"prepare", "consume"}) {
        const auto found = selected.declaration.exports.find(name);
        require(found != selected.declaration.exports.end() &&
                found->second.arguments == std::vector{ScriptKind::String} && found->second.result == ScriptKind::Boolean);
    }
}
bool IncomingMailRule::query(std::string_view operation, std::string_view kind) const {
    stopped(_cancellation);
    require(kind == "person" || kind == "agent" || kind == "mailbox");
    const auto selected = _content->behavior(incomingMailTarget);
    try {
        auto instance = _content->activate(incomingMailTarget, {}, _cancellation);
        const std::array<ScriptValue, 1> args{std::string(kind)};
        const auto result = std::get<bool>(instance->invoke(operation, args, _cancellation));
        stopped(_cancellation); return result;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Incoming mail policy failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Incoming mail policy failed: " + selected.provider);
    }
}
bool IncomingMailRule::prepare(std::string_view kind) const { return query("prepare", kind); }
bool IncomingMailRule::consume(std::string_view kind) const { return query("consume", kind); }
std::string incomingMailKind(const SessionState &state, const SessionActorReference &actor) {
    if (const auto *reference = std::get_if<PersonActor>(&actor)) {
        const auto *person = state.findPerson(reference->person); require(person);
        return person->agent ? "agent" : "person";
    }
    require(std::holds_alternative<MailboxActor>(actor) && state.actorFacts(actor).has_value());
    return "mailbox";
}
void validateIncomingMailGameplay(const SessionState &state) {
    const auto check = [&](const auto &owner, std::string_view name) {
        if (!owner.incomingMail || owner.incomingMail->messages.empty()) return;
        if (!state.actorWorld) throw std::runtime_error("Incoming notices require a known actor cohort");
        for (const auto &message : owner.incomingMail->messages)
            if (message.sender == "PLAYER") throw std::runtime_error("Incoming Player message evaluation is unavailable");
        if (state.mail) for (const auto &queued : state.mail->pending)
            if (queued.mailbox == name && !queued.afterIncoming)
                throw std::runtime_error("Incoming notice and submission order is unknown");
    };
    if (state.population) for (const auto &person : state.population->people) check(person, person.name);
    if (state.actorWorld) for (const auto &mailbox : state.actorWorld->mailboxes)
        check(mailbox, state.actorFacts(MailboxActor{mailbox.company})->name);
}
SessionState prepareIncomingMail(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    stopped(cancellation); state.validate(content);
    if (!state.actorWorld) return state;
    auto after = state;
    std::optional<IncomingMailRule> rule;
    for (const auto &actor : state.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        auto *inbox = after.findIncomingMail(actor); require(inbox);
        if (!*inbox) {
            if (!rule) rule.emplace(content, cancellation);
            if (rule->prepare(incomingMailKind(state, actor))) inbox->emplace();
        }
    }
    stopped(cancellation); after.validate(content); return after;
}
}
