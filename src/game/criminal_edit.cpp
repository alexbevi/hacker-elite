// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/criminal_edit.h"
#include "game/record_bank.h"
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:records.criminal-edit";
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid criminal edit contract or candidate");
}
void text(std::string_view value) {
    require(value.size() <= RecordBank::maxValueBytes && value.find('\0') == value.npos);
}
} // namespace
CriminalEditRule::CriminalEditRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == arguments &&
               found->second.result == result;
    };
    require(selected.requirements.contains("criminal-edit-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("can_edit", {ScriptKind::Integer}, ScriptKind::Boolean) &&
            matches("change",
                    {ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean,
                     ScriptKind::String, ScriptKind::String},
                    ScriptKind::Nil));
}
bool CriminalEditRule::checkActive() {
    if (_cancellation && _cancellation->load())
        _failed = true;
    return !_failed;
}
bool CriminalEditRule::canEdit(std::int32_t security) {
    require(security >= 0 && checkActive());
    try {
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue, 1> arguments{std::int64_t(security)};
        const auto result = std::get<bool>(instance->invoke("can_edit", arguments, _cancellation));
        require(checkActive());
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Criminal edit permission evaluation failed: " + _provider);
    }
}
CriminalEditCandidate CriminalEditRule::change(CriminalEditAction action, std::int32_t security,
                                               bool proxyRunning, const std::optional<std::string> &history,
                                               const std::string &conviction) {
    require((action == CriminalEditAction::Add || action == CriminalEditAction::Clear) && security >= 0 &&
            checkActive());
    if (history)
        text(*history);
    text(conviction);
    try {
        bool running = false;
        std::optional<CriminalEditCandidate> pending;
        std::vector<ScriptHostFunction> hosts{
            {"publish",
             {ScriptKind::String, ScriptKind::Boolean, ScriptKind::String},
             ScriptKind::Nil,
             [&](std::span<const ScriptValue> values) -> ScriptValue {
                 require(running && !pending);
                 const auto &status = std::get<std::string>(values[0]);
                 const bool write = std::get<bool>(values[1]);
                 const auto &value = std::get<std::string>(values[2]);
                 text(value);
                 require((status == "allowed" || status == "access-denied" || status == "proxy-denied") &&
                         (write || value.empty()) && (status == "allowed" || !write));
                 const auto outcome = status == "allowed"        ? RecordEditAccess::Allowed
                                      : status == "proxy-denied" ? RecordEditAccess::ProxyDenied
                                                                 : RecordEditAccess::AccessDenied;
                 pending = CriminalEditCandidate{outcome, write ? std::optional(value) : std::nullopt};
                 return {};
             }}};
        auto instance = _content->activate(target, std::move(hosts), _cancellation);
        const std::array<ScriptValue, 6> arguments{action == CriminalEditAction::Add ? std::string("add")
                                                                                     : std::string("clear"),
                                                   std::int64_t(security),
                                                   proxyRunning,
                                                   history.has_value(),
                                                   history.value_or(""),
                                                   conviction};
        running = true;
        (void)instance->invoke("change", arguments, _cancellation);
        require(pending.has_value() && checkActive());
        return std::move(*pending);
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Criminal edit evaluation failed: " + _provider);
    }
}
} // namespace HackerElite
