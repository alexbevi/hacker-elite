// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_deleter.h"
#include "game/file_bank.h"
#include <algorithm>
#include <array>
#include <optional>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:tasks.file-deleter";
constexpr std::string_view stateTarget = "hacker-elite:tasks.file-deleter-state";
constexpr std::string_view bindingTarget = "hacker-elite:tasks.file-deleter-target";

std::string phaseName(FileDeleterPhase phase) {
    switch (phase) {
    case FileDeleterPhase::Target: return "target";
    case FileDeleterPhase::Deleting: return "deleting";
    case FileDeleterPhase::Finished: return "finished";
    }
    throw std::logic_error("Invalid File Deleter phase");
}
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid File Deleter contract or work");
}
std::int32_t work(const ScriptValue &value) {
    const auto result = std::get<std::int64_t>(value);
    require(result >= 0 && result <= INT32_MAX);
    return static_cast<std::int32_t>(result);
}
}
FileDeleterRule::FileDeleterRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("file-deleter-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("required", {ScriptKind::Integer}, ScriptKind::Integer) &&
            matches("advance", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil));

    using enum ScriptKind;
    const auto stateRule = content.behavior(stateTarget);
    _stateProvider = stateRule.provider;
    _checksPickup = stateRule.requirements.contains("file-deleter-pickup-v2");
    const auto &stateExports = stateRule.declaration.exports;
    const auto tick = stateExports.find("tick");
    require(stateRule.requirements.contains("file-deleter-v1") && !stateRule.declaration.stateSchema &&
            stateExports.size() == 1 && tick != stateExports.end() &&
            tick->second.arguments == std::vector{String, Boolean, Boolean, Boolean, Boolean} &&
            tick->second.result == String);

    const auto bindingRule = content.behavior(bindingTarget);
    _targetProvider = bindingRule.provider;
    const auto &bindingExports = bindingRule.declaration.exports;
    const auto accept = bindingExports.find("accept");
    require(bindingRule.requirements.contains("file-deleter-v1") && !bindingRule.declaration.stateSchema &&
            bindingExports.size() == 1 && accept != bindingExports.end() &&
            accept->second.arguments == std::vector{String, Integer, Boolean} &&
            accept->second.result == Boolean);
}
bool FileDeleterRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
bool FileDeleterRule::acceptsTarget(FileDeleterPhase phase, std::int32_t size, bool remote) {
    require(size >= -1 && size <= static_cast<std::int32_t>(FileBank::maxCapacity));
    if (!checkActive()) throw std::runtime_error("File Deleter rule is inactive");
    try {
        auto instance = _content->activate(bindingTarget, {}, _cancellation);
        const std::array<ScriptValue, 3> args{phaseName(phase), std::int64_t(size), remote};
        const bool accepted = std::get<bool>(instance->invoke("accept", args, _cancellation));
        if (accepted && (phase != FileDeleterPhase::Target || size < 0))
            throw std::logic_error("Cannot bind an unavailable File Deleter target");
        require(checkActive());
        return accepted;
    } catch (...) {
        throw std::runtime_error("File Deleter target acceptance failed: " + _targetProvider);
    }
}
std::int32_t FileDeleterRule::required(std::int32_t size) {
    require(size >= 0 && std::size_t(size) <= FileBank::maxCapacity);
    if (!checkActive()) throw std::runtime_error("File Deleter rule is inactive");
    try {
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue, 1> args{std::int64_t(size)};
        const auto result = work(instance->invoke("required", args, _cancellation));
        require(checkActive());
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("File Deleter required-work evaluation failed: " + _provider);
    }
}
FileDeletionProgress FileDeleterRule::advance(std::int32_t required, std::int32_t completed, std::int32_t units) {
    require(required >= 0 && completed >= 0 && completed <= std::max(1, required) && units >= 0);
    if (!checkActive()) throw std::runtime_error("File Deleter rule is inactive");
    try {
        bool running = false;
        std::optional<FileDeletionProgress> pending;
        auto instance = _content->activate(target,
            {{"publish", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
              [&](std::span<const ScriptValue> args) -> ScriptValue {
                  require(running && !pending);
                  const auto next = work(args[0]);
                  require(next <= std::max(1, required));
                  pending = FileDeletionProgress{next, std::get<bool>(args[1])};
                  return {};
              }}}, _cancellation);
        const std::array<ScriptValue, 3> args{std::int64_t(required), std::int64_t(completed), std::int64_t(units)};
        running = true;
        (void)instance->invoke("advance", args, _cancellation);
        require(pending.has_value() && checkActive());
        return *pending;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("File Deleter progress evaluation failed: " + _provider);
    }
}
FileDeletionStep FileDeleterRule::tick(const FileDeleterState &state, const FileDeleterSource &source,
                                       std::int32_t units, bool eligible) {
    require(units >= 0);
    if (!checkActive()) throw std::runtime_error("File Deleter rule is inactive");
    try {
        using enum ScriptKind;
        const bool deleting = state.phase == FileDeleterPhase::Deleting;
        const bool available = source.available && (!source.remote || source.connected);
        std::optional<FileDeletionProgress> progress;
        FileDeletionStep result{state};
        bool running = false;
        bool requestedPickup = false;
        std::vector<ScriptHostFunction> hosts{
            {"advance", {}, Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && deleting && available && !progress);
                progress = advance(state.required, state.completed, units);
                return progress->erase;
            }},
            {"pickup", {}, Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && !requestedPickup && (!_checksPickup || eligible));
                requestedPickup = true;
                return {};
            }},
        };
        if (_checksPickup) {
            hosts.push_back({"pickup_eligible", {}, Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running);
                return eligible;
            }});
        }
        auto instance = _content->activate(stateTarget, std::move(hosts), _cancellation);
        const std::array<ScriptValue, 5> args{phaseName(state.phase), source.bound, source.available, source.remote,
                                              source.connected};
        running = true;
        const auto action = std::get<std::string>(instance->invoke("tick", args, _cancellation));
        require(checkActive());
        if (progress) result.state.completed = progress->completed;
        if (action == "start") {
            require(state.phase == FileDeleterPhase::Target && source.bound);
            result.state.phase = FileDeleterPhase::Deleting;
        } else if (action == "reset") {
            require(state.phase == FileDeleterPhase::Finished);
            result.state = {};
            result.clearSource = true;
        } else if (action == "erase") {
            require(progress && progress->erase);
            result.state.phase = FileDeleterPhase::Finished;
            result.erase = true;
        } else if (action == "retire") {
            require(deleting && !available && !requestedPickup);
            result.retire = true;
        } else {
            require(action == "hold");
        }
        result.pickup = requestedPickup && eligible;
        return result;
    } catch (...) {
        const bool progressFailed = _failed;
        _failed = true;
        throw std::runtime_error(progressFailed ? "File Deleter progress evaluation failed: " + _provider
                                               : "File Deleter work-state evaluation failed: " + _stateProvider);
    }
}
} // namespace HackerElite
