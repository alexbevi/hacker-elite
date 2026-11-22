// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/access_codes.h"
#include "game/session_random.h"
#include "game/session_record.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <limits>

namespace HackerElite {
namespace {
constexpr auto marketRegistration = "org.hackerelite.base:world.stock-market-registration";
constexpr auto bankRegistration = "org.hackerelite.base:world.bank-account-opening";
constexpr std::size_t maxInput = 65536;
constexpr auto marketRole = InitializedComputerRole::StockMarket;

bool validField(std::string_view value, std::size_t limit) {
    return value.size() <= limit && value.find('\0') == value.npos && validUtf8(value);
}
ScriptValue utf8Prefix(std::span<const ScriptValue> values) {
    const auto &value = std::get<std::string>(values[0]);
    const auto length = std::get<std::int64_t>(values[1]);
    if (!validField(value, maxInput) || length < 0 || static_cast<std::uint64_t>(length) > maxInput)
        throw std::invalid_argument("Invalid registration text prefix");
    auto end = std::min(value.size(), static_cast<std::size_t>(length));
    while (end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
    return value.substr(0, end);
}
bool runRegistration(const ContentSet &content, std::string_view target,
                     const std::array<std::string_view, 3> &input, std::vector<ScriptHostFunction> hosts,
                     const ScriptCancellation &cancellation) {
    if (!std::ranges::all_of(input, [](auto text) { return validField(text, maxInput); }))
        throw std::invalid_argument("Invalid registration fields");

    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("register");
    if (selected.declaration.stateSchema || entry == exports.end() ||
        entry->second.arguments != std::vector{String, String, String} || entry->second.result != Boolean)
        throw std::logic_error("Invalid account registration provider");

    hosts.push_back({"utf8_prefix", {String, Integer}, String, utf8Prefix});
    bool active = false;
    for (auto &host : hosts) {
        host.call = [&, call = std::move(host.call)](auto values) {
            if (!active) throw std::logic_error("Registration hosts require an active call");
            return call(values);
        };
    }
    try {
        auto rule = content.activate(target, std::move(hosts), cancellation);
        const std::array<ScriptValue, 3> fields{std::string(input[0]), std::string(input[1]), std::string(input[2])};
        active = true;
        const auto accepted = std::get<bool>(rule->invoke("register", fields, cancellation));
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Registration cancelled");
        return accepted;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Account registration failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Account registration failed: " + selected.provider);
    }
}
std::optional<SessionComputerAccount> registerMarketAccount(const std::array<std::string_view, 3> &fields,
        const ContentSet &content, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    std::optional<SessionComputerAccount> accepted;
    std::vector<ScriptHostFunction> hosts{
        {"accept", {String, String, Integer}, Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &user = std::get<std::string>(values[0]), &code = std::get<std::string>(values[1]);
            const auto security = std::get<std::int64_t>(values[2]);
            if (accepted || !validField(user, 32) || !validField(code, 32) ||
                security < 0 || security > INT32_MAX)
                throw std::invalid_argument("Invalid market registration outcome");
            accepted = SessionComputerAccount{user, code, static_cast<std::int32_t>(security)};
            return {};
        }}
    };
    const bool success = runRegistration(content, marketRegistration, fields, std::move(hosts), cancellation);
    if (success != accepted.has_value())
        throw std::runtime_error("Invalid market registration outcome");
    return accepted;
}
struct BankOpening {
    std::string holder, password;
    std::int32_t number, balance, loan;
};
std::int32_t signedValue(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    if (number < INT32_MIN || number > INT32_MAX)
        throw std::invalid_argument("Bank registration value is out of range");
    return static_cast<std::int32_t>(number);
}
std::optional<BankOpening> registerBankAccount(const std::array<std::string_view, 3> &fields, const ContentSet &content,
        const SessionState &state, const FinancialBank &bank, const ScriptCancellation &cancellation,
        SessionRandom &random) {
    using enum ScriptKind;
    std::optional<BankOpening> accepted;
    std::vector<ScriptHostFunction> hosts{
        {"bank_cursor", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(*bank.previousNumber()); }},
        {"bank_has", {Integer}, Boolean, [&](auto args) -> ScriptValue { return bank.find(signedValue(args[0])) != nullptr; }},
        {"holder_exists", {String}, Boolean, [&](auto args) -> ScriptValue {
            const auto &holder = std::get<std::string>(args[0]);
            return std::ranges::any_of(bank.entries(), [&](const auto &entry) {
                const auto account = state.financialAccount({state.route.back(), entry.number});
                if (!account) throw std::logic_error("Bank registration account has no holder");
                return account->owner == holder;
            });
        }},
        {"random", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(random.draw(signedValue(args[0]), signedValue(args[1])));
        }},
        {"accept", {String, String, Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto &holder = std::get<std::string>(args[0]), &code = std::get<std::string>(args[1]);
            if (accepted || holder.empty() || code.empty() || !validField(holder, 32) || !validField(code, 32))
                throw std::invalid_argument("Invalid bank registration outcome");
            accepted = BankOpening{holder, code, signedValue(args[2]), signedValue(args[3]), signedValue(args[4])};
            return {};
        }}
    };
    const bool success = runRegistration(content, bankRegistration, fields, std::move(hosts), cancellation);
    if (success != accepted.has_value())
        throw std::runtime_error("Invalid bank registration outcome");
    return accepted;
}
} // namespace

