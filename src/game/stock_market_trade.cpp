// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/player_balance_change.h"
#include "game/player_financial.h"
#include "game/session_record.h"
#include "math/extended_float.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr auto tradeRule = "org.hackerelite.base:world.stock-market-trade";
constexpr auto marketRole = InitializedComputerRole::StockMarket;

struct Settlement {
    StockHolding holding;
    std::int32_t amount;
};

std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    if (number < INT32_MIN || number > INT32_MAX) throw std::invalid_argument("Stock trade requires signed 32-bit values");
    return static_cast<std::int32_t>(number);
}
std::int32_t retainedCost(std::int32_t paid, std::int32_t delta, std::int32_t shares) {
    if (shares <= 0) throw std::invalid_argument("Stock trade proration requires positive holdings");
    const auto ratio = ExtendedFloat::fromInteger(delta) / ExtendedFloat::fromInteger(shares);
    const auto value = ExtendedFloat::fromInteger(paid) * (ExtendedFloat::fromInteger(1) + ratio);
    try { return value.truncate(); }
    catch (const std::range_error &) { return INT32_MIN; }
}
std::optional<Settlement> settleTrade(const ContentSet &content, const SessionState &state,
        StockHolding holding, std::int32_t quote, StockTradeSide side, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    const auto selected = content.behavior(tradeRule);
    const auto &exports = selected.declaration.exports;
    const auto exportTrade = exports.find("trade");
    if (selected.declaration.stateSchema || exportTrade == exports.end() ||
        exportTrade->second.arguments != std::vector{Boolean, Integer, Integer, Integer} ||
        exportTrade->second.result != String)
        throw std::logic_error("Invalid stock trade provider");
    bool running = false;
    std::optional<Settlement> settlement;
    std::optional<ScriptFailure> nestedFailure;
    std::optional<std::int32_t> balance;
    const auto active = [&] {
        if (!running) throw std::logic_error("Stock trade host called outside its rule");
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Stock trade cancelled");
    };
    std::vector<ScriptHostFunction> hosts{
        {"balance", {}, Integer, [&](auto) -> ScriptValue {
            active();
            if (!balance) {
                try {
                    balance = state.financial ? playerBalance(content, state, cancellation) : state.account.balance;
                } catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
            }
            return std::int64_t(*balance);
        }},
        {"retained_cost", {Integer, Integer, Integer}, Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            return std::int64_t(retainedCost(integer(a[0]), integer(a[1]), integer(a[2])));
        }},
        {"settle", {Integer, Integer, Integer}, Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            active();
            if (settlement) throw std::logic_error("Stock trade may settle only once");
            settlement = Settlement{{integer(a[0]), integer(a[1])}, integer(a[2])};
            return {};
        }}
    };
    try {
        auto rule = content.activate(tradeRule, std::move(hosts), cancellation);
        const std::array<ScriptValue, 4> args{side == StockTradeSide::Buy, std::int64_t(holding.shares),
            std::int64_t(holding.paid), std::int64_t(quote)};
        running = true;
        const auto outcome = std::get<std::string>(rule->invoke("trade", args, cancellation));
        active();
        if ((settlement && outcome != "executed") ||
            (!settlement && outcome != "insufficient-funds" && outcome != "no-shares"))
            throw std::logic_error("Invalid stock trade outcome");
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason), "Stock trade failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Stock trade failed: " + selected.provider); }
    return settlement;
}
} // namespace

bool GameSession::canTradeStocks() {
    return _state && _state->bootComplete && _state->connected && _state->route.size() >= 2 &&
        _state->initializedWorld && _state->initializedWorld->role(_state->route.back()) == marketRole &&
        permitsRemote(RemoteOperation::TradeStocks);
}
std::optional<SessionStockTrade> GameSession::prepareStockTrade(std::string_view company, StockTradeSide side,
        const ContentSet &content, ScriptCancellation cancellation) {
    if (!usesGameplay(content) || !canTradeStocks() || !_state->companyWorld)
        throw std::logic_error("Trade requires the signed-in stock market");
    const auto &companies = _state->companyWorld->companies;
    const auto issuer = std::ranges::find(companies, company, &SessionCompany::name);
    if (issuer == companies.end() || issuer->type < 1 || issuer->type > 3 || !issuer->stock)
        throw std::invalid_argument("Stock trade requires a listed company with a quote");
    const auto existing = _state->stockHoldings.find(company);
    const auto holding = existing == _state->stockHoldings.end() ? StockHolding{} : existing->second;
    const auto quote = issuer->stock->prices[issuer->stock->month];
    const auto settlement = settleTrade(content, *_state, holding, quote, side, cancellation);
    if (!settlement) return {};

    auto before = std::make_unique<SessionState>(*_state);
    auto after = std::make_unique<SessionState>(preparePlayerBalanceChange(content, *before, settlement->amount,
        {tradeRule, "org.hackerelite.base:stock-market.trade.receipt", {}}, cancellation));
    after->stockHoldings.insert_or_assign(issuer->name, settlement->holding);
    (void)encodeSessionRecord(*after, content);
    return SessionStockTrade(this, _revision, _accessEpoch, std::move(before), std::move(after), std::move(cancellation));
}
void GameSession::commitStockTrade(SessionStockTrade &change, const ContentSet &content) {
    if (change._owner != this || !change._before || !change._after || !usesGameplay(content) ||
        change._revision != _revision || change._epoch != _accessEpoch || !canTradeStocks() ||
        !_state->sameWorld(*change._before) || (change._cancellation && change._cancellation->load()))
        throw std::logic_error("Stock trade is stale, consumed, cancelled or unauthorized");
    using std::swap;
    swap(_state->account, change._after->account);
    _state->stockHoldings.swap(change._after->stockHoldings);
    _state->missions.swap(change._after->missions);
    _state->missionBoard.swap(change._after->missionBoard);
    swap(_state->randomSeed, change._after->randomSeed);
    change._owner = nullptr;
}
} // namespace HackerElite
