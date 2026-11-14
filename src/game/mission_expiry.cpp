// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_expiry.h"
#include <algorithm>
#include <array>
#include <set>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
}
MissionExpiry::MissionExpiry(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(missionExpiryTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *key, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(key);
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("mission-expiry-v1") && !selected.declaration.stateSchema && exports.size() == 2 &&
                matches("expire", {ScriptKind::Integer}, ScriptKind::Nil) &&
                matches("next_deadline", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Integer),
            "Invalid mission-expiry-v1 provider");
}
bool MissionExpiry::checkActive() {
    if (_cancellation && _cancellation->load()) cancel();
    return !_failed;
}
std::uint32_t MissionExpiry::nextDeadline(std::uint32_t date, bool initial) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        auto instance = _content->activate(missionExpiryTarget, {}, _cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
        const auto next = std::get<std::int64_t>(instance->invoke("next_deadline", args, _cancellation));
        require(checkActive() && next > 0 && next <= UINT32_MAX && (initial ? next >= date : next > date),
                "Invalid mission expiry deadline");
        return static_cast<std::uint32_t>(next);
    } catch (...) { cancel(); throw; }
}
SessionState MissionExpiry::expire(const SessionState &state) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        state.validate(*_content);
        require(state.missionBoard.has_value(), "Mission expiry requires a prepared board");
        const auto &offers = state.missionBoard->offers;
        std::set<std::uint32_t> removals;
        bool invoking = false;
        const auto active = [&] {
            require(checkActive() && invoking, "Mission expiry hosts require an active command");
        };
        const auto offer = [&](const ScriptValue &value) -> const SessionMissionOffer & {
            active();
            const auto index = std::get<std::int64_t>(value);
            require(index >= 1 && static_cast<std::uint64_t>(index) <= offers.size(), "Invalid captured offer index");
            return offers[index - 1];
        };
        auto instance = _content->activate(missionExpiryTarget, {
            {"offer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return std::int64_t(offers.size());
            }},
            {"offer_id", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(offer(a[0]).mission.id); }},
            {"offer_date", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(offer(a[0]).date); }},
            {"remove", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto id = std::get<std::int64_t>(a[0]);
                require(id >= 1 && id <= UINT32_MAX && std::ranges::any_of(offers,
                            [&](const auto &value) { return value.mission.id == id; }) &&
                            removals.insert(static_cast<std::uint32_t>(id)).second,
                        "Unknown or duplicate captured offer removal");
                return {};
            }}}, _cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
        instance->invoke("expire", args, _cancellation);
        invoking = false;
        require(checkActive(), "Mission expiry is inactive");
        auto result = state;
        std::erase_if(result.missionBoard->offers, [&](const auto &value) { return removals.contains(value.mission.id); });
        result.validate(*_content);
        require(checkActive(), "Mission expiry is inactive");
        return result;
    } catch (...) { cancel(); throw; }
}
} // namespace HackerElite
