// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_state.h"
#include <algorithm>
#include <set>
#include <utility>
#include <stdexcept>

namespace HackerElite {
SessionPerson *SessionState::findPerson(PersonId id) {
    if (!population) return nullptr;
    const auto found = std::ranges::find(population->people, id, &SessionPerson::id);
    return found == population->people.end() ? nullptr : &*found;
}
const SessionPerson *SessionState::findPerson(PersonId id) const {
    if (!population) return nullptr;
    const auto found = std::ranges::find(population->people, id, &SessionPerson::id);
    return found == population->people.end() ? nullptr : &*found;
}
std::optional<SessionActorFacts> SessionState::actorFacts(const SessionActorReference &actor) const {
    if (std::holds_alternative<PlayerActor>(actor)) {
        SessionRatings ratings{std::int32_t(uplinkRating), std::int32_t(neuromancerRating), std::int32_t(creditRating), {}, {}};
        if (mail) { ratings.uplinkScore = mail->uplinkScore; ratings.neuromancerScore = mail->neuromancerScore; }
        return SessionActorFacts{"PLAYER", "127.0.0.1", npcWorld ? std::optional(npcWorld->playerStatus) : std::nullopt, ratings};
    }
    if (const auto *reference = std::get_if<PersonActor>(&actor)) {
        if (!population) return {};
        const auto person = std::ranges::find(population->people, reference->person, &SessionPerson::id);
        if (person == population->people.end()) return {};
        std::optional<std::int32_t> status;
        if (npcWorld) {
            const auto npc = std::ranges::find(npcWorld->people, reference->person, &SessionNpcPerson::person);
            if (npc != npcWorld->people.end()) status = npc->status;
        }
        return SessionActorFacts{person->name, person->localHost, status, person->ratings};
    }
    if (!companyWorld) return {};
    const auto &reference = std::get<MailboxActor>(actor);
    const auto company = std::ranges::find(companyWorld->companies, reference.company, &SessionCompany::name);
    if (company == companyWorld->companies.end() || company->mailbox.empty()) return {};
    SessionActorFacts result{company->mailbox, {}, {}};
    if (actorWorld) {
        const auto mailbox = std::ranges::find(actorWorld->mailboxes, reference.company, &SessionMailboxPerson::company);
        if (mailbox != actorWorld->mailboxes.end()) {
            if (mailbox->localHost) result.localHost = *mailbox->localHost;
            result.status = mailbox->status;
            result.ratings = mailbox->ratings;
        }
    }
    return result;
}
std::optional<SessionActorReference> SessionState::findActor(std::string_view rawName) const {
    if (actorWorld) for (const auto &actor : actorWorld->order) {
        const auto facts = actorFacts(actor);
        if (facts && facts->name == rawName) return actor;
    }
    return {};
}
const std::optional<SessionActorConnection> *SessionState::findActorConnection(const SessionActorReference &actor) const {
    if (const auto *reference = std::get_if<PersonActor>(&actor)) {
        const auto *person = findPerson(reference->person);
        return person ? &person->connection : nullptr;
    }
    if (const auto *reference = std::get_if<MailboxActor>(&actor); reference && actorWorld) {
        const auto found = std::ranges::find(actorWorld->mailboxes, reference->company, &SessionMailboxPerson::company);
        if (found != actorWorld->mailboxes.end()) return &found->connection;
    }
    return nullptr;
}
std::optional<SessionActorConnection> *SessionState::findActorConnection(const SessionActorReference &actor) {
    return const_cast<std::optional<SessionActorConnection> *>(std::as_const(*this).findActorConnection(actor));
}
const std::optional<SessionIncomingMail> *SessionState::findIncomingMail(const SessionActorReference &actor) const {
    if (const auto *reference = std::get_if<PersonActor>(&actor)) {
        const auto *person = findPerson(reference->person);
        return person ? &person->incomingMail : nullptr;
    }
    if (const auto *reference = std::get_if<MailboxActor>(&actor); reference && actorWorld) {
        const auto found = std::ranges::find(actorWorld->mailboxes, reference->company, &SessionMailboxPerson::company);
        if (found != actorWorld->mailboxes.end()) return &found->incomingMail;
    }
    return nullptr;
}
std::optional<SessionIncomingMail> *SessionState::findIncomingMail(const SessionActorReference &actor) {
    return const_cast<std::optional<SessionIncomingMail> *>(std::as_const(*this).findIncomingMail(actor));
}
void SessionActorWorld::validate(const SessionState &state) const {
    const auto require = [](bool value) {
        if (!value) throw std::runtime_error("Invalid canonical actor cohort");
    };
    require(state.population && state.companyWorld);
    const auto count = std::ranges::count_if(state.companyWorld->companies,
        [](const auto &company) { return !company.mailbox.empty(); });
    require(mailboxes.size() == std::size_t(count) &&
        order.size() == 1 + state.population->people.size() + mailboxes.size() && order.size() <= maxActors);
    std::set<std::string_view> owners;
    for (const auto &mailbox : mailboxes) {
        require(owners.emplace(mailbox.company).second);
        const auto owner = std::ranges::find(state.companyWorld->companies, mailbox.company, &SessionCompany::name);
        require(owner != state.companyWorld->companies.end() && !owner->mailbox.empty());
        require(!mailbox.localHost || state.findHost(*mailbox.localHost));
        require(!mailbox.remoteHost || state.findHost(*mailbox.remoteHost));
    }
    std::set<std::string_view> orderedMailboxes;
    std::map<std::string_view, bool> names;
    std::size_t person = 0;
    for (const auto &reference : order) {
        if (const auto *population = std::get_if<PersonActor>(&reference)) {
            require(person < state.population->people.size() && population->person == state.population->people[person].id);
            ++person;
        }
        const auto facts = state.actorFacts(reference);
        require(facts.has_value());
        const auto *mailbox = std::get_if<MailboxActor>(&reference);
        const auto [name, inserted] = names.emplace(facts->name, mailbox != nullptr);
        require(inserted || (mailbox && name->second));
        if (mailbox) require(orderedMailboxes.emplace(mailbox->company).second);
    }
}
}
