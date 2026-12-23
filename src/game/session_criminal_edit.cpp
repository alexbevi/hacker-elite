// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include <algorithm>
#include <array>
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
constexpr auto arrestRule = "hacker-elite:records.criminal-arrest";
std::unique_ptr<BehaviorInstance> activateArrestRule(const ContentSet &content,
    std::vector<ScriptHostFunction> hosts = {}, ScriptCancellation cancellation = {}) {
    const auto selected = content.behavior(arrestRule);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> input, ScriptKind result) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == input && found->second.result == result;
    };
    require(selected.requirements.contains("criminal-arrest-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && matches("visible", {ScriptKind::Integer}, ScriptKind::Boolean) &&
                matches("authorise", {ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::String},
                        ScriptKind::String), "Invalid criminal arrest contract");
    return content.activate(arrestRule, std::move(hosts), cancellation);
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
    bool arrest = false;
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
std::unique_ptr<SessionCriminalEdit::Data> GameSession::captureCriminalEdit(ScriptCancellation cancellation) {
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
    return data;
}
bool GameSession::canAuthoriseArrest(const ContentSet &content) {
    require(_state && _state->bootComplete && usesGameplay(content), "Arrest permission requires active gameplay");
    (void)criminalComputer(*_state);
    const auto *principal = remotePrincipal();
    if (!content.providers().contains(arrestRule) || !principal || !permitsRemote(RemoteOperation::ReadRecords))
        return false;
    const std::array<ScriptValue, 1> args{std::int64_t(principal->security)};
    return std::get<bool>(activateArrestRule(content)->invoke("visible", args));
}
SessionCriminalEdit GameSession::prepareCriminalArrest(RecordId id, const ContentSet &content,
                                                       ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content), "Arrest requires active gameplay");
    require(!cancellation || !cancellation->load(), "Criminal arrest cancelled");
    const auto &computer = criminalComputer(*_state);
    const auto *record = computer.records.find(id);
    require(record && record->field("Name") && !record->field("Password"), "Arrest requires a data record");
    auto data = captureCriminalEdit(cancellation);
    data->arrest = true;
    const auto *principal = remotePrincipal();
    if (!principal || !permitsRemote(RemoteOperation::ReadRecords))
        return SessionCriminalEdit(std::move(data));
    const auto *security = securityComputer();
    require(security, "Arrest requires current connection security");
    const auto *history = record->field("Convictions");
    std::optional<std::pair<std::uint32_t, std::uint32_t>> dates;
    bool running = false;
    std::vector<ScriptHostFunction> hosts{
        {"schedule", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
         [&](std::span<const ScriptValue> args) -> ScriptValue {
             const auto arrest = std::get<std::int64_t>(args[0]);
             const auto warning = std::get<std::int64_t>(args[1]);
             require(running && !dates && warning > 0 && arrest > warning &&
                         arrest <= UINT32_MAX - data->before->date,
                     "Invalid criminal arrest deadlines");
             dates.emplace(data->before->date + static_cast<std::uint32_t>(arrest),
                           data->before->date + static_cast<std::uint32_t>(warning));
             return {};
         }}
    };
    auto rule = activateArrestRule(content, std::move(hosts), cancellation);
    const std::array<ScriptValue, 4> args{std::int64_t(principal->security), proxyRunning(*security),
                                         history != nullptr, history ? *history : std::string{}};
    running = true;
    const auto result = std::get<std::string>(rule->invoke("authorise", args, cancellation));
    running = false;
    require((result == "allowed" && dates) || (!dates && (result == "denied" || result == "proxy-denied")),
            "Invalid criminal arrest outcome");
    if (dates) {
        require(data->after->worldSchedule.has_value(), "Arrest needs a known legal schedule");
        LegalEventRequests events(*data->after->worldSchedule);
        WorldEvent event{WorldEventKind::Arrest, dates->first, 0};
        event.legal = PersonLegalEventData{*record->field("Name"),
            {arrestRule, "hacker-elite:remote.criminal.arrest.reason", {}}};
        const auto handle = events.create(std::move(event));
        events.schedule(handle);
        events.warning(handle, dates->second);
        data->after->validate(content);
        data->outcome = RecordEditAccess::Allowed;
    } else if (result == "proxy-denied") data->outcome = RecordEditAccess::ProxyDenied;
    require(!cancellation || !cancellation->load(), "Criminal arrest cancelled");
    return SessionCriminalEdit(std::move(data));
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
    auto data = captureCriminalEdit(cancellation);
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
    if (data->arrest) {
        require(permitsRemote(RemoteOperation::ReadRecords) && data->accessEpoch == _accessEpoch,
                "Criminal arrest authority changed");
        require(_state->worldSchedule && data->after->worldSchedule, "Arrest needs a known legal schedule");
        swap(*_state->worldSchedule, *data->after->worldSchedule);
        edit._data->owner = nullptr;
        return;
    }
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
