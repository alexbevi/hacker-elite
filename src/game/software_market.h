// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/file_bank.h"
#include <array>
#include <map>

namespace HackerElite {
inline constexpr std::string_view softwareMarketTarget = "hacker-elite:software.market";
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
inline constexpr std::array softwarePurchaseNames{"purchased", "memory", "credits", "connection-analysis", "lan-view", "denied"};
struct SoftwareQuote {
    std::int32_t price;
    SoftwarePurchaseOutcome outcome;
};
struct SessionState;
struct SoftwareReceipt {
    SoftwarePurchaseOutcome outcome;
    std::optional<FileId> file;
};
class SoftwareMarket {
public:
    explicit SoftwareMarket(const ContentSet &content, ScriptCancellation cancellation = {});
    SoftwareMarket(const SoftwareMarket &) = delete;
    SoftwareMarket &operator=(const SoftwareMarket &) = delete;
    const auto &products() const { return _products; }
    const SoftwareProduct &product(std::string_view id) const;
    const SoftwareVersion &version(const SoftwareProduct &product, std::int32_t version) const;
    SoftwareQuote quote(const ContentSet &content, std::string_view offer, std::int32_t version,
                        std::int32_t balance, bool canPlace, const std::vector<std::string> &upgrades);
    bool hasQuotes() const { return _hasQuotes; }
    bool checkActive();
private:
    friend class GameSession;
    SoftwareReceipt checkout(const ContentSet &content, SessionState &candidate, std::string_view offer,
                             std::int32_t version, ScriptCancellation cancellation);
    void fail();
    void catalog(std::string_view id) const;
    const ContentSet *_declaredContent = nullptr;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    std::vector<SoftwareProduct> _products;
    std::string _chargeDescription;
    std::size_t _versions = 0;
    struct CachedQuote {
        std::int32_t balance;
        bool canPlace;
        std::vector<std::string> upgrades;
        SoftwareQuote quote;
    };
    std::map<std::pair<std::string, std::int32_t>, CachedQuote> _quotes;
    bool _hasQuotes = false;
    bool _declaring = false, _failed = false;
};
} // namespace HackerElite
