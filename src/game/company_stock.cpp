// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_stock.h"
#include "game/game_date.h"
#include "game/world_name_index.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:world.company-stock";

void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid company stock operation");
}

std::unique_ptr<BehaviorInstance> activateGrowth(const ContentSet &content, std::vector<ScriptHostFunction> hosts,
                                                  ScriptCancellation cancellation) {
    const auto selected = content.behavior(companyGrowthTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const auto seed = exports.find("seed_allowed");
    require(selected.requirements.contains("company-growth-v1") && !selected.declaration.stateSchema &&
        exports.size() == (seed == exports.end() ? 2u : 3u) &&
        exports.contains("next_deadline") && exports.contains("advance") &&
        exports.at("next_deadline").arguments == std::vector{Integer, Boolean} &&
        exports.at("next_deadline").result == Integer &&
        exports.at("advance").arguments == std::vector{Integer} && exports.at("advance").result == Integer);
    require(seed == exports.end() ||
        (seed->second.arguments == std::vector{Integer, Integer} && seed->second.result == Boolean));
    return content.activate(companyGrowthTarget, std::move(hosts), cancellation);
}
}

void growCompanyStock(const ContentSet &content, SessionCompany &company, std::uint32_t date,
                      std::int32_t days, SessionRandom &random, ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("company-stock-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("grow") &&
            exports.at("grow").arguments == std::vector(4, Integer) && exports.at("grow").result == Integer);

    auto stock = company.stock.value_or(CompanyStockHistory{});
    const auto month = static_cast<std::uint8_t>(GameDate(date).fields().month - 1);
    auto draws = random;
    ScriptExtendedMath math;
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    bool invoking = false;
    std::array<bool, 12> written{};
    const auto index = [&](const ScriptValue &value) {
        const auto i = std::get<std::int64_t>(value);
        require(invoking && i >= 0 && std::uint64_t(i) < stock.prices.size());
        return static_cast<std::size_t>(i);
    };
    hosts.push_back({"price", {Integer}, Integer, [&](auto args) -> ScriptValue {
        return std::int64_t(stock.prices[index(args[0])]);
    }});
    hosts.push_back({"quote", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
        const auto at = index(args[0]);
        const auto price = std::get<std::int64_t>(args[1]);
        require(!written[at] && price >= INT32_MIN && price <= INT32_MAX);
        stock.prices[at] = static_cast<std::int32_t>(price);
        written[at] = true;
        return {};
    }});
    hosts.push_back({"random31", {}, Integer, [&](auto) -> ScriptValue {
        require(invoking);
        return std::int64_t(draws.draw(0, INT32_MAX));
    }});

    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 4> args{std::int64_t(month), std::int64_t(days),
        std::int64_t(company.size), std::int64_t(company.growth)};
    invoking = true;
    math.begin();
    const auto size = std::get<std::int64_t>(rule->invoke("grow", args, cancellation));
    invoking = false;
    math.end();
    require(written[month] && size >= INT32_MIN && size <= INT32_MAX);
    stock.month = month;
    company.size = static_cast<std::int32_t>(size);
    company.stock = std::move(stock);
    random = draws;
}

bool companyGrowthFactsKnown(const SessionState &state) {
    return state.companyWorld && !state.companyWorld->companies.empty() &&
        std::ranges::all_of(state.companyWorld->companies, [](const auto &company) { return company.stock.has_value(); });
}

bool companyGrowthSeedAllowed(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    if (!content.behavior(companyGrowthTarget).declaration.exports.contains("seed_allowed"))
        return companyGrowthFactsKnown(state);

    std::int64_t companies = 0;
    std::int64_t histories = 0;
    if (state.companyWorld) {
        companies = static_cast<std::int64_t>(state.companyWorld->companies.size());
        histories = std::ranges::count_if(state.companyWorld->companies, [](const auto &company) {
            return company.stock.has_value();
        });
    }
    auto rule = activateGrowth(content, {}, cancellation);
    const std::array<ScriptValue, 2> args{companies, histories};
    const auto allowed = std::get<bool>(rule->invoke("seed_allowed", args, cancellation));
    require(!allowed || (companies > 0 && histories == companies));
    return allowed;
}

std::uint32_t companyGrowthDeadline(const ContentSet &content, std::uint32_t date, bool initial,
                                    ScriptCancellation cancellation) {
    auto rule = activateGrowth(content, {}, cancellation);
    const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
    const auto next = std::get<std::int64_t>(rule->invoke("next_deadline", args, cancellation));
    require(next > 0 && next <= UINT32_MAX && (initial ? next >= date : next > date));
    return static_cast<std::uint32_t>(next);
}

void applyMonthlyCompanyGrowth(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    require(companyGrowthFactsKnown(candidate));
    auto &companies = candidate.companyWorld->companies;
    const auto order = namePreorder(companies.size(), [&](auto i) { return companies[i].nativeName(); });
    SessionRandom random(candidate.randomSeed);
    ScriptExtendedMath math;
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    SessionCompany *current = nullptr;
    bool grown = false;
    hosts.push_back({"grow_company", {ScriptKind::Integer}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
        const auto days = std::get<std::int64_t>(args[0]);
        require(current && !grown && days >= 0 && days <= INT32_MAX);
        growCompanyStock(content, *current, candidate.date, static_cast<std::int32_t>(days), random, cancellation);
        grown = true;
        return {};
    }});
    hosts.push_back({"random31", {}, ScriptKind::Integer, [&](auto) -> ScriptValue {
        require(current);
        return std::int64_t(random.draw(0, INT32_MAX));
    }});

    auto rule = activateGrowth(content, std::move(hosts), cancellation);
    for (const auto i : order) {
        current = &companies[i];
        grown = false;
        math.begin();
        const std::array<ScriptValue, 1> args{std::int64_t(current->growth)};
        const auto growth = std::get<std::int64_t>(rule->invoke("advance", args, cancellation));
        math.end();
        require(grown && growth >= INT32_MIN && growth <= INT32_MAX);
        current->growth = static_cast<std::int32_t>(growth);
        current = nullptr;
    }
    candidate.randomSeed = random.state();
}
}
