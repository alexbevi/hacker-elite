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
void validateArrestRule(const ResolvedBehavior &selected) {
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> input, ScriptKind result) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == input && found->second.result == result;
    };
    require(selected.requirements.contains("criminal-arrest-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && matches("visible", {ScriptKind::Integer}, ScriptKind::Boolean) &&
                matches("authorise", {ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::String},
                        ScriptKind::String), "Invalid criminal arrest contract");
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
    std::optional<std::uint32_t> arrestAt;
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
std::optional<std::uint32_t> SessionCriminalEdit::arrestDeadline() const {
    return _data && _data->owner ? _data->arrestAt : std::nullopt;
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
    validateArrestRule(content.behavior(arrestRule));
    return std::get<bool>(content.activate(arrestRule)->invoke("visible", args));
}
SessionCriminalEdit GameSession::prepareCriminalArrest(RecordId id, const ContentSet &content,
                                                       ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content), "Arrest requires active gameplay");
    require(!cancellation || !cancellation->load(), "Criminal arrest cancelled");
    const auto &computer = criminalComputer(*_state);
    const auto *record = computer.records.find(id);
    require(record && record->field("Name") && !record->field("Password"), "Arrest requires a data record");
    auto data = captureCriminalEdit(cancellation);
    const auto *principal = remotePrincipal();
    if (!principal || !permitsRemote(RemoteOperation::ReadRecords))
        return SessionCriminalEdit(std::move(data));
    const auto *security = securityComputer();
    require(security, "Arrest requires current connection security");
    const auto *history = record->field("Convictions");
    const auto selected = content.behavior(arrestRule);
    validateArrestRule(selected);
    std::optional<LegalEventRequests> events;
    std::optional<std::int64_t> handle;
    std::uint32_t arrestAt = 0;
    bool scheduled = false, warned = false;
    bool running = false;
    const auto deadline = [&](const ScriptValue &value) {
        const auto delay = std::get<std::int64_t>(value);
        require(delay > 0 && delay <= UINT32_MAX - data->before->date, "Invalid criminal arrest delay");
        return data->before->date + static_cast<std::uint32_t>(delay);
    };
    const auto capture = [&](std::uint32_t date, std::string key) {
        require(running && !handle && data->after->worldSchedule, "Criminal arrest needs one capture and a legal schedule");
        SessionText reason{arrestRule, std::move(key), {}};
        (void)formatSessionText(content, "en", reason);
        events.emplace(*data->after->worldSchedule);
        handle = events->createLegal(arrestEventName, date, {*record->field("Name"), std::move(reason)});
        arrestAt = date;
        return *handle;
    };
    const auto schedule = [&](std::int64_t request) {
        require(running && handle == request && !scheduled, "Invalid criminal arrest request");
        events->schedule(request);
        scheduled = true;
    };
    const auto warning = [&](std::int64_t request, std::uint32_t date) {
        require(running && handle == request && !warned && date < arrestAt, "Invalid criminal arrest warning");
        events->warning(request, date);
        warned = true;
    };
    using enum ScriptKind;
    std::vector<ScriptHostFunction> hosts;
    if (selected.requirements.contains("criminal-arrest-scheduling-v2")) {
        hosts = {
            {"arrest", {Integer, String}, Integer, [&](auto args) {
                return capture(deadline(args[0]), std::get<std::string>(args[1]));
            }},
            {"schedule", {Integer}, Nil, [&](auto args) -> ScriptValue {
                schedule(std::get<std::int64_t>(args[0]));
                return {};
            }},
            {"warning", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                warning(std::get<std::int64_t>(args[0]), deadline(args[1]));
                return {};
            }},
        };
    } else {
        hosts.push_back({"schedule", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto request = capture(deadline(args[0]), "hacker-elite:remote.criminal.arrest.reason");
            schedule(request);
            warning(request, deadline(args[1]));
            return {};
        }});
    }
    auto rule = content.activate(arrestRule, std::move(hosts), cancellation);
    const std::array<ScriptValue, 4> args{std::int64_t(principal->security), proxyRunning(*security),
                                         history != nullptr, history ? *history : std::string{}};
    running = true;
    const auto result = std::get<std::string>(rule->invoke("authorise", args, cancellation));
    running = false;
    require((result == "allowed" && scheduled && warned) || (!handle && (result == "denied" || result == "proxy-denied")),
            "Invalid criminal arrest outcome");
    if (scheduled) {
        data->after->validate(content);
        data->outcome = RecordEditAccess::Allowed;
        data->arrestAt = arrestAt;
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
    if (data->arrestAt) {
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
