// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/account_change_mission.h"
#include "scripts/program.h"
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid account-change mission contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
AccountChangeMissionOutcome evaluateAccountChangeMission(
    const ContentSet &content, const AccountChangeObjective &objective,
    const std::optional<AccountChangeMissionValues> &source,
    const std::optional<AccountChangeMissionValues> &destination, ScriptCancellation cancellation) {
    for (const auto *bank : {&objective.source.bank, &objective.destination.bank}) {
        require(!bank->empty()); text(*bank, 23);
    }
    for (const auto *facts : {&source, &destination}) if (*facts) (*facts)->logs.validate();
    if (objective.source == objective.destination) require(source == destination);
    const auto selected = content.behavior(accountChangeMissionTarget);
    const auto operation = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("account-change-mission-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && operation != selected.declaration.exports.end() &&
        operation->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::String,
            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} &&
        operation->second.result == ScriptKind::String);
    try {
        bool invoking = false;
        const auto active = [&] {
            if (cancellation && cancellation->load())
                throw ScriptError(ScriptFailure::Cancelled, "Account-change query cancelled");
            require(invoking);
        };
        const auto facts = [&](std::string_view side) -> const std::optional<AccountChangeMissionValues> & {
            active();
            if (side == "source") return source;
            require(side == "destination"); return destination;
        };
        const auto log = [&](std::span<const ScriptValue> arguments) -> const std::optional<AccessLog> & {
            const auto &account = facts(std::get<std::string>(arguments[0]));
            const auto slot = std::get<std::int64_t>(arguments[1]);
            require(account && slot >= 0 && static_cast<std::uint64_t>(slot) < account->logs.entries().size());
            return account->logs.entries()[static_cast<std::size_t>(slot)].original;
        };
        const auto data = [&](std::span<const ScriptValue> arguments) -> const std::optional<std::string> & {
            const auto &entry = log(arguments);
            const auto field = std::get<std::int64_t>(arguments[2]);
            require(entry && field >= 0 && field < 3);
            return entry->data[static_cast<std::size_t>(field)];
        };
        auto instance = content.activate(accountChangeMissionTarget, {
            {"known", {ScriptKind::String}, ScriptKind::Boolean, [&](std::span<const ScriptValue> a) -> ScriptValue {
                return facts(std::get<std::string>(a[0])).has_value();
            }},
            {"balance", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = facts(std::get<std::string>(a[0])); require(value.has_value());
                return std::int64_t(value->balance);
            }},
            {"log_count", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = facts(std::get<std::string>(a[0])); require(value.has_value());
                return static_cast<std::int64_t>(value->logs.entries().size());
            }},
            {"log_exists", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return log(a).has_value(); }},
            {"log_type", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = log(a); require(value.has_value()); return std::int64_t(value->type);
                }},
            {"log_data_mask", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = log(a); require(value.has_value());
                    std::int64_t mask = 0;
                    for (std::size_t i = 0; i < value->data.size(); ++i)
                        if (value->data[i]) mask |= std::int64_t{1} << i;
                    return mask;
                }},
            {"log_data", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    const auto &value = data(a); require(value.has_value()); return *value;
                }},
            {"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
                [&](std::span<const ScriptValue> a) -> ScriptValue {
                    active(); const auto &value = std::get<std::string>(a[0]), &needle = std::get<std::string>(a[1]);
                    text(value, AccessLogBank::maxDataBytes); text(needle, AccessLogBank::maxDataBytes);
                    return value.find(needle) != value.npos;
                }}}, cancellation);
        invoking = true;
        const std::array<ScriptValue, 7> arguments{objective.source.bank, std::int64_t(objective.source.number),
            objective.destination.bank, std::int64_t(objective.destination.number), std::int64_t(objective.amount),
            std::int64_t(objective.sourceBalance), std::int64_t(objective.destinationBalance)};
        const auto result = instance->invoke("evaluate", arguments, cancellation);
        invoking = false;
        const auto &outcome = std::get<std::string>(result);
        if (outcome == "completed") return AccountChangeMissionOutcome::Completed;
        if (outcome == "not-transferred") return AccountChangeMissionOutcome::NotTransferred;
        if (outcome == "incorrect-amount") return AccountChangeMissionOutcome::IncorrectAmount;
        require(outcome == "unsupported"); return AccountChangeMissionOutcome::Unsupported;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Account-change mission evaluation failed: " + selected.provider);
    } catch (const std::exception &) {
        throw std::runtime_error("Account-change mission evaluation failed: " + selected.provider);
    }
}
} // namespace HackerElite
