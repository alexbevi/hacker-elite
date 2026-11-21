// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_stock.h"
#include "game/game_date.h"
#include "scripts/extended_math.h"
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.company-stock";

void require(bool condition) {
    if (!condition) throw std::runtime_error("Invalid company stock operation");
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
    require(written[month] && size >= 0 && size <= INT32_MAX);
    stock.month = month;
    company.size = static_cast<std::int32_t>(size);
    company.stock = std::move(stock);
    random = draws;
}
}
