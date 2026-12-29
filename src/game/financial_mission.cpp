// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/financial_mission.h"
#include "game/mission_text.h"
#include "scripts/program.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool ok) {
    if (!ok)
        throw std::runtime_error("Invalid financial mission contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
FinancialMissionOutcome evaluateFinancialMission(const ContentSet &content, const SessionMission &mission,
                                                 const SessionDraft &mail, const MissionClaim &claim,
                                                 const FinancialMissionAccountSource &accountSource,
                                                 ScriptCancellation cancellation) {
    require(mission.id && mission.id == claim.mission && mission.type == 3 && mission.financialQuery &&
            !mission.recordChange && !mission.target.empty() && mission.data.empty() &&
            mission.displayFile.empty());
    const auto &query = *mission.financialQuery;
    query.validate();
    text(mission.target, 23);
    text(mail.to, 127);
    text(mail.body, 32768);
    text(mission.contact, 127);
    text(claim.description, 32768);
    const auto selected = content.behavior(financialMissionTarget);
    const auto operation = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("financial-mission-v2") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && operation != selected.declaration.exports.end() &&
            operation->second.arguments ==
                std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
                            ScriptKind::String, ScriptKind::Integer, ScriptKind::String, ScriptKind::String} &&
            operation->second.result == ScriptKind::String);
    try {
        const auto stopped = [&] {
            if (cancellation && cancellation->load())
                throw ScriptError(ScriptFailure::Cancelled, "Financial query cancelled");
        };
        bool invoking = false;
        const auto active = [&] {
            stopped();
            require(invoking);
        };
        bool accountRead = false;
        std::optional<FinancialMissionValues> account;
        const auto observeAccount = [&]() -> const std::optional<FinancialMissionValues> & {
            active();
            if (!accountRead) {
                if (accountSource) account = accountSource({mission.target, query.account});
                accountRead = true;
            }
            return account;
        };
        auto instance = content.activate(financialMissionTarget,
                                         {{"account_known",
                                           {},
                                           ScriptKind::Boolean,
                                           [&](std::span<const ScriptValue>) -> ScriptValue {
                                               return observeAccount().has_value();
                                           }},
                                          {"balance",
                                           {},
                                           ScriptKind::Integer,
                                           [&](std::span<const ScriptValue>) -> ScriptValue {
                                               const auto &value = observeAccount();
                                               require(value.has_value());
                                               return std::int64_t(value->balance);
                                           }},
                                          {"loan",
                                           {},
                                           ScriptKind::Integer,
                                           [&](std::span<const ScriptValue>) -> ScriptValue {
                                               const auto &value = observeAccount();
                                               require(value.has_value());
                                               return std::int64_t(value->loan);
                                           }},
                                          {"contains",
                                           {ScriptKind::String, ScriptKind::String},
                                           ScriptKind::Boolean,
                                           [&](std::span<const ScriptValue> a) -> ScriptValue {
                                               active();
                                               const auto &value = std::get<std::string>(a[0]),
                                                          &needle = std::get<std::string>(a[1]);
                                               text(value, 32768);
                                               text(needle, 32768);
                                               return value.find(needle) != value.npos;
                                           }},
                                          {"ascii_contains",
                                           {ScriptKind::String, ScriptKind::String},
                                           ScriptKind::Boolean,
                                           [&](std::span<const ScriptValue> a) -> ScriptValue {
                                               active();
                                               const auto &value = std::get<std::string>(a[0]),
                                                          &needle = std::get<std::string>(a[1]);
                                               text(value, 32768);
                                               text(needle, 32768);
                                               return missionAsciiContains(value, needle);
                                           }}},
                                         cancellation);
        stopped();
        invoking = true;
        const std::array<ScriptValue, 8> arguments{
            mail.to,
            mail.body,
            mission.contact,
            claim.description,
            mission.target,
            std::int64_t(query.account),
            std::string(financialQueryModeName(query.mode)), query.receiver.value_or("")};
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        invoking = false;
        stopped();
        constexpr std::array outcomes{"unmatched", "inaccurate", "completed", "rejected", "unsupported", "not-responsible"};
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end());
        return static_cast<FinancialMissionOutcome>(found - outcomes.begin());
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Financial mission evaluation failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Financial mission evaluation failed: " + selected.provider);
    }
}
} // namespace HackerElite
