// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/bank_transfer_access.h"
#include "game/session_file_tool.h"
#include "game/session_security.h"
#include "game/session_storage.h"
#include <variant>

namespace HackerElite {
class GameSession;

struct SetSessionSpeed { unsigned speed; };
struct UpdateSessionWorld { std::uint32_t now; };
struct StoreSessionDraft { SessionDraft draft; };
struct SendSessionMail { SessionDraft draft; std::string locale; };
struct AbandonSessionMission { std::uint32_t id; };
struct DeleteInboxMessage { std::uint64_t revision; std::size_t index; std::uint32_t id; };
struct RequestSessionDocument { std::string id; };
struct RunPackAction { std::string owner, name; const ContentSet &content; };
struct SubmitSessionTransfer {
    BankTransferSubmission submission;
    const ContentSet &content;
    ScriptCancellation cancellation;
};
struct SubmitSessionLoan {
    LoanOperation operation;
    RemoteBankAccount account;
    unsigned rating;
    std::int32_t amount;
    const ContentSet &content;
    ScriptCancellation cancellation;
};

using SessionCommand = std::variant<SetSessionSpeed, UpdateSessionWorld, StoreSessionDraft, SendSessionMail,
                                    AbandonSessionMission, DeleteInboxMessage, RequestSessionDocument, RunPackAction,
                                    FileToolCommand, SubmitSessionTransfer, SubmitSessionLoan>;

// A pending result belongs to one session revision. Its preview is borrowed
// until commit or destruction. Destroying the result rejects the proposal.
class PreparedSessionCommand {
  public:
    PreparedSessionCommand(PreparedSessionCommand &&other) noexcept;
    PreparedSessionCommand(const PreparedSessionCommand &) = delete;
    PreparedSessionCommand &operator=(const PreparedSessionCommand &) = delete;

    // A paused tick has no pending work.
    bool pending() const noexcept { return _owner != nullptr; }
    const SessionState &state() const;
    const SessionSecurityChange *world() const;
    const SessionBankTransfer *bank() const;
    void commit(GameSession &session);
    SessionPublication completeTerminal(GameSession &session, const SessionStorage &storage,
                                        const ContentSet &content);

  private:
    friend class SessionWorldUpdates;
    friend PreparedSessionCommand prepareSessionCommand(GameSession &, SessionCommand);
    struct SpeedChange { unsigned before, after; };
    struct DraftChange { SessionDraft before, after; };
    struct ScheduleChange { WorldSchedule before, after; std::uint32_t date; const ContentSet &content; };
    struct InboxChange { std::vector<SessionMessage> before; std::unique_ptr<SessionState> after; };
    struct BankChange { SessionBankTransfer candidate; const ContentSet &content; };
    using Change = std::variant<std::monostate, SpeedChange, DraftChange, ScheduleChange, InboxChange,
                                SessionSecurityChange, SessionMailSend, FileToolCommand, BankChange>;
    PreparedSessionCommand() = default;
    PreparedSessionCommand(GameSession &session, Change change);
    void requireCurrent(const GameSession &session) const;
    GameSession *_owner = nullptr;
    std::uint64_t _revision = 0;
    Change _change;
};

class SessionRouteEdit {
public:
    enum class Target { Route, SavedRoute };

    SessionRouteEdit(GameSession &session, const ContentSet &content, Target target, std::vector<std::string> addresses);
    SessionRouteEdit(const SessionRouteEdit &) = delete;
    SessionRouteEdit &operator=(const SessionRouteEdit &) = delete;

    const SessionState &state() const;
    void commit(GameSession &session);

private:
    const GameSession *_owner;
    std::uint64_t _revision;
    Target _target;
    bool _connected;
    std::vector<std::string> _route, _savedRoute;
    SessionState _candidate;
};

bool remoteCommandAllowed(const GameSession &session, std::string_view name, std::string_view argument);
PreparedSessionCommand prepareRemoteCommand(GameSession &session, std::string_view name, std::string argument);
PreparedSessionCommand prepareSessionCommand(GameSession &session, SessionCommand command);
} // namespace HackerElite
