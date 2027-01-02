// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_stock.h"
#include "engine/event_cadence.h"
#include "game/game_date.h"
#include "game/pack_compatibility.h"
#include "engine/legacy_recurring_event.h"
#include "engine/pack_rule.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <memory>
#include <numeric>
#include <set>

namespace HackerElite {
namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid company stock operation");
}

constexpr PackNameOrder companyGrowthTraversal{
    "hacker-elite:world.company-growth-traversal", "company-growth-traversal-v1", "company_compare",
};

std::vector<std::string_view> companyNames(std::span<const SessionCompany> companies) {
    std::vector<std::string_view> names;
    names.reserve(companies.size());
    for (const auto &company : companies) names.push_back(company.nativeName());
    return names;
}

void validateGrowth(const ResolvedBehavior &selected) {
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
    const bool selectsOrder = selected.requirements.contains("company-growth-order-v1") ||
                              selected.requirements.contains("company-growth-indices-v1");
    require(!selectsOrder || apply != exports.end());
    require(apply == exports.end() ||
        (apply->second.arguments == std::vector{Integer} && apply->second.result == Nil));
    require(advance == exports.end() ||
        (advance->second.arguments == std::vector{Integer} && advance->second.result == Integer));
}

std::uint32_t legacyGrowthDeadline(const ContentSet &content, std::string_view growth, std::uint32_t date,
                                   const ScriptCancellation &cancellation) {
    validateGrowth(content.behavior(growth));
    return packEventCadence(content, growth, {date, false}, nullptr, cancellation);
}

std::unique_ptr<BehaviorInstance> activateGrowth(const ContentSet &content, std::string_view target,
                                                 std::vector<ScriptHostFunction> hosts, ScriptCancellation cancellation) {
    validateGrowth(content.behavior(target));
    return content.activate(target, std::move(hosts), cancellation);
}

} // namespace

void growCompanyStock(const ContentSet &content, std::string_view target, SessionCompany &company,
                        std::uint32_t date, std::int32_t days, SessionRandom &random, ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("company-stock-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("grow") &&
            exports.at("grow").arguments == std::vector(4, Integer) && exports.at("grow").result == Integer);

    auto stock = company.stock.value_or(CompanyStockHistory{});
    const auto calendarMonth = static_cast<std::uint8_t>(GameDate(date).fields().month - 1);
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
    std::optional<std::size_t> activeMonth;
    if (selected.requirements.contains("company-stock-active-month-v1")) {
        hosts.push_back({"active_month", {Integer}, Nil, [&](auto args) -> ScriptValue {
            require(!activeMonth);
            activeMonth = index(args[0]);
            return {};
        }});
    } else {
        activeMonth = calendarMonth;
    }

    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 4> args{std::int64_t(calendarMonth), std::int64_t(days),
        std::int64_t(company.size), std::int64_t(company.growth)};
    invoking = true;
    math.begin();
    const auto size = std::get<std::int64_t>(rule->invoke("grow", args, cancellation));
    invoking = false;
    math.end();
    require(activeMonth && written[*activeMonth] && size >= INT32_MIN && size <= INT32_MAX);
    stock.month = static_cast<std::uint8_t>(*activeMonth);
    company.size = static_cast<std::int32_t>(size);
    company.stock = std::move(stock);
    random = draws;
}

void CompanyStockInitializer::initialize(SessionCompany &company, std::uint32_t date, SessionRandom &random) {
    constexpr auto selector = "hacker-elite:world.company-stock-initializer";
    if (_rule.empty()) {
        const auto selected = _content.behavior(selector);
        if (selected.requirements.contains("company-stock-initializer-v2")) {
            using enum ScriptKind;
            const auto &exports = selected.declaration.exports;
            const auto select = exports.find("select");
            require(!selected.declaration.stateSchema && exports.size() == 1 && select != exports.end() &&
                    select->second.arguments.empty() && select->second.result == Nil);
            std::string rule;
            std::int32_t days = 0;
            invokeCheckedPackFlow(_content, selector, "select", {
                {"bind", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
                    const auto duration = std::get<std::int64_t>(args[1]);
                    require(rule.empty() && duration >= 0 && duration <= INT32_MAX);
                    rule = requirePackBehavior(std::get<std::string>(args[0]), basePackId, selected.provider,
                                               "Unavailable company stock initializer rule");
                    days = static_cast<std::int32_t>(duration);
                    return {};
                }},
            }, _cancellation);
            require(!rule.empty());
            _rule = std::move(rule);
            _days = days;
        } else {
            selectPackPolicyTargets(_content, selector, "company-stock-initializer-v1",
                                    std::span{&_rule, 1}, _cancellation);
        }
    }
    growCompanyStock(_content, _rule, company, date, _days, random, _cancellation);
}

