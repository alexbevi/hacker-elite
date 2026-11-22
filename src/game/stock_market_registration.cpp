// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/access_codes.h"
#include "game/session_record.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <limits>

namespace HackerElite {
namespace {
constexpr auto target = "org.hackerelite.base:world.stock-market-registration";
constexpr std::size_t maxInput = 65536;
constexpr auto marketRole = InitializedComputerRole::StockMarket;

bool validField(std::string_view value, std::size_t limit) {
    return value.size() <= limit && value.find('\0') == value.npos && validUtf8(value);
}
std::optional<SessionComputerAccount> registerAccount(std::string_view name, std::string_view password,
        std::string_view confirmation, const ContentSet &content, const ScriptCancellation &cancellation) {
    if (!validField(name, maxInput) || !validField(password, maxInput) || !validField(confirmation, maxInput))
        throw std::invalid_argument("Invalid market registration fields");
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("register");
    if (selected.declaration.stateSchema || entry == exports.end() ||
        entry->second.arguments != std::vector{String, String, String} || entry->second.result != Boolean)
        throw std::logic_error("Invalid market registration provider");
    std::optional<SessionComputerAccount> accepted;
    bool active = false;
    std::vector<ScriptHostFunction> hosts{
        {"utf8_prefix", {String, Integer}, String, [&](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &value = std::get<std::string>(values[0]);
            const auto length = std::get<std::int64_t>(values[1]);
            if (!active || !validField(value, maxInput) || length < 0 || static_cast<std::uint64_t>(length) > maxInput)
                throw std::invalid_argument("Invalid market registration prefix");
            auto end = std::min(value.size(), static_cast<std::size_t>(length));
            while (end < value.size() && (static_cast<unsigned char>(value[end]) & 0xc0) == 0x80) --end;
            return value.substr(0, end);
        }},
        {"accept", {String, String, Integer}, Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &user = std::get<std::string>(values[0]), &code = std::get<std::string>(values[1]);
            const auto security = std::get<std::int64_t>(values[2]);
            if (!active || accepted || !validField(user, 32) || !validField(code, 32) ||
                security < 0 || security > INT32_MAX)
                throw std::invalid_argument("Invalid market registration outcome");
            accepted = SessionComputerAccount{user, code, static_cast<std::int32_t>(security)};
            return {};
        }}
    };
    try {
        auto rule = content.activate(target, std::move(hosts), cancellation);
        const std::array<ScriptValue, 3> fields{std::string(name), std::string(password), std::string(confirmation)};
        active = true;
        const auto success = std::get<bool>(rule->invoke("register", fields, cancellation));
        if (success != accepted.has_value() || (cancellation && cancellation->load()))
            throw std::logic_error("Invalid or cancelled market registration outcome");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Market registration failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Market registration failed: " + selected.provider);
    }
    return accepted;
}
} // namespace

std::optional<SessionStockRegistration> GameSession::prepareStockRegistration(std::string_view name,
        std::string_view password, std::string_view confirmation, const ContentSet &content,
        ScriptCancellation cancellation) {
    if (!_state || !_state->bootComplete || !_state->connected || _state->route.size() < 2 ||
        !_state->initializedWorld || _state->initializedWorld->role(_state->route.back()) != marketRole ||
        !_state->findComputer(_state->route.back()) ||
        _remoteAccess || !_authentication || !_authentication->checkActive() || !usesGameplay(content) ||
        _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Registration requires the public stock market connection");
    auto account = registerAccount(name, password, confirmation, content, cancellation);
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
    return SessionStockRegistration(std::move(grant), std::move(before), std::move(after), std::move(cancellation));
}

void GameSession::commitStockRegistration(SessionStockRegistration &change, const ContentSet &content) {
    if (!change._before || !usesGameplay(content) || !currentAuthentication(change._grant) || _remoteAccess ||
        !_authentication->checkActive() || (change._cancellation && change._cancellation->load()) ||
        !_state->sameWorld(*change._before))
        throw std::logic_error("Market registration preparation is stale or cancelled");
    const auto &address = _state->route.back();
    auto &current = *std::ranges::find(_state->companyWorld->computers, address, &SessionComputer::address);
    auto &prepared = *std::ranges::find(change._after->companyWorld->computers, address, &SessionComputer::address);
    static_assert(std::is_nothrow_swappable_v<RecordBank>);
    std::swap(current.records, prepared.records);
    _state->links.swap(change._after->links);
    _state->codes.swap(change._after->codes);
    _authentication->commitWorld(change._authority);
    publishAuthentication(change._grant);
    change._before.reset();
}
} // namespace HackerElite
