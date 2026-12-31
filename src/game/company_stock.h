// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_random.h"
#include "game/session_state.h"

namespace HackerElite {
inline constexpr std::string_view companyGrowthTarget = "hacker-elite:world.company-growth";
// Apply one selected Grow operation. Publish company fields and RNG together.
void growCompanyStock(const ContentSet &content, SessionCompany &company, std::uint32_t date,
                      std::int32_t days, SessionRandom &random, ScriptCancellation cancellation = {});
bool companyGrowthFactsKnown(const SessionState &state);
bool companyGrowthSeedAllowed(const ContentSet &content, std::string_view target, const SessionState &state,
                              ScriptCancellation cancellation = {});
std::uint32_t companyGrowthDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                    ScriptCancellation cancellation = {});
struct WorldEvent;
class CompanyGrowthPlan {
public:
    CompanyGrowthPlan(const ContentSet &content, const SessionState &state, std::string_view growth,
                      std::string_view stock, ScriptCancellation cancellation);
    std::size_t size() const { return _updates.size(); }
    bool finished() const { return _published; }
    void applyNext(SessionState &state);
    void publishRandom(SessionState &state);

private:
    struct Stock {
        std::int32_t size, growth;
        CompanyStockHistory history;
        bool operator==(const Stock &) const = default;
    };
    struct Update {
        std::size_t index;
        std::string name;
        Stock before, after;
    };

    static Stock currentStock(const SessionCompany &company);
    std::vector<Update> _updates;
    std::size_t _next = 0;
    SessionRandomState _seedBefore, _seedAfter;
    bool _published = false;
};

void bindCompanyStockEvent(std::vector<ScriptHostFunction> &actions, std::optional<CompanyGrowthPlan> &plan,
                           const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                           const ResolvedBehavior &handler, ScriptCancellation cancellation);
void applyMonthlyCompanyGrowth(const ContentSet &content, SessionState &candidate,
                               ScriptCancellation cancellation = {});
}