ScriptHostFunction CompanyStockInitializer::binding(std::function<SessionCompany *(std::string_view)> newborn,
                                                    std::uint32_t date, SessionRandom &random,
                                                    std::optional<ScriptFailure> &childFailure) && {
    using enum ScriptKind;
    return {"initialize_stock", {String}, Nil,
        [initializer = std::move(*this), newborn = std::move(newborn), date, &random, &childFailure,
         initialized = std::set<std::string>{}](auto args) mutable -> ScriptValue {
            auto *company = newborn(std::get<std::string>(args[0]));
            if (!company || !initialized.insert(company->name).second)
                throw std::runtime_error("Stock initialization requires a company born in this invocation");
            try {
                initializer.initialize(*company, date, random);
            } catch (const ScriptError &error) {
                childFailure = error.reason;
                throw;
            }
            return {};
        }};
}

bool companyGrowthFactsKnown(const SessionState &state) {
    return state.companyWorld && !state.companyWorld->companies.empty() &&
        std::ranges::all_of(state.companyWorld->companies, [](const auto &company) { return company.stock.has_value(); });
}

bool companyGrowthSeedAllowed(const ContentSet &content, std::string_view target, const SessionState &state,
                              ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    validateGrowth(selected);
    if (!selected.declaration.exports.contains("seed_allowed"))
        return companyGrowthFactsKnown(state);

    std::int64_t companies = 0;
    std::int64_t histories = 0;
    if (state.companyWorld) {
        companies = static_cast<std::int64_t>(state.companyWorld->companies.size());
        histories = std::ranges::count_if(state.companyWorld->companies, [](const auto &company) {
            return company.stock.has_value();
        });
    }
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 2> args{companies, histories};
    const auto allowed = std::get<bool>(rule->invoke("seed_allowed", args, cancellation));
    require(!allowed || (companies > 0 && histories == companies));
    return allowed;
}

CompanyGrowthPlan::Stock CompanyGrowthPlan::currentStock(const SessionCompany &company) {
    require(company.stock.has_value());
    return {company.size, company.growth, *company.stock};
}

