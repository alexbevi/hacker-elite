// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/voice_transfer.h"
#include "game/file_bank.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "hacker-elite:tasks.voice-transfer";
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid voice transfer contract or outcome");
}
} // namespace
VoiceTransferRule::VoiceTransferRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(behavior);
    require(selected.requirements.contains("voice-transfer-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2);
    for (const auto name : {"required", "advance"}) {
        const auto found = selected.declaration.exports.find(name);
        require(found != selected.declaration.exports.end() &&
                found->second.arguments ==
                    std::vector{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer} &&
                found->second.result == ScriptKind::Integer);
    }
    auto hosts = _math.bindings();
    hosts.push_back(_math.binary32StoreBinding());
    _instance = content.activate(behavior, std::move(hosts), _cancellation);

    constexpr auto progressTarget = "hacker-elite:voice.analyser-download";
    const auto progress = content.behavior(progressTarget);
    const auto &exports = progress.declaration.exports;
    const auto update = exports.find("update");
    using enum ScriptKind;
    require(progress.requirements.contains("voice-analyser-download-v1") && !progress.declaration.stateSchema &&
            exports.size() == 1 && update != exports.end() &&
            update->second.arguments == std::vector{Integer, Integer, Integer} && update->second.result == Boolean);
    auto progressHosts = _math.bindings();
    progressHosts.push_back({"report_percentage", {Integer}, Nil, [this](auto args) -> ScriptValue {
        const auto value = std::get<std::int64_t>(args[0]);
        require(_percentage && !*_percentage && value >= INT32_MIN && value <= INT32_MAX);
        *_percentage = static_cast<std::int32_t>(value);
        return {};
    }});
    _progressRule = content.activate(progressTarget, std::move(progressHosts), _cancellation);
}
void VoiceTransferRule::fail() noexcept {
    _failed = true;
    _math.end();
    if (_instance) _instance->cancel();
    if (_progressRule) _progressRule->cancel();
}
bool VoiceTransferRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
std::int32_t VoiceTransferRule::invoke(std::string_view operation, const std::array<ScriptValue, 3> &arguments,
                                      std::int32_t minimum, std::int32_t maximum) {
    if (!checkActive()) throw std::runtime_error("Voice transfer rule is inactive");
    try {
        if (operation == "required") _math.begin();
        const auto result = std::get<std::int64_t>(_instance->invoke(operation, arguments, _cancellation));
        require(result >= minimum && result <= maximum && checkActive());
        _math.end();
        return static_cast<std::int32_t>(result);
    } catch (...) {
        fail();
        throw std::runtime_error("Voice transfer evaluation failed: " + _instance->provider());
    }
}
std::int32_t VoiceTransferRule::required(std::int32_t size, std::int32_t modem, std::int32_t bandwidthLimit) {
    require(size >= 0 && std::size_t(size) <= FileBank::maxCapacity && modem > 0 && modem <= 100000 &&
            bandwidthLimit > 0);
    return invoke("required", {std::int64_t(size), std::int64_t(modem), std::int64_t(bandwidthLimit)}, 0, INT32_MAX);
}
std::int32_t VoiceTransferRule::advance(std::int32_t required, std::int32_t completed, std::int32_t units) {
    require(required >= 0 && completed >= 0 && completed < std::max(1, required) && units >= 0);
    return invoke("advance", {std::int64_t(required), std::int64_t(completed), std::int64_t(units)}, completed,
                  std::max(1, required));
}

VoiceTransferProgress VoiceTransferRule::progress(std::int32_t required, std::int32_t completed, std::int32_t units) {
    require(required >= 0 && completed >= 0 && completed <= std::max(1, required) && units >= 0 && !_percentage);
    if (!checkActive()) throw std::runtime_error("Voice transfer rule is inactive");

    VoiceTransferProgress candidate;
    _percentage = &candidate.percentage;
    struct Reset {
        std::optional<std::int32_t> *&value;
        ~Reset() { value = nullptr; }
    } reset{_percentage};

    try {
        _math.begin();
        const std::array<ScriptValue, 3> args{std::int64_t(required), std::int64_t(completed), std::int64_t(units)};
        candidate.complete = std::get<bool>(_progressRule->invoke("update", args, _cancellation));
        require((!candidate.complete || !candidate.percentage) && checkActive());
        _math.end();
        return candidate;
    } catch (...) {
        fail();
        throw std::runtime_error("Voice download progress evaluation failed: " + _progressRule->provider());
    }
}
} // namespace HackerElite
