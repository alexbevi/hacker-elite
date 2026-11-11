// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/file_bank.h"

namespace HackerElite {
inline constexpr std::string_view softwareMarketTarget = "org.hackerelite.base:software.market";
struct SoftwareVersion {
    std::int32_t version, cost, size;
    std::string description;
};
struct SoftwareProduct {
    std::string id, title, name, upgrade;
    std::int32_t category;
    std::vector<SoftwareVersion> versions;
    FileData file(const SoftwareVersion &version) const;
};
enum class SoftwarePurchaseOutcome { Purchased, Memory, Credits, ConnectionAnalysis, LanView, Denied };
// Session-owned selected game rule. Catalogue values freeze after preparation;
// its hosts cannot mutate inventory, accounts or presentation.
class SoftwareMarket {
public:
    explicit SoftwareMarket(const ContentSet &content, ScriptCancellation cancellation = {});
    SoftwareMarket(const SoftwareMarket &) = delete;
    SoftwareMarket &operator=(const SoftwareMarket &) = delete;
    const auto &products() const { return _products; }
    const auto &chargeDescription() const { return _chargeDescription; }
    const SoftwareProduct &product(std::string_view id) const;
    const SoftwareVersion &version(const SoftwareProduct &product, std::int32_t version) const;
    SoftwarePurchaseOutcome purchase(std::string_view id, std::int32_t version, std::int32_t balance,
                                     bool canPlace, bool analysis, bool lan);
    bool checkActive();
private:
    void fail();
    void catalog(std::string_view id) const;
    const ContentSet *_declaredContent = nullptr;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::vector<SoftwareProduct> _products;
    std::string _chargeDescription;
    std::size_t _versions = 0;
    bool _declaring = false, _failed = false;
};
} // namespace HackerElite