CompanyGrowthPlan::CompanyGrowthPlan(const ContentSet &content, SessionState &state, std::string_view growth,
                                     std::string_view stock, ScriptCancellation cancellation, Publication publication)
    : _seedBefore(state.randomSeed) {
    require(companyGrowthFactsKnown(state));
    using enum ScriptKind;
    auto &captured = state.companyWorld->companies;
    std::optional<std::vector<SessionCompany>> staged;
    if (publication == Publication::Staged) staged.emplace(captured);
    auto &companies = staged ? *staged : captured;
    const auto selected = content.behavior(growth);
    const bool usesCapturedIndices = selected.requirements.contains("company-growth-indices-v1");
    const bool selectsOrder = selected.requirements.contains("company-growth-order-v1");
    const bool batch = selected.declaration.exports.contains("apply");
    std::vector<std::size_t> order;
    const auto useStorageOrder = [&] {
        order.resize(captured.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
    };
    if (usesCapturedIndices) useStorageOrder();
    else if (batch && !selectsOrder)
        order = selectPackNameOrder(content, companyGrowthTraversal, companyNames(captured), cancellation);
    SessionRandom random(_seedBefore);
    ScriptExtendedMath math;
    auto hosts = math.bindings();
    hosts.push_back(math.binary32StoreBinding());
    enum class UpdateStatus { Pending, StockGrown, Complete };
    std::vector<UpdateStatus> updates(captured.size(), UpdateStatus::Pending);
    bool invoking = false;
    std::size_t current = 0;
    const auto capturedIndex = [&](std::size_t at) { return batch ? order[at] : at; };
    const auto company = [&](std::size_t at) -> SessionCompany & { return companies[capturedIndex(at)]; };
    const auto index = [&](const ScriptValue &value) {
        const auto at = std::get<std::int64_t>(value);
        require(invoking && at > 0 && std::uint64_t(at) <= order.size());
        return static_cast<std::size_t>(at - 1);
    };
    const auto grow = [&](std::size_t at, const ScriptValue &value) {
        const auto days = std::get<std::int64_t>(value);
        require(invoking && updates[at] == UpdateStatus::Pending && days >= 0 && days <= INT32_MAX);
        growCompanyStock(content, stock, company(at), state.date, static_cast<std::int32_t>(days), random, cancellation);
        updates[at] = UpdateStatus::StockGrown;
    };
    const auto setRate = [&](std::size_t at, const ScriptValue &value) {
        const auto rate = std::get<std::int64_t>(value);
        require(updates[at] == UpdateStatus::StockGrown && rate >= INT32_MIN && rate <= INT32_MAX);
        company(at).growth = static_cast<std::int32_t>(rate);
        if (staged) {
            const auto originalIndex = capturedIndex(at);
            const auto &original = captured[originalIndex];
            _updates.push_back({originalIndex, original.name, currentStock(original), currentStock(company(at))});
        }
        updates[at] = UpdateStatus::Complete;
    };
    hosts.push_back({"random31", {}, Integer, [&](auto) -> ScriptValue {
        require(invoking);
        return std::int64_t(random.draw(0, INT32_MAX));
    }});
    if (usesCapturedIndices) {
        hosts.push_back({"company_compare", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto first = captured[index(args[0])].nativeName();
            const auto second = captured[index(args[1])].nativeName();
            return std::int64_t(first.compare(second));
        }});
    } else if (selectsOrder) {
        hosts.push_back({"company_order", {String}, Nil, [&](auto args) -> ScriptValue {
            require(invoking && order.empty());
            const auto &traversal = std::get<std::string>(args[0]);
            if (traversal == "name-preorder") {
                order = selectPackNameOrder(content, companyGrowthTraversal, companyNames(captured), cancellation);
            } else {
                require(traversal == "storage");
                useStorageOrder();
            }
            return {};
        }});
    }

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

    auto rule = activateGrowth(content, growth, std::move(hosts), cancellation);
    invoking = true;
    if (batch) {
        math.begin();
        const std::array<ScriptValue, 1> args{std::int64_t(captured.size())};
        rule->invoke("apply", args, cancellation);
        math.end();
        require(!order.empty() && std::ranges::find(updates, UpdateStatus::StockGrown) == updates.end());
    } else {
        visitPackNameOrder(content, companyGrowthTraversal, companyNames(captured), cancellation, [&](std::size_t at) {
            current = at;
            math.begin();
            const std::array<ScriptValue, 1> args{std::int64_t(company(current).growth)};
            setRate(current, rule->invoke("advance", args, cancellation));
            math.end();
        });
    }
    _seedAfter = random.state();
    if (publication == Publication::Candidate) publishRandom(state);
}

void CompanyGrowthPlan::applyNext(SessionState &state) {
    require(!_published && _next < _updates.size() && state.companyWorld.has_value());
    const auto &update = _updates[_next];
    auto &company = state.companyWorld->companies.at(update.index);
    require(company.name == update.name && currentStock(company) == update.before);
    company.size = update.after.size;
    company.growth = update.after.growth;
    company.stock = update.after.history;
    ++_next;
}

void CompanyGrowthPlan::publishRandom(SessionState &state) {
    require(!_published && _next == _updates.size() && state.randomSeed == _seedBefore);
    state.randomSeed = _seedAfter;
    _published = true;
}

