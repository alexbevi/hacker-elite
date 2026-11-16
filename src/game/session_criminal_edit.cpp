// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <algorithm>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::logic_error(why);
}
const SessionComputer &criminalComputer(const SessionState &state) {
    require(state.connected && state.route.size() > 1 && state.criminal && state.criminal->host &&
                state.route.back() == *state.criminal->host,
            "Criminal edit requires the current canonical role");
    const auto *computer = state.findComputer(state.route.back());
    require(computer, "Criminal computer is unavailable");
    return *computer;
}
bool proxyRunning(const SecurityComputer &computer) {
    return std::ranges::any_of(computer.systems,
                               [](const auto &s) { return s.type == 1 && s.enabled && !s.bypassed; });
}
} // namespace
struct SessionCriminalEdit::Data {
    GameSession *owner = nullptr;
    std::uint64_t revision, accessEpoch, securityEpoch;
    std::weak_ptr<TaskRegistry> registry;
    std::shared_ptr<SessionSecurity> security;
    RecordEditAccess outcome = RecordEditAccess::AccessDenied;
    std::unique_ptr<SessionState> before, after;
    ScriptCancellation cancellation;
};
SessionCriminalEdit::SessionCriminalEdit(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionCriminalEdit::SessionCriminalEdit(SessionCriminalEdit &&) noexcept = default;
SessionCriminalEdit &SessionCriminalEdit::operator=(SessionCriminalEdit &&) noexcept = default;
SessionCriminalEdit::~SessionCriminalEdit() = default;
RecordEditAccess SessionCriminalEdit::outcome() const {
    require(bool(_data), "Criminal edit was moved");
    return _data->outcome;
}
const SessionState *SessionCriminalEdit::state() const {
    return _data && _data->owner ? _data->after.get() : nullptr;
}
bool GameSession::canEditCriminalRecords(const ContentSet &content, ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content),
            "Criminal edit permission requires active gameplay");
    (void)criminalComputer(*_state);
    const auto *principal = remotePrincipal();
    if (!principal || !permitsRemote(RemoteOperation::ReadRecords))
        return false;
    return CriminalEditRule(content, std::move(cancellation)).canEdit(principal->security);
}
SessionCriminalEdit GameSession::prepareCriminalEdit(RecordId id, CriminalEditAction action,
                                                     const std::string &conviction, const ContentSet &content,
                                                     ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content),
            "Criminal edit requires active gameplay");
    require(action == CriminalEditAction::Add || action == CriminalEditAction::Clear,
            "Invalid criminal edit action");
    const auto &computer = criminalComputer(*_state);
    const auto *record = computer.records.find(id);
    require(record && record->field("Name") && !record->field("Password"),
            "Criminal edit requires a data record");
    require(!cancellation || !cancellation->load(), "Criminal edit cancelled");
    auto data = std::make_unique<SessionCriminalEdit::Data>();
    data->owner = this;
    data->revision = _revision;
    data->accessEpoch = _accessEpoch;
    data->security = _security;
    data->securityEpoch = _security ? _security->_epoch : 0;
    data->registry = _tasks;
    data->cancellation = cancellation;
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(*_state);
    const auto *principal = remotePrincipal();
    if (principal && permitsRemote(RemoteOperation::ReadRecords)) {
        const auto *security = securityComputer();
        require(security, "Criminal edit requires current connection security");
        const auto *history = record->field("Convictions");
        const auto candidate = CriminalEditRule(content, cancellation)
                                   .change(action, principal->security, proxyRunning(*security),
                                           history ? std::optional(*history) : std::nullopt, conviction);
        data->outcome = candidate.outcome;
        if (candidate.history) {
            auto &bank = std::ranges::find(data->after->companyWorld->computers, computer.address,
                                           &SessionComputer::address)
                             ->records;
            require(bank.setField(id, "Convictions", *candidate.history), "Criminal record disappeared");
        }
    }
    data->after->validate(content);
    require(!cancellation || !cancellation->load(), "Criminal edit cancelled");
    return SessionCriminalEdit(std::move(data));
}
void GameSession::commitCriminalEdit(SessionCriminalEdit &edit, const ContentSet &content) {
    const auto *data = edit._data.get();
    require(data && data->owner == this && data->outcome == RecordEditAccess::Allowed && _state &&
                data->after && usesGameplay(content) && data->revision == _revision &&
                data->accessEpoch == _accessEpoch && data->registry.lock() == _tasks && _tasks &&
                _tasks->active() && data->security == _security && _security &&
                data->securityEpoch == _security->_epoch &&
                (!data->cancellation || !data->cancellation->load()) && remotePrincipal() &&
                _state->sameWorld(*data->before),
            "Criminal edit is stale, denied, consumed or cancelled");
    const auto &computer = criminalComputer(*_state);
    auto &before =
        std::ranges::find(_state->companyWorld->computers, computer.address, &SessionComputer::address)
            ->records;
    auto &after =
        std::ranges::find(data->after->companyWorld->computers, computer.address, &SessionComputer::address)
            ->records;
    static_assert(std::is_nothrow_swappable_v<RecordBank>);
    std::swap(before, after);
    edit._data->owner = nullptr;
}
} // namespace HackerElite