std::optional<SessionAccountRegistration> GameSession::prepareStockRegistration(std::string_view name,
        std::string_view password, std::string_view confirmation, const ContentSet &content,
        ScriptCancellation cancellation) {
    if (!_state || !_state->bootComplete || !_state->connected || _state->route.size() < 2 ||
        !_state->initializedWorld || _state->initializedWorld->role(_state->route.back()) != marketRole ||
        !_state->findComputer(_state->route.back()) ||
        _remoteAccess || !_authentication || !_authentication->checkActive() || !usesGameplay(content) ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Registration requires the public stock market connection");
    auto account = registerMarketAccount({name, password, confirmation}, content, cancellation);
    if (!account) return {};

    auto before = std::make_unique<SessionState>(*_state), after = std::make_unique<SessionState>(*_state);
    const auto &address = after->route.back();
    auto &computer = *std::ranges::find(after->companyWorld->computers, address, &SessionComputer::address);
    computer.records.append({{"Name", account->name}, {"Password", account->password},
                             {"Security", std::to_string(account->security)}});
    if (std::ranges::find(after->links, address) == after->links.end())
        after->links.insert(after->links.begin(), address);
    after->rememberCode({address, userIdAccessCode(account->name, account->password)});
    (void)encodeSessionRecord(*after, content);
    auto grant = SessionAuthentication(this, _revision, _accessEpoch, _state->profile.registration,
                                       _state->route, {account->name, account->security});
    return SessionAccountRegistration(std::move(grant), std::move(before), std::move(after),
                                      SessionAccountRegistration::Service::Market, std::move(cancellation));
}

bool GameSession::canOpenBankAccount() const {
    if (!_state || _state->obituary || !_state->bootComplete || !_state->connected || _state->route.size() < 2 ||
        _remoteAccess || !_authentication || !_authentication->checkActive() ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        return false;
    return _state->canAddPlayerBankAccount(_state->route.back());
}

std::optional<SessionAccountRegistration> GameSession::prepareBankAccountOpening(std::string_view holder,
        std::string_view password, std::string_view confirmation, const ContentSet &content,
        ScriptCancellation cancellation) {
    if (!canOpenBankAccount() || !usesGameplay(content))
        throw std::logic_error("Opening an account requires a public bank with known account history");
    const auto &address = _state->route.back();
    const auto &bank = *_state->findFinancialBank(address);
    SessionRandom random(_state->randomSeed);
    auto opened = registerBankAccount({holder, password, confirmation}, content, *_state, bank, cancellation, random);
    if (!opened) return {};

    auto before = std::make_unique<SessionState>(*_state), after = std::make_unique<SessionState>(*_state);
    auto &accounts = std::ranges::find(after->financial->banks, address, &SessionFinancialBank::host)->accounts;
    auto &computer = *std::ranges::find(after->companyWorld->computers, address, &SessionComputer::address);
    const auto number = std::to_string(opened->number);
    if (computer.records.first("Name", number))
        throw std::logic_error("Bank registration would shadow an existing login");
    constexpr auto security = 3;
    accounts.insert({opened->number, PlayerFinancialAccount{opened->balance, opened->loan, {}},
                     std::move(opened->holder)});
    computer.records.insertSorted({{"Name", number}, {"Password", opened->password},
        {"Security", std::to_string(security)}, {"Account Number", number}}, "Name");
    after->financial->playerAccounts->push_back({address, opened->number});
    after->randomSeed = random.state();
    if (std::ranges::find(after->links, address) == after->links.end())
        after->links.insert(after->links.begin(), address);
    after->rememberCode({address, userIdAccessCode(number, opened->password)});
    (void)encodeSessionRecord(*after, content);
    auto grant = SessionAuthentication(this, _revision, _accessEpoch, _state->profile.registration,
                                       _state->route, {number, security});
    return SessionAccountRegistration(std::move(grant), std::move(before), std::move(after),
                                      SessionAccountRegistration::Service::Bank, std::move(cancellation));
}

void GameSession::commitStockRegistration(SessionAccountRegistration &change, const ContentSet &content) {
    commitAccountRegistration(change, SessionAccountRegistration::Service::Market, content);
}

void GameSession::commitBankAccountOpening(SessionAccountRegistration &change, const ContentSet &content) {
    commitAccountRegistration(change, SessionAccountRegistration::Service::Bank, content);
}

void GameSession::commitAccountRegistration(SessionAccountRegistration &change,
        SessionAccountRegistration::Service service, const ContentSet &content) {
    if (!change._before || change._service != service || !usesGameplay(content) ||
        !currentAuthentication(change._grant) || _remoteAccess || !_authentication->checkActive() ||
        (change._cancellation && change._cancellation->load()) || !_state->sameWorld(*change._before))
        throw std::logic_error("Account registration preparation is stale or cancelled");
    const auto &address = _state->route.back();
    auto &current = *std::ranges::find(_state->companyWorld->computers, address, &SessionComputer::address);
    auto &prepared = *std::ranges::find(change._after->companyWorld->computers, address, &SessionComputer::address);
    if (service == SessionAccountRegistration::Service::Bank) {
        auto &bank = std::ranges::find(_state->financial->banks, address, &SessionFinancialBank::host)->accounts;
        auto &candidate = std::ranges::find(change._after->financial->banks, address, &SessionFinancialBank::host)->accounts;
        static_assert(std::is_nothrow_swappable_v<FinancialBank>);
        std::swap(bank, candidate);
        _state->financial->playerAccounts.swap(change._after->financial->playerAccounts);
        _state->randomSeed = change._after->randomSeed;
    }
    static_assert(std::is_nothrow_swappable_v<RecordBank>);
    std::swap(current.records, prepared.records);
    _state->links.swap(change._after->links);
    _state->codes.swap(change._after->codes);
    _authentication->commitWorld(change._authority);
    publishAuthentication(change._grant);
    change._before.reset();
}
} // namespace HackerElite
