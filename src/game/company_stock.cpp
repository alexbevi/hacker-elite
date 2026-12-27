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
    const auto apply = exports.find("apply");
    const auto advance = exports.find("advance");
    const auto operations = 1u + exports.contains("seed_allowed") + exports.contains("apply") + exports.contains("advance");
    require(selected.requirements.contains("company-growth-v1") && !selected.declaration.stateSchema &&
        exports.size() == operations && exports.contains("next_deadline") &&
        exports.at("next_deadline").arguments == std::vector{Integer, Boolean} &&
        exports.at("next_deadline").result == Integer);
    require(seed == exports.end() ||
        (seed->second.arguments == std::vector{Integer, Integer} && seed->second.result == Boolean));
    require(apply != exports.end() || advance != exports.end());
    require(apply == exports.end() ||
        (apply->second.arguments == std::vector{Integer} && apply->second.result == Nil));
    require(advance == exports.end() ||
        (advance->second.arguments == std::vector{Integer} && advance->second.result == Integer));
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
    using enum ScriptKind;
    auto &companies = candidate.companyWorld->companies;
    const auto order = namePreorder(companies.size(), [&](auto i) { return companies[i].nativeName(); });
    const bool batch = content.behavior(companyGrowthTarget).declaration.exports.contains("apply");
    SessionRandom random(candidate.randomSeed);
    ScriptExtendedMath math;
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    enum class Update { Pending, StockGrown, Complete };
    std::vector<Update> updates(order.size(), Update::Pending);
    bool invoking = false;
    std::size_t current = 0;
    const auto company = [&](std::size_t at) -> SessionCompany & { return companies[order[at]]; };
    const auto index = [&](const ScriptValue &value) {
        const auto at = std::get<std::int64_t>(value);
        require(invoking && at > 0 && std::uint64_t(at) <= order.size());
        return static_cast<std::size_t>(at - 1);
    };
    const auto grow = [&](std::size_t at, const ScriptValue &value) {
        const auto days = std::get<std::int64_t>(value);
        require(invoking && updates[at] == Update::Pending && days >= 0 && days <= INT32_MAX);
        growCompanyStock(content, company(at), candidate.date, static_cast<std::int32_t>(days), random, cancellation);
        updates[at] = Update::StockGrown;
    };
    const auto setRate = [&](std::size_t at, const ScriptValue &value) {
        const auto rate = std::get<std::int64_t>(value);
        require(updates[at] == Update::StockGrown && rate >= INT32_MIN && rate <= INT32_MAX);
        company(at).growth = static_cast<std::int32_t>(rate);
        updates[at] = Update::Complete;
    };
    hosts.push_back({"random31", {}, Integer, [&](auto) -> ScriptValue {
        require(invoking);
        return std::int64_t(random.draw(0, INT32_MAX));
    }});

    if (batch) {
        hosts.push_back({"growth_rate", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(company(index(args[0])).growth);
        }});
        hosts.push_back({"grow_stock", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            grow(index(args[0]), args[1]);
            return {};
        }});
        hosts.push_back({"set_growth_rate", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            setRate(index(args[0]), args[1]);
            math.end();
            math.begin();
            return {};
        }});
    } else {
        hosts.push_back({"grow_company", {Integer}, Nil, [&](auto args) -> ScriptValue {
            grow(current, args[0]);
            return {};
        }});
    }

    auto rule = activateGrowth(content, std::move(hosts), cancellation);
    invoking = true;
    if (batch) {
        math.begin();
        const std::array<ScriptValue, 1> args{std::int64_t(order.size())};
        rule->invoke("apply", args, cancellation);
        math.end();
        require(std::ranges::find(updates, Update::StockGrown) == updates.end());
    } else {
        for (; current < order.size(); ++current) {
            math.begin();
            const std::array<ScriptValue, 1> args{std::int64_t(company(current).growth)};
            setRate(current, rule->invoke("advance", args, cancellation));
            math.end();
        }
    }
    candidate.randomSeed = random.state();
}

void addCompanyGrowthEventBindings(std::vector<ScriptHostFunction> &actions, const ContentSet &content,
                                  SessionState &candidate, const WorldEvent &event, bool &applied,
                                  ScriptCancellation cancellation) {
    if (!event.pack->stateless) return;
    const auto &key = *event.pack;
    const bool originalEvent = key.owner == "hacker-elite" && key.name == "company-growth";
    if (!originalEvent &&
        !content.behavior(key.owner + ":events." + key.name).requirements.contains("company-growth-v1")) return;

    using enum ScriptKind;
    const auto grow = [&content, &candidate, &applied, cancellation](std::span<const ScriptValue>) -> ScriptValue {
        require(!applied);
        applyMonthlyCompanyGrowth(content, candidate, cancellation);
        applied = true;
        return {};
    };
    const auto next = [&content, cancellation](std::int64_t date) -> ScriptValue {
        require(date > 0 && date <= UINT32_MAX);
        return std::int64_t(companyGrowthDeadline(content, static_cast<std::uint32_t>(date), false, cancellation));
    };
    actions.push_back({"grow_companies", {}, Nil, grow});
    actions.push_back({"company_growth_deadline", {Integer}, Integer, [next](auto args) -> ScriptValue {
        return next(std::get<std::int64_t>(args[0]));
    }});
    if (originalEvent) {
        actions.push_back({"apply", {}, Nil, grow});
        actions.push_back({"next_deadline", {}, Integer, [next, &applied, &event](auto) -> ScriptValue {
            require(applied);
            return next(event.date);
        }});
    }
}
}
