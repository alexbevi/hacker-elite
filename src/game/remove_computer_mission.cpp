// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/remove_computer_mission.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid remove-computer query contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
RemoveComputerMissionOutcome evaluateRemoveComputerMission(
    const ContentSet &content, std::string_view address, std::span<const MissionNews> news,
    ScriptCancellation cancellation) {
    require(!address.empty() && news.size() <= 4096);
    text(address, 23);
    for (const auto &item : news)
        text(item.target, 127);
    const auto selected = content.behavior(removeComputerMissionTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("remove-computer-mission-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("evaluate") &&
            exports.at("evaluate").arguments == std::vector{ScriptKind::String} &&
            exports.at("evaluate").result == ScriptKind::String);
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Remove-computer query cancelled");
    };
    try {
        stopped();
        bool invoking = false;
        const auto item = [&](std::span<const ScriptValue> a) -> const MissionNews & {
            stopped();
            const auto index = std::get<std::int64_t>(a[0]);
            require(invoking && index >= 0 && std::uint64_t(index) < news.size());
            return news[index];
        };
        auto instance = content.activate(removeComputerMissionTarget,
            {{"news_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                 stopped(); require(invoking); return std::int64_t(news.size());
             }},
             {"news_type", {ScriptKind::Integer}, ScriptKind::Integer,
              [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(item(a).type); }},
             {"news_target", {ScriptKind::Integer}, ScriptKind::String,
              [&](std::span<const ScriptValue> a) -> ScriptValue { return item(a).target; }}}, cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> arguments{std::string(address)};
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        stopped();
        constexpr std::array outcomes{"completed", "partial", "awaiting-news", "unsupported"};
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end());
        return static_cast<RemoveComputerMissionOutcome>(found - outcomes.begin());
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Remove-computer query failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Remove-computer query failed: " + selected.provider);
    }
}
} // namespace HackerElite
