// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_mission.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::array outcomes{"unmatched", "missing-file", "encrypted-file", "completed", "rejected", "unsupported"};
const std::vector arguments{ScriptKind::String,  ScriptKind::String,  ScriptKind::String,  ScriptKind::String,
                            ScriptKind::String,  ScriptKind::Boolean, ScriptKind::String,  ScriptKind::Integer,
                            ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Number,
                            ScriptKind::Integer};
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid file-mission contract or input");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
FileMissionRule::FileMissionRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(fileMissionTarget);
    const auto evaluate = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("file-mission-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1 && evaluate != selected.declaration.exports.end() &&
            evaluate->second.arguments == arguments && evaluate->second.result == ScriptKind::String);
    _instance = content.activate(fileMissionTarget,
                                 {{"contains",
                                   {ScriptKind::String, ScriptKind::String},
                                   ScriptKind::Boolean,
                                   [](std::span<const ScriptValue> values) -> ScriptValue {
                                       const auto &body = std::get<std::string>(values[0]),
                                                  &needle = std::get<std::string>(values[1]);
                                       text(body, 32768);
                                       text(needle, 32768);
                                       return body.find(needle) != body.npos;
                                   }}},
                                 _cancellation);
}
void FileMissionRule::fail() noexcept {
    _failed = true;
    if (_instance) _instance->cancel();
}
bool FileMissionRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
FileMissionOutcome FileMissionRule::evaluate(const SessionMission &mission, const SessionDraft &mail,
                                             const MissionClaim &claim) {
    require(mission.id && claim.mission == mission.id && mission.type == 1);
    text(mission.contact, 127);
    text(mission.data, 63);
    text(mail.to, 127);
    text(mail.body, 32768);
    text(claim.description, 32768);
    if (mail.attachment) mail.attachment->validate();
    if (!checkActive()) throw std::runtime_error("File-mission rule is inactive");
    try {
        const auto *file = mail.attachment ? &*mail.attachment : nullptr;
        const std::array<ScriptValue, 13> args{mail.to,
                                               mail.body,
                                               mission.contact,
                                               claim.description,
                                               mission.data,
                                               bool(file),
                                               file ? file->title : std::string{},
                                               std::int64_t(file ? file->type : 0),
                                               std::int64_t(file ? file->size : 0),
                                               std::int64_t(file ? file->encrypted : 0),
                                               std::int64_t(file ? file->compressed : 0),
                                               double(file ? file->version : 0),
                                               std::int64_t(file ? file->softwareType : 0)};
        const auto result = std::get<std::string>(_instance->invoke("evaluate", args, _cancellation));
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end() && checkActive());
        HE_DEBUG(result == "unmatched" ? 3 : 2, Debug::Component::Mission, "File claim evaluated candidate mission=%u outcome=%s provider=%s",
                 mission.id, result.c_str(), _instance->provider().c_str());
        return static_cast<FileMissionOutcome>(found - outcomes.begin());
    } catch (...) {
        fail();
        throw std::runtime_error("File-mission evaluation failed: " + _instance->provider());
    }
}
} // namespace HackerElite
