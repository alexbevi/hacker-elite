// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_delete_mission.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::array outcomes{"unmatched", "file-present", "completed", "rejected", "unsupported"};
const std::vector arguments{ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
                            ScriptKind::String, ScriptKind::Boolean, ScriptKind::Boolean};
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid deletion-mission contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
FileDeleteMissionRule::FileDeleteMissionRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(fileDeleteMissionTarget);
    const auto evaluate = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("file-delete-mission-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && evaluate != selected.declaration.exports.end() &&
            evaluate->second.arguments == arguments && evaluate->second.result == ScriptKind::String);
    _instance = content.activate(fileDeleteMissionTarget,
                                 {{"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
                                   [](std::span<const ScriptValue> values) -> ScriptValue {
                                       const auto &body = std::get<std::string>(values[0]);
                                       const auto &needle = std::get<std::string>(values[1]);
                                       text(body, 32768);
                                       text(needle, 32768);
                                       return body.find(needle) != body.npos;
                                   }}},
                                 _cancellation);
}
void FileDeleteMissionRule::fail() noexcept {
    _failed = true;
    if (_instance) _instance->cancel();
}
bool FileDeleteMissionRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
FileDeleteMissionOutcome FileDeleteMissionRule::evaluate(const SessionMission &mission, const SessionDraft &mail,
                                                         const MissionClaim &claim, std::optional<bool> filePresent) {
    require(mission.id && claim.mission == mission.id && mission.type == 2);
    text(mission.contact, 127);
    text(mission.data, 63);
    text(mail.to, 127);
    text(mail.body, 32768);
    text(claim.description, 32768);
    if (!checkActive()) throw std::runtime_error("Deletion-mission rule is inactive");
    try {
        const std::array<ScriptValue, 7> args{mail.to, mail.body, mission.contact, claim.description, mission.data,
                                             filePresent.has_value(), filePresent.value_or(false)};
        const auto result = std::get<std::string>(_instance->invoke("evaluate", args, _cancellation));
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end() && checkActive());
        HE_DEBUG(result == "unmatched" ? 3 : 2, Debug::Component::Mission,
                 "Deletion claim evaluated candidate mission=%u outcome=%s provider=%s", mission.id,
                 result.c_str(), _instance->provider().c_str());
        return static_cast<FileDeleteMissionOutcome>(found - outcomes.begin());
    } catch (...) {
        fail();
        throw std::runtime_error("Deletion-mission evaluation failed: " + _instance->provider());
    }
}
} // namespace HackerElite
