// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/incoming_mail.h"
#include "game/actor_history.h"
#include "game/access_codes.h"
#include "game/mail_rule.h"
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
constexpr std::string_view authoredMailKey = "hacker-elite:mail.authored";

const std::string &authoredValue(const SessionText &text) {
    const auto value = text.arguments.find("value");
    if (text.behavior == mailRuleTarget && text.key == authoredMailKey && text.references.empty() &&
        text.arguments.size() == 1 && value != text.arguments.end())
        if (const auto *literal = std::get_if<std::string>(&value->second)) return *literal;
    throw std::runtime_error("Incoming Player mail requires a captured body");
}

void importGrants(SessionState &state, std::vector<std::string> &links, std::vector<SessionCode> &codes,
                  const MailGrants &grants) {
    for (const auto &address : grants.links) {
        const auto host = std::ranges::find(state.hosts, address, &SessionHost::address);
        if (host == state.hosts.end()) throw std::runtime_error("Mail link requires a known host");
        if (std::ranges::find(links, address) == links.end()) {
            if (links.size() == 256) throw std::runtime_error("Mail recipient link bank is full");
            links.insert(links.begin(), address);
        }
        if (!host->display) host->display = 1;
    }
    for (const auto &code : grants.codes) (void)rememberAccessCode(codes, code);
}

void appendPlayerMail(SessionState &after, MailResponse mail, MailGrants grants, std::optional<FileData> attachment) {
    if (!after.mail) throw std::runtime_error("Player notice delivery requires initialized mail");
    if (after.messages.size() == 256 || after.mail->nextMessageId == UINT32_MAX)
        throw std::runtime_error("Player inbox is full or its identities are exhausted");
    importGrants(after, after.links, after.codes, grants);
    after.messages.push_back({after.mail->nextMessageId++, after.date, "PLAYER", std::move(mail.from),
        std::move(mail.subject), std::move(mail.body), std::move(grants.links), std::move(grants.codes),
        std::move(mail.sender), std::move(attachment)});
    if (const auto &file = after.messages.back().attachment)
        (void)after.gateway.files.insert(*file);
}
}
IncomingMailRule::IncomingMailRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(incomingMailTarget);
    require(selected.requirements.contains("incoming-mail-v1") && !selected.declaration.stateSchema &&
            (selected.declaration.exports.size() == 2 ||
             (selected.declaration.exports.size() == 3 && declaresActorHistoryPreservation(selected))));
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
SessionState prepareActorNotice(const ContentSet &content, const SessionState &state,
    const SessionActorReference &recipient, MailResponse notice, ScriptCancellation cancellation, MailGrants grants) {
    stopped(cancellation); state.validate(content);
    auto after = state;
    appendActorNotice(after, recipient, std::move(notice), std::move(grants));
    after.validate(content);
    stopped(cancellation);
    return after;
}

void appendPlayerNotice(SessionState &after, SessionText from, SessionText subject, SessionText body, std::string sender) {
    appendPlayerMail(after, {std::move(sender), std::move(from), std::move(subject), std::move(body)}, {}, {});
}

void PlayerNoticeDraft::bind(std::vector<ScriptHostFunction> &actions, SessionState &candidate,
                             const std::string &producer, const std::set<std::string> &features) {
    using enum ScriptKind;
    const bool namedArguments = features.contains("pack-event-notice-v2");
    if (namedArguments) {
        bindMailArguments(actions, "notice_text", "notice_integer", [this](std::string_view slot) -> MailText & {
            return mailTextField(_pending, slot);
        });
    } else if (!features.contains("pack-event-notice-v1")) {
        return;
    }
    actions.push_back({"deliver_notice", {String, String, String}, Nil,
        [this, &candidate, producer](auto args) -> ScriptValue {
            const std::array fields{&_pending.from, &_pending.subject, &_pending.body};
            for (std::size_t i = 0; i < fields.size(); ++i) {
                fields[i]->behavior = producer;
                fields[i]->key = std::get<std::string>(args[i]);
            }
            appendPlayerNotice(candidate, std::move(_pending.from), std::move(_pending.subject), std::move(_pending.body));
            _pending = {};
            return {};
        }});
}

void PlayerNoticeDraft::finish() const {
    if (!_pending.from.arguments.empty() || !_pending.subject.arguments.empty() || !_pending.body.arguments.empty())
        throw std::runtime_error("Pack event left inbox notice arguments without delivery");
}

