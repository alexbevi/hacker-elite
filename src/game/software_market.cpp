// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/software_market.h"
#include "game/player_balance_change.h"
#include "game/player_financial.h"
#include <algorithm>
#include <array>
#include <exception>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid software market contract");
}
const std::string &string(std::span<const ScriptValue> values, std::size_t i) {
    return std::get<std::string>(values[i]);
}
std::int32_t number(std::span<const ScriptValue> values, std::size_t i, std::int32_t maximum = INT32_MAX) {
    const auto value = std::get<std::int64_t>(values[i]);
    require(value >= 0 && value <= maximum);
    return static_cast<std::int32_t>(value);
}
constexpr std::string_view priceTarget = "hacker-elite:software.market-price";
std::int32_t marketPrice(const ContentSet &content, std::string_view offer, const SoftwareVersion &version,
                         const std::vector<std::string> &upgrades, ScriptCancellation cancellation) {
    if (!content.providers().contains(priceTarget)) return version.cost;
    const auto selected = content.behavior(priceTarget);
    const auto operation = selected.declaration.exports.find("price");
    using enum ScriptKind;
    require(selected.requirements.contains("software-market-price-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && operation != selected.declaration.exports.end() &&
            operation->second.arguments == std::vector{String, Integer, Integer} && operation->second.result == Integer);
    auto rule = content.activate(priceTarget, {
        {"owns_upgrade", {String}, Boolean, [&](auto args) -> ScriptValue {
            return std::ranges::find(upgrades, string(args, 0)) != upgrades.end();
        }},
    }, cancellation);
    const std::array<ScriptValue, 3> args{std::string(offer), std::int64_t(version.version), std::int64_t(version.cost)};
    const auto price = std::get<std::int64_t>(rule->invoke("price", args, cancellation));
    require(price >= 0 && price <= INT32_MAX);
    return static_cast<std::int32_t>(price);
}
bool identifier(std::string_view value) {
    return !value.empty() && value.size() <= 64 && std::ranges::all_of(value, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.';
    });
}
} // namespace
FileData SoftwareProduct::file(const SoftwareVersion &value) const {
    return {title, 2, value.size, 0, 0, static_cast<float>(value.version), category};
}
SoftwareMarket::SoftwareMarket(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(softwareMarketTarget);
    const auto catalogue = selected.declaration.exports.find("catalogue");
    const auto purchase = selected.declaration.exports.find("purchase");
    const auto quote = selected.declaration.exports.find("quote");
    const auto end = selected.declaration.exports.end();
    _hasQuotes = quote != end;
    require(selected.requirements.contains("software-market-v1") && !selected.declaration.stateSchema &&
            catalogue != end && catalogue->second.arguments.empty() && catalogue->second.result == ScriptKind::Nil &&
            selected.declaration.exports.size() == 1u + (purchase != end) + _hasQuotes &&
            (_hasQuotes || purchase != end));
    if (purchase != end) {
        const std::vector arguments{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                    ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean};
        require(purchase->second.arguments == arguments && purchase->second.result == ScriptKind::String);
    }
    if (_hasQuotes) {
        const std::vector arguments{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                    ScriptKind::Boolean, ScriptKind::Integer};
        require(selected.requirements.contains("software-market-quotes-v2") &&
                quote->second.arguments == arguments && quote->second.result == ScriptKind::String);
    }
    _declaredContent = &content;
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back(
        {"product",
         {ScriptKind::String, ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> values) -> ScriptValue {
             require(_declaring && _products.size() < 256 && identifier(string(values, 0)));
             const auto &id = string(values, 0), &title = string(values, 1), &upgrade = string(values, 4);
             require(std::ranges::none_of(_products, [&](const auto &p) { return p.id == id || p.title == title; }));
             constexpr std::array upgrades{"HUD_MapShowTrace", "HUD_ConnectionAnalysis", "HUD_IRC-Client",
                                           "HUD_LANView"};
             require(upgrade.empty() || std::ranges::find(upgrades, upgrade) != upgrades.end());
             catalog(string(values, 3));
             SoftwareProduct product{id, title, string(values, 3), upgrade, number(values, 2), {}};
             product.file({1, 0, 0, {}}).validate();
             _products.push_back(std::move(product));
             return {};
         }});
    hosts.push_back(
        {"version",
         {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> values) -> ScriptValue {
             require(_declaring && _versions < 2048);
             const auto found = std::ranges::find(_products, string(values, 0), &SoftwareProduct::id);
             require(found != _products.end() && found->versions.size() < 256);
             SoftwareVersion version{number(values, 1, 1000), number(values, 2),
                                     number(values, 3, FileBank::maxCapacity), string(values, 4)};
             require(version.version > 0 && std::ranges::none_of(found->versions, [&](const auto &v) {
                         return v.version == version.version;
                     }));
             catalog(version.description);
             found->versions.push_back(std::move(version));
             ++_versions;
             return {};
         }});
    hosts.push_back({"charge_description",
                     {ScriptKind::String},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         require(_declaring && _chargeDescription.empty());
                         catalog(string(values, 0));
                         _chargeDescription = string(values, 0);
                         return {};
                     }});
    _instance = content.activate(softwareMarketTarget, std::move(hosts), _cancellation);
    _declaring = true;
    try {
        (void)_instance->invoke("catalogue", {}, _cancellation);
        _declaring = false;
        _declaredContent = nullptr;
        require(!_products.empty() && !_chargeDescription.empty() && checkActive());
        for (const auto &product : _products)
            require(!product.versions.empty());
    } catch (...) {
        fail();
        throw;
    }
}
void SoftwareMarket::catalog(std::string_view id) const {
    require(_declaring && _declaredContent && !id.empty() && id.size() <= 255 && id.find('\0') == id.npos);
    (void)_declaredContent->lookup(softwareMarketTarget, "en", id);
}
const SoftwareProduct &SoftwareMarket::product(std::string_view id) const {
    const auto found = std::ranges::find(_products, id, &SoftwareProduct::id);
    if (found == _products.end()) throw std::invalid_argument("Unknown software offer");
    return *found;
}
const SoftwareVersion &SoftwareMarket::version(const SoftwareProduct &product, std::int32_t version) const {
    const auto found = std::ranges::find(product.versions, version, &SoftwareVersion::version);
    if (found == product.versions.end()) throw std::invalid_argument("Unknown software version");
    return *found;
}
void SoftwareMarket::fail() {
    _failed = true;
    _declaring = false;
    _declaredContent = nullptr;
    if (_instance) _instance->cancel();
}
bool SoftwareMarket::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
SoftwareQuote SoftwareMarket::quote(const ContentSet &content, std::string_view offer, std::int32_t requestedVersion,
                                    std::int32_t balance, bool canPlace, const std::vector<std::string> &upgrades) {
    if (!checkActive()) throw std::runtime_error("Software market is inactive");
    const auto &product = this->product(offer);
    const auto &version = this->version(product, requestedVersion);
    const auto key = std::pair{product.id, version.version};
    const auto cached = _quotes.find(key);
    if (_hasQuotes && cached != _quotes.end() && cached->second.balance == balance &&
        cached->second.canPlace == canPlace && cached->second.upgrades == upgrades) return cached->second.quote;
    const auto owns = [&](std::string_view id) { return std::ranges::find(upgrades, id) != upgrades.end(); };
    try {
        std::string result;
        std::int32_t price = version.cost;
        if (_hasQuotes) {
            std::optional<std::int32_t> declared;
            std::vector<ScriptHostFunction> hosts{
                {"owns_upgrade", {ScriptKind::String}, ScriptKind::Boolean, [&](auto values) -> ScriptValue {
                    return owns(string(values, 0));
                }},
                {"price", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto values) -> ScriptValue {
                    require(!declared);
                    declared = number(values, 0);
                    return {};
                }}
            };
            auto evaluation = content.activate(softwareMarketTarget, std::move(hosts), _cancellation);
            const std::array<ScriptValue, 5> args{product.id, std::int64_t(version.version), std::int64_t(balance),
                                                  canPlace, std::int64_t(marketPrice(content, offer, version, upgrades, _cancellation))};
            result = std::get<std::string>(evaluation->invoke("quote", args, _cancellation));
            require(declared.has_value());
            price = *declared;
        } else {
            const std::array<ScriptValue, 6> args{product.id, std::int64_t(version.version), std::int64_t(balance),
                canPlace, owns("HUD_ConnectionAnalysis"), owns("HUD_LANView")};
            result = std::get<std::string>(_instance->invoke("purchase", args, _cancellation));
        }
        const auto &outcomes = softwarePurchaseNames;
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end() && checkActive());
        SoftwareQuote value{price, static_cast<SoftwarePurchaseOutcome>(found - outcomes.begin())};
        if (_hasQuotes) _quotes.insert_or_assign(key, CachedQuote{balance, canPlace, upgrades, value});
        return value;
    } catch (...) {
        fail();
        throw std::runtime_error("Software market evaluation failed: " + _instance->provider());
    }
}
SoftwareReceipt SoftwareMarket::checkout(const ContentSet &content, SessionState &candidate, std::string_view offer,
                                          std::int32_t requestedVersion, ScriptCancellation cancellation) {
    const auto &item = product(offer);
    const auto &selected = version(item, requestedVersion);
    const auto data = item.file(selected);
    const auto placement = candidate.gateway.files.findPlacement(data);
    const auto balance = candidate.financial ? playerBalance(content, candidate, cancellation) : candidate.account.balance;
    const auto sale = quote(content, offer, requestedVersion, balance, placement.has_value(), candidate.gateway.upgrades);
    SoftwareReceipt receipt{sale.outcome, {}};
    if (sale.outcome != SoftwarePurchaseOutcome::Purchased) return receipt;

    constexpr std::string_view target = "hacker-elite:software.checkout";
    const auto &contract = content.behavior(target).declaration;
    require(!contract.stateSchema && contract.exports.size() == 1);
    std::exception_ptr balanceError;
    enum class Stage { Pending, Installed, Charged };
    auto stage = Stage::Pending;
    using enum ScriptKind;
    auto rule = content.activate(target, {
        {"place", {Integer}, Nil, [&](auto args) -> ScriptValue {
            require(stage == Stage::Pending && item.upgrade.empty() && placement);
            const auto slot = number(args, 0);
            auto &files = candidate.gateway.files;
            require(std::size_t(slot) < files.memory().size());
            receipt.file = files.insert(data, slot);
            require(receipt.file.has_value());
            stage = Stage::Installed;
            return {};
        }},
        {"grant", {String}, Nil, [&](auto args) -> ScriptValue {
            require(stage == Stage::Pending && !item.upgrade.empty() && string(args, 0) == item.upgrade);
            auto &upgrades = candidate.gateway.upgrades;
            if (std::ranges::find(upgrades, item.upgrade) == upgrades.end()) upgrades.push_back(item.upgrade);
            stage = Stage::Installed;
            return {};
        }},
        {"debit", {Integer}, Nil, [&](auto args) -> ScriptValue {
            require(stage == Stage::Installed && number(args, 0) == sale.price);
            try {
                candidate = preparePlayerBalanceChange(content, candidate, -sale.price,
                    {std::string(softwareMarketTarget), _chargeDescription, {}}, cancellation);
            } catch (const ScriptError &) {
                balanceError = std::current_exception();
                throw;
            }
            stage = Stage::Charged;
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 5> args{item.id, std::int64_t(selected.version), item.upgrade,
                                          std::int64_t(placement.value_or(-1)), std::int64_t(sale.price)};
    try {
        require(std::holds_alternative<std::monostate>(rule->invoke("apply", args, cancellation)));
    } catch (const ScriptError &) {
        if (balanceError) std::rethrow_exception(balanceError);
        throw;
    }
    require(stage == Stage::Charged && checkActive());
    return receipt;
}
} // namespace HackerElite
