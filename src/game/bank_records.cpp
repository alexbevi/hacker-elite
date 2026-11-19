// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_records.h"
#include "game/game_session.h"
#include "game/access_log_rule.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::logic_error(why); }
const SessionComputer &bankComputer(const SessionState &state) {
    require(state.connected && state.route.size() > 1, "Bank records require a connected route");
    const auto *computer = state.findComputer(state.route.back());
    require(computer && computer->security.type == 8 && state.findFinancialBank(computer->address),
            "Bank records require a declared financial bank");
    return *computer;
}
} // namespace
struct SessionBankRecords::Data {
    GameSession *owner = nullptr;
    std::uint64_t revision = 0, accessEpoch = 0, securityEpoch = 0;
    std::weak_ptr<TaskRegistry> registry;
    std::shared_ptr<SessionSecurity> security;
    ScriptCancellation cancellation;
    RecordEditAccess outcome = RecordEditAccess::Allowed;
    bool commit = false;
    bool logHandled = false;
    std::unique_ptr<SessionState> before, after;
    std::optional<SessionCompanyWorld> authority;
    std::optional<BankRecordView> view;
    std::string permissionProvider, logProvider;
    std::size_t logsAdded = 0;
};
SessionBankRecords::SessionBankRecords(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionBankRecords::SessionBankRecords(SessionBankRecords &&) noexcept = default;
SessionBankRecords &SessionBankRecords::operator=(SessionBankRecords &&) noexcept = default;
SessionBankRecords::~SessionBankRecords() = default;
RecordEditAccess SessionBankRecords::outcome() const {
    require(bool(_data), "Bank record candidate was moved"); return _data->outcome;
}
const BankRecordView &SessionBankRecords::view() const {
    require(_data && _data->view, "Bank record candidate has no display"); return *_data->view;
}
const SessionState *SessionBankRecords::state() const { return _data && _data->owner ? _data->after.get() : nullptr; }

BankRecordView GameSession::captureBankRecord(const SessionState &state, std::size_t ordinal) const {
    const auto &computer = bankComputer(state);
    BankRecordView result;
    result._address = computer.address; result._title = computer.company;
    result._ordinal = ordinal; result._count = computer.records.entries().size();
    if (ordinal >= result._count) return result;
    const auto &record = computer.records.entries()[ordinal];
    result._id = record.id; result._source = record.fields;
    std::optional<FinancialAccountSummary> account;
    if (const auto *key = record.field("Account Number")) {
        std::int32_t number;
        const auto parsed = std::from_chars(key->data(), key->data() + key->size(), number);
        if (parsed.ec == std::errc{} && parsed.ptr == key->data() + key->size() && *key == std::to_string(number))
            account = state.financialAccount({computer.address, number});
    }
    const auto field = [&](const std::string &key, const std::string &value) {
        result._fields.push_back({key, key == "Name" && account ? std::string(account->owner) : value,
                                  1 + int(std::ranges::count(value, '\n'))});
    };
    // Saved maps lack native insertion history; retain the native bank defaults first.
    constexpr std::array order{"Name", "Account Number", "Password", "Security"};
    for (const auto *key : order) if (const auto *value = record.field(key)) field(key, *value);
    for (const auto &[key, value] : record.fields)
        if (std::ranges::find(order, key) == order.end()) field(key, value);
    return result;
}
std::optional<BankRecordView> GameSession::remoteBankRecord(std::size_t ordinal) {
    if (!_state || !permitsRemote(RemoteOperation::ReadRecords)) return {};
    const auto &computer = bankComputer(*_state);
    if (ordinal && ordinal >= computer.records.entries().size()) return {};
    return captureBankRecord(*_state, ordinal);
}
SessionBankRecords GameSession::prepareBankRecords(const ContentSet &content, ScriptCancellation cancellation) {
    return prepareBankRecordsChange(nullptr, content, std::move(cancellation));
}
SessionBankRecords GameSession::prepareBankRecordCommit(const BankRecordView &view, const ContentSet &content,
                                                       ScriptCancellation cancellation) {
    return prepareBankRecordsChange(&view, content, std::move(cancellation));
}
SessionBankRecords GameSession::prepareBankRecordsChange(const BankRecordView *view, const ContentSet &content,
                                                        ScriptCancellation cancellation) {
    require(_state && _state->bootComplete && usesGameplay(content) && _security &&
                (!cancellation || !cancellation->load()) && permitsRemote(RemoteOperation::ReadRecords),
            "Bank records require current administration authority");
    const auto &computer = bankComputer(*_state);
    auto data = std::make_unique<SessionBankRecords::Data>();
    data->owner = this; data->revision = _revision; data->accessEpoch = _accessEpoch;
    data->security = _security; data->securityEpoch = _security->_epoch; data->registry = _tasks;
    data->cancellation = cancellation; data->commit = view != nullptr;
    data->permissionProvider = content.behavior("org.hackerelite.base:world.authentication").provider;
    data->before = std::make_unique<SessionState>(*_state); data->after = std::make_unique<SessionState>(*_state);
    auto &after = *std::ranges::find(data->after->companyWorld->computers, computer.address, &SessionComputer::address);
    if (view) {
        require(view->_address == computer.address, "Bank record display belongs to another bank");
        const auto *security = securityComputer();
        require(security, "Bank record Commit requires live security");
        const bool proxy = std::ranges::any_of(security->systems, [](const auto &s) {
            return s.type == 1 && s.enabled && !s.bypassed;
        });
        constexpr auto permission = "org.hackerelite.base:records.bank-access";
        data->permissionProvider = content.behavior(permission).provider;
        data->outcome = recordEditAccess(content, permission, "bank-record-access-v1", RecordEditAction::Commit,
                                         remotePrincipal()->security, proxy, cancellation);
        if (data->outcome != RecordEditAccess::Allowed)
            HE_DEBUG(1, Debug::Component::Tracing,
                     "Bank record Commit preparation denied target=%s ordinal=%zu reason=%s provider=%s",
                     computer.address.c_str(),view->ordinal(),
                     data->outcome == RecordEditAccess::ProxyDenied ? "proxy" : "access",data->permissionProvider.c_str());
        data->view = *view;
        if (data->outcome == RecordEditAccess::Allowed) {
            require(view->_ordinal < after.records.entries().size() &&
                        after.records.entries()[view->_ordinal].id == view->_id &&
                        after.records.entries()[view->_ordinal].fields == view->_source,
                    "Bank record display is missing or stale");
            for (const auto &field : view->_fields)
                require(after.records.setField(view->_id, field.key, field.value), "Bank record disappeared");
            data->view->_source = after.records.find(view->_id)->fields;
        }
    }
    if (data->outcome == RecordEditAccess::Allowed) {
        AccessLogRule logs(content, cancellation); data->logProvider = logs.provider();
        const auto count = after.logs ? after.logs->entries().size() : 0;
        data->logHandled = logs.evaluate(*data->after, view ? AccessLogEvent::RecordCommit : AccessLogEvent::Records,
                                         {.record = view ? std::int32_t(view->_ordinal) : 0});
        const auto *logged = data->after->findComputer(computer.address);
        data->logsAdded = logged->logs ? logged->logs->entries().size() - count : 0;
    }
    if (!view) data->view = captureBankRecord(*data->after, 0);
    data->after->validate(content); data->authority = data->after->companyWorld;
    require(!cancellation || !cancellation->load(), "Bank records preparation cancelled");
    return SessionBankRecords(std::move(data));
}
void GameSession::commitBankRecords(SessionBankRecords &change, const ContentSet &content) {
    auto *data = change._data.get();
    require(data && data->owner == this && data->outcome == RecordEditAccess::Allowed && _state &&
                usesGameplay(content) && data->revision == _revision && data->accessEpoch == _accessEpoch &&
                data->registry.lock() == _tasks && _tasks && _tasks->active() && data->security == _security &&
                _security && data->securityEpoch == _security->_epoch &&
                (!data->cancellation || !data->cancellation->load()) && remotePrincipal() &&
                _state->sameWorld(*data->before), "Bank records publication is stale, denied, consumed or cancelled");
    auto &before = *std::ranges::find(_state->companyWorld->computers, data->view->address(), &SessionComputer::address);
    auto &after = *std::ranges::find(data->after->companyWorld->computers, before.address, &SessionComputer::address);
    static_assert(std::is_nothrow_swappable_v<RecordBank> && std::is_nothrow_swappable_v<std::optional<AccessLogBank>>);
    std::swap(before.records, after.records); before.logs.swap(after.logs);
    _authentication->commitWorld(data->authority); data->owner = nullptr;
    HE_DEBUG(2, Debug::Component::Tracing,
             "Bank records published operation=%s target=%s ordinal=%zu record=%llu fields=%zu appended=%zu scope=%s log-provider=%s permission-provider=%s",
             data->commit ? "commit" : "entry", before.address.c_str(), data->view->ordinal(),
             static_cast<unsigned long long>(data->view->id()), data->view->fields().size(), data->logsAdded,
             data->logHandled ? "handled" : "unavailable",data->logProvider.c_str(), data->permissionProvider.c_str());
}
} // namespace HackerElite