void bindCompanyStockEvent(std::vector<ScriptHostFunction> &actions, std::optional<CompanyGrowthPlan> &plan,
                           const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                           const ResolvedBehavior &handler, bool named, std::optional<std::uint32_t> originalDate,
                           ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto prepare = [&plan, &content, &candidate, cancellation](std::string_view growth, std::string_view stock)
                             -> ScriptValue {
        require(!plan);
        plan.emplace(content, candidate, growth, stock, cancellation, CompanyGrowthPlan::Publication::Staged);
        return std::int64_t(plan->size());
    };
    const auto applyNext = [&plan, &candidate](auto) -> ScriptValue {
        require(plan.has_value());
        plan->applyNext(candidate);
        return {};
    };
    const auto publishRandom = [&plan, &candidate](auto) -> ScriptValue {
        require(plan.has_value());
        plan->publishRandom(candidate);
        return {};
    };
    const auto apply = [&content, cancellation, &plan, prepare, applyNext, publishRandom](
                           std::string_view growth, std::string_view stock) -> ScriptValue {
        require(!plan);
        invokeCheckedPackEffect(content, "hacker-elite:world.company-growth-legacy-flow",
                                "legacy-company-growth-flow-v1", {
            {"prepare_company_growth", {}, Integer, [prepare, growth, stock](auto) { return prepare(growth, stock); }},
            {"apply_company_stock_effect", {}, Nil, applyNext},
            {"publish_company_growth_rng", {}, Nil, publishRandom},
        }, cancellation);
        require(plan && plan->finished());
        return {};
    };
    const auto bindSteps = [&](const char *applyName) {
        actions.push_back({applyName, {}, Nil, applyNext});
        actions.push_back({"publish_company_growth_rng", {}, Nil, publishRandom});
    };
    if (named) {
        const auto bindNamed = [&](const char *name, ScriptKind result, auto operation) {
            actions.push_back({name, {String, String}, result,
                [owner = event.pack.owner, provider = handler.provider, operation](auto args) -> ScriptValue {
                    constexpr auto failure = "Invalid company stock operation";
                    const auto growth = requirePackBehavior(std::get<std::string>(args[0]), owner, provider, failure);
                    const auto stock = requirePackBehavior(std::get<std::string>(args[1]), owner, provider, failure);
                    return operation(growth, stock);
                }});
        };
        if (handler.requirements.contains("pack-company-stock-effects-v4")) {
            bindNamed("update_company_stock", Nil, [&plan, &content, &candidate, cancellation](
                          std::string_view growth, std::string_view stock) -> ScriptValue {
                require(!plan);
                plan.emplace(content, candidate, growth, stock, cancellation, CompanyGrowthPlan::Publication::Candidate);
                return {};
            });
        }
        bindNamed("prepare_company_stock_effects", Integer, prepare);
        bindSteps("apply_company_stock_effect");
        bindNamed("apply_company_stock_effects", Nil, apply);
        return;
    }

    const auto selection = std::make_shared<std::array<std::string, 2>>();
    const auto legacyRules = [&content, cancellation, selection]() -> const auto & {
        if (selection->front().empty())
            selectPackPolicyTargets(content, "hacker-elite:world.company-growth-legacy-rules",
                                    "company-growth-legacy-rules-v1", *selection, cancellation);
        return *selection;
    };
    bindLegacyRecurringEvent(actions,
        {"grow_companies", "company_growth_deadline",
         [apply, legacyRules] {
             const auto &[growth, stock] = legacyRules();
             apply(growth, stock);
         },
         [&plan] { return plan.has_value(); },
         [&content, legacyRules, cancellation](auto date) {
             return legacyGrowthDeadline(content, legacyRules().front(), date, cancellation);
         }},
        originalDate);
    if (handler.requirements.contains("company-growth-effects-v1")) {
        actions.push_back({"prepare_company_growth", {}, Integer, [prepare, legacyRules](auto) {
            const auto &[growth, stock] = legacyRules();
            return prepare(growth, stock);
        }});
        bindSteps("apply_company_growth");
    }
}

}
