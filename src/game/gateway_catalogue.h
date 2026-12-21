// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "resources/gateway_definitions.h"

namespace HackerElite {
inline constexpr std::string_view gatewayCatalogueTarget = "org.hackerelite.base:gateway.catalogue";
struct GatewayOffer {
    std::size_t definitionIndex;
    // Qualified plain-text catalog IDs authorized by the selected provider, or both empty for authored resource text.
    std::string name, description;
};

// Owns a frozen resource snapshot and selected game rule, independently of the view.
class GatewayCatalogue {
public:
    GatewayCatalogue(const ContentSet &content, const GatewayDefinitions &definitions,
                     ScriptCancellation cancellation = {});
    GatewayCatalogue(const GatewayCatalogue &) = delete;
    GatewayCatalogue &operator=(const GatewayCatalogue &) = delete;
    // Borrowed offers and definitions stay valid until this owner is destroyed.
    const auto &offers() const { return _offers; }
    // C++ indices are zero-based; Lua source indices are one-based.
    const GatewayDefinition &definition(std::size_t index) const;
    std::optional<std::size_t> find(std::string_view legacyName) const;
    std::int32_t quote(std::size_t offerIndex, std::string_view currentGateway,
                       const GatewayDefinition *snapshot = nullptr);
    bool checkActive();

private:
    enum class Phase { Idle, Catalogue, Quote };
    void fail();
    void query();
    std::size_t source(const ScriptValue &value) const;
    const ContentSet *_declaredContent = nullptr;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::vector<GatewayDefinition> _definitions;
    const GatewayDefinition *_quoteSnapshot = nullptr;
    const GatewayDefinition &sourceDefinition(const ScriptValue &value) const;
    std::vector<GatewayOffer> _offers;
    Phase _phase = Phase::Idle;
    bool _failed = false;
};
} // namespace HackerElite