void appendActorNotice(SessionState &after, const SessionActorReference &recipient,
                       MailResponse notice, MailGrants grants, std::optional<FileData> attachment) {
    if (notice.sender.empty() || notice.sender == "PLAYER")
        throw std::runtime_error("Notice delivery requires a non-Player sender");
    if (std::holds_alternative<PlayerActor>(recipient)) {
        appendPlayerMail(after, std::move(notice), std::move(grants), std::move(attachment));
        return;
    }
    if (attachment) throw std::runtime_error("Notice attachments require a Player recipient");
    const auto facts = after.actorFacts(recipient);
    auto *owner = after.findIncomingMail(recipient);
    if (!facts || !owner || !*owner)
        throw std::runtime_error("Notice delivery requires a known non-Player inbox and sender");
    auto &inbox = **owner;
    if (inbox.messages.size() == 256 || inbox.nextMessageId == UINT32_MAX)
        throw std::runtime_error("Incoming inbox is full or its identities are exhausted");
    if (after.mail) for (auto &queued : after.mail->pending) {
        if (queued.mailbox != facts->name || queued.afterIncoming) continue;
        if (!inbox.messages.empty()) throw std::runtime_error("Incoming notice and submission order is unknown");
        // A captured empty inbox proves every existing submission precedes this notice.
        queued.afterIncoming = 0;
    }
    if (const auto *person = std::get_if<PersonActor>(&recipient);
        person && after.findPerson(person->person)->agent && (!grants.links.empty() || !grants.codes.empty())) {
        if (!after.npcWorld) throw std::runtime_error("Notice grants require known Agent history");
        const auto agent = std::ranges::find(after.npcWorld->people, person->person, &SessionNpcPerson::person);
        if (agent == after.npcWorld->people.end()) throw std::runtime_error("Notice grants require a known Agent");
        importGrants(after, agent->links, agent->codes, grants);
    }
    inbox.messages.push_back({inbox.nextMessageId++, after.date, std::string(facts->name),
        std::move(notice.from), std::move(notice.subject), std::move(notice.body), std::move(grants.links),
        std::move(grants.codes), std::move(notice.sender)});
}
SessionText authoredMailText(std::string value) {
    return {std::string(mailRuleTarget), std::string(authoredMailKey), {{"value", std::move(value)}}};
}
SessionDraft capturedPlayerSubmission(const SessionMessage &message) {
    // Grants belong to delivery. A restored inbox head cannot issue them again.
    SessionDraft draft{message.to, {}, authoredValue(message.body), {}};
    draft.validate();
    return draft;
}
void validateIncomingMailGameplay(const SessionState &state) {
    const auto check = [&](const auto &owner, std::string_view name) {
        if (!owner.incomingMail || owner.incomingMail->messages.empty()) return;
        if (!state.actorWorld) throw std::runtime_error("Incoming notices require a known actor cohort");
        for (const auto &message : owner.incomingMail->messages)
            if (message.sender == "PLAYER") (void)capturedPlayerSubmission(message);
        if (state.mail) for (const auto &queued : state.mail->pending)
            if (queued.mailbox == name && !queued.afterIncoming)
                throw std::runtime_error("Incoming notice and submission order is unknown");
    };
    if (state.population) for (const auto &person : state.population->people) check(person, person.name);
    if (state.actorWorld) for (const auto &mailbox : state.actorWorld->mailboxes)
        check(mailbox, state.actorFacts(MailboxActor{mailbox.company})->name);
}
SessionState prepareIncomingMail(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    ActorHistoryPreparation preparation(content, state, std::move(cancellation));
    preparation.prepareIncomingMail();
    return preparation.takeState();
}
void ActorHistoryPreparation::prepareIncomingMail() try {
    const auto &content = *_content;
    const auto &state = candidate();
    const auto &cancellation = _cancellation;
    stopped(cancellation);
    if (!state.actorWorld) return;
    auto &after = candidate();
    std::optional<IncomingMailRule> rule;
    std::optional<bool> preserve;
    for (const auto &actor : state.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        auto *inbox = after.findIncomingMail(actor); require(inbox);
        if (!*inbox) {
            if (!rule) rule.emplace(content, cancellation);
            if (!preserve.has_value()) preserve = preservesHistory(incomingMailTarget);
            if (*preserve) break;
            if (rule->prepare(incomingMailKind(state, actor))) inbox->emplace();
        }
    }
    stopped(cancellation);
} catch (...) {
    _state.reset();
    throw;
}
}
