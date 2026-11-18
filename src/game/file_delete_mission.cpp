// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_delete_mission.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::array outcomes{"unmatched", "file-present", "completed", "rejected", "unsupported", "awaiting-news"};
const std::vector arguments{ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
                            ScriptKind::String, ScriptKind::Boolean, ScriptKind::Boolean,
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
    require(selected.requirements.contains("file-delete-mission-v2") && !selected.declaration.stateSchema &&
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
                                   }},
                                  {"news_count", {}, ScriptKind::Integer,
                                   [this](std::span<const ScriptValue>) -> ScriptValue {
                                       require(_evidence && _evidence->news);
                                       return std::int64_t(_evidence->news->size());
                                   }},
                                  {"news_type", {ScriptKind::Integer}, ScriptKind::Integer,
                                   [this](std::span<const ScriptValue> a) -> ScriptValue {
                                       const auto i = std::get<std::int64_t>(a[0]);
                                       require(_evidence && _evidence->news && i >= 0 && std::uint64_t(i) < _evidence->news->size());
                                       return std::int64_t((*_evidence->news)[i].type);
                                   }},
                                  {"news_target", {ScriptKind::Integer}, ScriptKind::String,
                                   [this](std::span<const ScriptValue> a) -> ScriptValue {
                                       const auto i = std::get<std::int64_t>(a[0]);
                                       require(_evidence && _evidence->news && i >= 0 && std::uint64_t(i) < _evidence->news->size());
                                       return (*_evidence->news)[i].target;
                                   }}},
                                 _cancellation);
}
void FileDeleteMissionRule::fail() noexcept {
    _failed = true;
    _evidence = nullptr;
    if (_instance) _instance->cancel();
}
bool FileDeleteMissionRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
FileDeleteMissionOutcome FileDeleteMissionRule::evaluate(const SessionMission &mission, const SessionDraft &mail,
                                                         const MissionClaim &claim, std::optional<bool> filePresent,
                                                         FileDeletionEvidence evidence) {
    require(mission.id && claim.mission == mission.id && mission.type == 2);
    text(mission.contact, 127);
    text(mission.data, 63);
    text(mail.to, 127);
    text(mail.body, 32768);
    text(claim.description, 32768);
    text(mission.target, 63);
    require(!evidence.news || evidence.news->size() <= 4096);
    if (evidence.news) for (const auto &item : *evidence.news) text(item.target, 127);
    if (!checkActive()) throw std::runtime_error("Deletion-mission rule is inactive");
    try {
        const std::array<ScriptValue, 10> args{mail.to, mail.body, mission.contact, claim.description, mission.data,
            filePresent.has_value(), filePresent.value_or(false), mission.target, evidence.targetKnown, evidence.news.has_value()};
        _evidence = &evidence;
        const auto result = std::get<std::string>(_instance->invoke("evaluate", args, _cancellation));
        _evidence = nullptr;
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
