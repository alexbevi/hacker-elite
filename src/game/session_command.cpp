// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_command.h"
#include "game/game_session.h"
#include "game/pack_simulation.h"
#include "debug/log.h"

#include <utility>

namespace HackerElite {
PreparedSessionCommand::PreparedSessionCommand(GameSession &session, Change change)
    : _owner(&session), _revision(session.revision()), _change(std::move(change)) {}
PreparedSessionCommand::PreparedSessionCommand(PreparedSessionCommand &&other) noexcept
    : _owner(std::exchange(other._owner, nullptr)), _revision(other._revision), _change(std::move(other._change)) {}

void PreparedSessionCommand::requireCurrent(const GameSession &session) const {
    if (_owner != &session || _revision != session.revision() || !session.state())
        throw std::logic_error("Session command is stale, consumed or belongs to another session");
}
const SessionSecurityChange *PreparedSessionCommand::world() const {
    return pending() ? std::get_if<SessionSecurityChange>(&_change) : nullptr;
}
const SessionBankTransfer *PreparedSessionCommand::bank() const {
    const auto *change = pending() ? std::get_if<BankChange>(&_change) : nullptr;
    return change ? &change->candidate : nullptr;
}
const SessionState &PreparedSessionCommand::state() const {
    if (const auto *candidate = world()) return candidate->state();
    if (const auto *candidate = bank())
        if (const auto *preview = candidate->state()) return *preview;
    if (pending()) {
        if (const auto *mail = std::get_if<SessionMailSend>(&_change)) return mail->state();
        if (const auto *inbox = std::get_if<InboxChange>(&_change)) return *inbox->after;
    }
    throw std::logic_error("Session command has no world preview");
}
void PreparedSessionCommand::commit(GameSession &session) {
    requireCurrent(session);
    if (const auto *speed = std::get_if<SpeedChange>(&_change)) {
        if (session.state()->speed != speed->before)
            throw std::logic_error("Session speed changed before publication");
        session.state()->speed = speed->after;
        if (speed->before != speed->after)
            HE_DEBUG(2, Debug::Component::World, "Game speed changed previous=%u current=%u", speed->before, speed->after);
    } else if (auto *draft = std::get_if<DraftChange>(&_change)) {
        if (session.state()->draft != draft->before)
            throw std::logic_error("Session draft changed before publication");
        session.state()->draft = std::move(draft->after);
    } else if (const auto *schedule = std::get_if<ScheduleChange>(&_change)) {
        auto &live = *session.state();
        if (!live.bootComplete || live.obituary || live.date != schedule->date ||
            live.worldSchedule != schedule->before || !session.usesGameplay(schedule->content))
            throw std::logic_error("Pack action inputs changed before publication");
        auto candidate = live;
        candidate.worldSchedule = schedule->after;
        (void)encodeSessionRecord(candidate, schedule->content);
        live.worldSchedule.swap(candidate.worldSchedule);
    } else if (auto *inbox = std::get_if<InboxChange>(&_change)) {
        auto &live = *session.state();
        if (!live.bootComplete || live.obituary || live.messages != inbox->before)
            throw std::logic_error("Inbox changed before deletion");
        live.messages.swap(inbox->after->messages);
    } else if (auto *world = std::get_if<SessionSecurityChange>(&_change)) {
        session.commitSecurity(*world);
    } else if (auto *tool = std::get_if<FileToolCommand>(&_change)) {
        applyFileToolCommand(session, std::move(*tool));
    } else if (auto *payment = std::get_if<BankChange>(&_change)) {
        session.commitBankTransfer(payment->candidate, payment->content);
    } else {
        session.commitMailSend(std::get<SessionMailSend>(_change));
    }
    _owner = nullptr;
}
SessionPublication PreparedSessionCommand::completeTerminal(GameSession &session, const SessionStorage &storage,
                                                            const ContentSet &content) {
    requireCurrent(session);
    auto result = session.completeTerminal(std::get<SessionSecurityChange>(_change), storage, content);
    _owner = nullptr;
    return result;
}

SessionRouteEdit::SessionRouteEdit(GameSession &session, const ContentSet &content, Target target,
                                   std::vector<std::string> addresses)
    : _owner(&session), _revision(session.revision()), _target(target) {
    const auto *state = std::as_const(session).state();
    if (!state || !state->bootComplete || state->obituary || (state->connected && target == Target::Route))
        throw std::logic_error("Route edit requires an active session and a writable route");
    _connected = state->connected;
    _route = state->route;
    _savedRoute = state->savedRoute;
    _candidate = *state;
    auto &route = target == Target::Route ? _candidate.route : _candidate.savedRoute;
    route = std::move(addresses);
    _candidate.validate(content);
}
const SessionState &SessionRouteEdit::state() const {
    if (!_owner)
        throw std::logic_error("Route edit has no preview");
    return _candidate;
}
void SessionRouteEdit::commit(GameSession &session) {
    auto *state = session.state();
    if (_owner != &session || _revision != session.revision() || !state || !state->bootComplete ||
        state->obituary || state->connected != _connected || state->route != _route || state->savedRoute != _savedRoute)
        throw std::logic_error("Route edit is stale, consumed or belongs to another session");
    if (_target == Target::Route)
        state->route.swap(_candidate.route);
    else
        state->savedRoute.swap(_candidate.savedRoute);
    _owner = nullptr;
}

bool remoteCommandAllowed(const GameSession &session, std::string_view name, std::string_view argument) {
    if (name == "document.mail") return session.canMailDocument(argument);
    throw std::invalid_argument("Unknown remote command");
}

PreparedSessionCommand prepareRemoteCommand(GameSession &session, std::string_view name, std::string argument) {
    if (name == "document.mail") return prepareSessionCommand(session, RequestSessionDocument{std::move(argument)});
    throw std::invalid_argument("Unknown remote command");
}

PreparedSessionCommand prepareSessionCommand(GameSession &session, SessionCommand command) {
    if (const auto *speed = std::get_if<SetSessionSpeed>(&command)) {
        if (!session.state() || speed->speed > 4)
            throw std::logic_error("Speed selection requires an active session and a supported speed");
        return {session, PreparedSessionCommand::SpeedChange{session.state()->speed, speed->speed}};
    }
    if (const auto *tick = std::get_if<UpdateSessionWorld>(&command)) {
        if (!session.state()) throw std::logic_error("World tick requires an active session");
        if (!session.state()->speed) return {};
        return {session, session.prepareLiveWorldUpdate(tick->now)};
    }
    if (auto *draft = std::get_if<StoreSessionDraft>(&command)) {
        if (!session.state()) throw std::logic_error("Storing a draft requires an active session");
        draft->draft.validate();
        return {session, PreparedSessionCommand::DraftChange{session.state()->draft, std::move(draft->draft)}};
    }
    if (auto *mail = std::get_if<SendSessionMail>(&command))
        return {session, session.prepareMailSend(std::move(mail->draft), mail->locale)};
    if (const auto *mission = std::get_if<AbandonSessionMission>(&command))
        return {session, session.prepareMissionAbandonment(mission->id)};
    if (const auto *deleteMail = std::get_if<DeleteInboxMessage>(&command)) {
        const auto *state = session.state();
        if (!state || !state->bootComplete || state->obituary || deleteMail->revision != session.revision() ||
            deleteMail->index >= state->messages.size() || state->messages[deleteMail->index].id != deleteMail->id)
            throw std::logic_error("Inbox deletion requires a current message");
        PreparedSessionCommand::InboxChange change{state->messages, std::make_unique<SessionState>(*state)};
        auto &messages = change.after->messages;
        messages.erase(messages.begin() + deleteMail->index);
        return {session, std::move(change)};
    }
    if (auto *tool = std::get_if<FileToolCommand>(&command))
        return {session, std::move(*tool)};
    if (const auto *action = std::get_if<RunPackAction>(&command)) {
        const auto *state = session.state();
        if (!state || !state->bootComplete || state->obituary || !state->worldSchedule ||
            !session.usesGameplay(action->content))
            throw std::logic_error("Pack action requires an active session with matching gameplay");
        PreparedSessionCommand::ScheduleChange change{
            *state->worldSchedule, *state->worldSchedule, state->date, action->content};
        runPackAction(action->content, change.after, change.date, action->owner, action->name);
        return {session, std::move(change)};
    }
    if (auto *transfer = std::get_if<SubmitSessionTransfer>(&command)) {
        return {session, PreparedSessionCommand::BankChange{
            session.prepareBankTransfer(transfer->submission, transfer->content, std::move(transfer->cancellation)),
            transfer->content}};
    }
    if (auto *loan = std::get_if<SubmitSessionLoan>(&command)) {
        const auto *state = session.state();
        if (!state || !state->speed || state->creditRating != loan->rating || loan->amount <= 0)
            throw std::logic_error("Loan command requires a current quote, running session and positive amount");
        auto change = loan->operation == LoanOperation::Borrow
            ? session.prepareLoanBorrowing(loan->account, loan->amount, loan->content, std::move(loan->cancellation))
            : session.prepareLoanRepayment(loan->account, loan->amount, loan->content, std::move(loan->cancellation));
        return {session, PreparedSessionCommand::BankChange{std::move(change), loan->content}};
    }
    const auto &document = std::get<RequestSessionDocument>(command);
    return {session, session.prepareDocumentMail(document.id)};
}
} // namespace HackerElite
