// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/remove_computer_mission.h"
#include "game/session_state.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid mission news query contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
MissionNewsOutcome evaluateNews(const ContentSet &content, std::string_view behavior, std::string_view feature,
    std::span<const ScriptValue> arguments, std::span<const MissionNews> news, ScriptCancellation cancellation) {
    require(news.size() <= 4096);
    const bool framing = behavior == frameUserMissionTarget;
    for (const auto &item : news) {
        text(item.target, 127);
        if (framing) text(item.related, 127);
    }
    const auto selected = content.behavior(behavior);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains(std::string(feature)) && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("evaluate") &&
            exports.at("evaluate").arguments == std::vector(arguments.size(), ScriptKind::String) &&
            exports.at("evaluate").result == ScriptKind::String);
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Mission news query cancelled");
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
        std::vector<ScriptHostFunction> hosts
            {{"news_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                 stopped(); require(invoking); return std::int64_t(news.size());
             }},
             {"news_type", {ScriptKind::Integer}, ScriptKind::Integer,
              [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(item(a).type); }},
             {"news_target", {ScriptKind::Integer}, ScriptKind::String,
              [&](std::span<const ScriptValue> a) -> ScriptValue { return item(a).target; }}};
        if (framing)
            hosts.push_back({"news_related", {ScriptKind::Integer}, ScriptKind::String,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return item(a).related; }});
        auto instance = content.activate(behavior, std::move(hosts), cancellation);
        invoking = true;
        const auto result = std::get<std::string>(instance->invoke("evaluate", arguments, cancellation));
        stopped();
        const auto found = std::ranges::find(missionNewsOutcomeNames, result);
        require(found != missionNewsOutcomeNames.end());
        const auto outcome = static_cast<MissionNewsOutcome>(found - missionNewsOutcomeNames.begin());
        require((outcome != MissionNewsOutcome::Partial || behavior == removeComputerMissionTarget) &&
                ((outcome != MissionNewsOutcome::WrongCrime && outcome != MissionNewsOutcome::CompletedDestruction) || framing));
        return outcome;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Mission news query failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Mission news query failed: " + selected.provider);
    }
}
} // namespace

RemoveComputerMissionOutcome evaluateRemoveComputerMission(const ContentSet &content, std::string_view address,
    std::span<const MissionNews> news, ScriptCancellation cancellation) {
    text(address, 23);
    require(!address.empty());
    const std::array<ScriptValue, 1> arguments{std::string(address)};
    return evaluateNews(content, removeComputerMissionTarget, "remove-computer-mission-v1", arguments, news, cancellation);
}

MissionNewsOutcome evaluateRemoveUserMission(const ContentSet &content, std::string_view person,
    std::span<const MissionNews> news, ScriptCancellation cancellation) {
    text(person, 63);
    require(!person.empty() && person != "PLAYER");
    const std::array<ScriptValue, 1> arguments{std::string(person)};
    return evaluateNews(content, removeUserMissionTarget, "remove-user-mission-v1", arguments, news, cancellation);
}

MissionNewsOutcome evaluateFrameUserMission(const ContentSet &content, std::string_view person, FrameUserCrime crime,
    std::string_view address, std::span<const MissionNews> news, ScriptCancellation cancellation) {
    text(person, 63);
    text(address, 23);
    const auto name = frameUserCrimeName(crime);
    require(!person.empty() && person != "PLAYER" && !name.empty() && (address.empty() == (crime == FrameUserCrime::Hacking)));
    const std::array<ScriptValue, 3> arguments{std::string(person), std::string(name), std::string(address)};
    const auto outcome = evaluateNews(content, frameUserMissionTarget, "frame-user-mission-v1", arguments, news, cancellation);
    require(outcome != MissionNewsOutcome::CompletedDestruction || crime == FrameUserCrime::Destruction);
    return outcome;
}
} // namespace HackerElite
