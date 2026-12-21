// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_catalogue.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
bool usable(const GatewayDefinition &definition) {
    return !definition.cpus.empty() && !definition.memory.empty() && definition.bandwidth > 0;
}
} // namespace

GatewayCatalogue::GatewayCatalogue(const ContentSet &content, const GatewayDefinitions &definitions,
                                   ScriptCancellation cancellation)
    : _declaredContent(&content), _cancellation(std::move(cancellation)), _definitions(definitions.entries()) {
    require(!_definitions.empty() && _definitions.size() <= 128, "Gateway catalogue requires loaded definitions");
    const auto selected = content.behavior(gatewayCatalogueTarget);
    const auto catalogue = selected.declaration.exports.find("catalogue");
    const auto quote = selected.declaration.exports.find("quote");
    require(selected.requirements.contains("gateway-catalogue-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 2 && catalogue != selected.declaration.exports.end() &&
                catalogue->second.arguments.empty() && catalogue->second.result == ScriptKind::Nil &&
                quote != selected.declaration.exports.end() &&
                quote->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
                quote->second.result == ScriptKind::Integer,
            "Gateway catalogue requires stateless gateway-catalogue-v1 catalogue/quote exports");
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back({"count", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         query();
                         return std::int64_t(_definitions.size() + bool(_quoteSnapshot));
                     }});
    hosts.push_back(
        {"name", {ScriptKind::Integer}, ScriptKind::String, [this](std::span<const ScriptValue> values) -> ScriptValue {
             query();
             return sourceDefinition(values[0]).name;
         }});
    hosts.push_back({"description",
                     {ScriptKind::Integer},
                     ScriptKind::String,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         query();
                         return sourceDefinition(values[0]).description;
                     }});
    hosts.push_back({"value",
                     {ScriptKind::Integer, ScriptKind::String},
                     ScriptKind::Integer,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         query();
                         const auto &definition = sourceDefinition(values[0]);
                         const auto &field = std::get<std::string>(values[1]);
                         if (field == "dynamic") return std::int64_t(!definition.artworkStem.empty());
                         if (field == "cost") return std::int64_t(definition.cost);
                         if (field == "cpus") return std::int64_t(definition.cpus.size());
                         if (field == "memory") return std::int64_t(definition.memory.size());
                         if (field == "upgrades") return std::int64_t(definition.maxUpgrades);
                         if (field == "security") return std::int64_t(definition.security.size());
                         if (field == "bandwidth") return std::int64_t(definition.bandwidth);
                         if (field == "width") return std::int64_t(definition.width);
                         if (field == "height") return std::int64_t(definition.height);
                         throw std::runtime_error("Unknown gateway metadata field");
                     }});
    hosts.push_back({"offer",
                     {ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         query();
                         require(_phase == Phase::Catalogue && _declaredContent, "Gateway offers require catalogue");
                         const auto index = source(values[0]);
                         require(usable(_definitions[index]) &&
                                     std::ranges::none_of(
                                         _offers, [&](const auto &offer) { return offer.definitionIndex == index; }),
                                 "Unusable or duplicate gateway offer");
                         const auto &name = std::get<std::string>(values[1]);
                         const auto &description = std::get<std::string>(values[2]);
                         if (name.empty() && description.empty() && !_definitions[index].artworkStem.empty()) {
                             _offers.push_back({index, {}, {}});
                             return {};
                         }
                         for (std::size_t i = 1; i != 3; ++i) {
                             const auto &id = std::get<std::string>(values[i]);
                             require(!id.empty() && id.size() <= 255 && id.find('\0') == id.npos,
                                     "Invalid gateway catalog reference");
                             (void)_declaredContent->lookup(gatewayCatalogueTarget, "en", id);
                         }
                         _offers.push_back({index, std::get<std::string>(values[1]), std::get<std::string>(values[2])});
                         return {};
                     }});
    _instance = content.activate(gatewayCatalogueTarget, std::move(hosts), _cancellation);
    try {
        _phase = Phase::Catalogue;
        (void)_instance->invoke("catalogue", {}, _cancellation);
        _phase = Phase::Idle;
        _declaredContent = nullptr;
        require(checkActive(), "Gateway catalogue preparation cancelled");
    } catch (...) {
        fail();
        throw;
    }
}

void GatewayCatalogue::fail() {
    _failed = true;
    _phase = Phase::Idle;
    _declaredContent = nullptr;
    _quoteSnapshot = nullptr;
    if (_instance) _instance->cancel();
}
bool GatewayCatalogue::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
void GatewayCatalogue::query() {
    require(_phase != Phase::Idle && checkActive(), "Gateway queries require an active export");
}
std::size_t GatewayCatalogue::source(const ScriptValue &value) const {
    const auto index = std::get<std::int64_t>(value);
    require(index >= 1 && std::uint64_t(index) <= _definitions.size() + bool(_quoteSnapshot), "Invalid gateway source index");
    return static_cast<std::size_t>(index - 1);
}
const GatewayDefinition &GatewayCatalogue::sourceDefinition(const ScriptValue &value) const {
    const auto index = source(value);
    return index == _definitions.size() ? *_quoteSnapshot : _definitions[index];
}
const GatewayDefinition &GatewayCatalogue::definition(std::size_t index) const {
    if (index >= _definitions.size()) throw std::invalid_argument("Unknown gateway definition");
    return _definitions[index];
}
std::optional<std::size_t> GatewayCatalogue::find(std::string_view legacyName) const {
    for (std::size_t i = 0; i < _definitions.size(); ++i)
        if (_definitions[i].name == legacyName) return i;
    return {};
}
std::int32_t GatewayCatalogue::quote(std::size_t offerIndex, std::string_view currentGateway,
                                     const GatewayDefinition *snapshot) {
    if (!checkActive()) throw std::runtime_error("Gateway catalogue is inactive");
    const auto mounted = find(currentGateway);
    const auto *current = snapshot ? snapshot : mounted ? &_definitions[*mounted] : nullptr;
    if (offerIndex >= _offers.size() || !current || !usable(*current) || current->name != currentGateway)
        throw std::invalid_argument("Gateway quote requires a real offer and usable current gateway");
    try {
        _phase = Phase::Quote;
        if (snapshot && (!mounted || *snapshot != _definitions[*mounted]))
            _quoteSnapshot = snapshot;
        const auto currentIndex = _quoteSnapshot ? _definitions.size() : *mounted;
        const std::array<ScriptValue, 2> arguments{std::int64_t(_offers[offerIndex].definitionIndex + 1),
                                                   std::int64_t(currentIndex + 1)};
        const auto result = std::get<std::int64_t>(_instance->invoke("quote", arguments, _cancellation));
        require(result >= INT32_MIN && result <= INT32_MAX && checkActive(), "Invalid gateway quote");
        _phase = Phase::Idle;
        _quoteSnapshot = nullptr;
        return static_cast<std::int32_t>(result);
    } catch (...) {
        fail();
        throw std::runtime_error("Gateway quote evaluation failed: " + _instance->provider());
    }
}
} // namespace HackerElite
