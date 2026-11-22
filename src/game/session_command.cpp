// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_command.h"
#include "game/game_session.h"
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
const SessionState &PreparedSessionCommand::state() const {
    if (const auto *candidate = world()) return candidate->state();
    if (pending())
        if (const auto *mail = std::get_if<SessionMailSend>(&_change)) return mail->state();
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
    } else if (auto *world = std::get_if<SessionSecurityChange>(&_change)) {
        session.commitSecurity(*world);
    } else if (auto *tool = std::get_if<FileToolCommand>(&_change)) {
        applyFileToolCommand(session, std::move(*tool));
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
    if (auto *tool = std::get_if<FileToolCommand>(&command))
        return {session, std::move(*tool)};
    const auto &document = std::get<RequestSessionDocument>(command);
    return {session, session.prepareDocumentMail(document.subject, document.body)};
}
} // namespace HackerElite
