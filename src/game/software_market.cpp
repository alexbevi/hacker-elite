// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/software_market.h"
#include <algorithm>
#include <array>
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
    require(selected.requirements.contains("software-market-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2 && catalogue != selected.declaration.exports.end() &&
            catalogue->second.arguments.empty() && catalogue->second.result == ScriptKind::Nil &&
            purchase != selected.declaration.exports.end() &&
            purchase->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                                                      ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean} &&
            purchase->second.result == ScriptKind::String);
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
SoftwarePurchaseOutcome SoftwareMarket::purchase(std::string_view id, std::int32_t version, std::int32_t balance,
                                                 bool canPlace, bool analysis, bool lan) {
    (void)this->version(product(id), version);
    if (!checkActive()) throw std::runtime_error("Software market is inactive");
    try {
        const std::array<ScriptValue, 6> arguments{
            std::string(id), std::int64_t(version), std::int64_t(balance), canPlace, analysis, lan};
        const auto result = std::get<std::string>(_instance->invoke("purchase", arguments, _cancellation));
        constexpr std::array outcomes{"purchased", "memory", "credits", "connection-analysis", "lan-view", "denied"};
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end() && checkActive());
        return static_cast<SoftwarePurchaseOutcome>(found - outcomes.begin());
    } catch (...) {
        fail();
        throw std::runtime_error("Software market evaluation failed: " + _instance->provider());
    }
}
} // namespace HackerElite
