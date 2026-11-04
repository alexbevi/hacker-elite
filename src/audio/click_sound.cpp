// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/click_sound.h"
#include "audio/resource_key.h"
#include <cmath>
#include <stdexcept>

namespace HackerElite {
ClickSound::ClickSound(const ContentSet &content, const Resources &resources, AudioOutput &output,
                       ScriptCancellation cancellation)
    : _output(output) {
    constexpr auto target = "org.hackerelite.base:ui.click";
    const auto selected = content.behavior(target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto configure = exports.find("configure");
    if (!selected.requirements.contains("ui-click-v1") || selected.declaration.stateSchema || exports.size() != 1 ||
        configure == exports.end() || !configure->second.arguments.empty() ||
        configure->second.result != ScriptKind::Nil)
        throw std::runtime_error("Click sound requires ui-click-v1 and transient configure export");
    bool configuring = false;
    std::optional<ClickSelection> pending;
    std::vector<ScriptHostFunction> hosts{
        {"click_sound",
         {ScriptKind::String, ScriptKind::Number},
         ScriptKind::Nil,
         [&](std::span<const ScriptValue> args) -> ScriptValue {
             const auto gain = std::get<double>(args[1]);
             if (!configuring || pending || !std::isfinite(gain) || gain < 0 || gain > 1)
                 throw std::invalid_argument("Click configuration requires one bounded sound/gain command");
             pending =
                 ClickSelection{Detail::audioResourceKey(std::get<std::string>(args[0])), static_cast<float>(gain)};
             return {};
         }}};
    try {
        auto instance = content.activate(target, std::move(hosts), cancellation);
        configuring = true;
        instance->invoke("configure", {}, cancellation);
        if (cancellation && cancellation->load())
            throw std::runtime_error("Click configuration cancelled");
    } catch (...) {
        throw std::runtime_error("Click sound provider failed");
    }
    _selection = std::move(pending);
    if (!_selection)
        return;
    try {
        _output.loadEffect(_selection->resource, resources.read(_selection->resource));
        _availability = ClickAvailability::Ready;
    } catch (const std::exception &) {
        // Native/source skip unavailable samples; keep that result distinct from silence.
        _availability = ClickAvailability::Unavailable;
    }
}
std::optional<EffectVoice> ClickSound::play() {
    if (_availability != ClickAvailability::Ready)
        return {};
    return _output.playEffect(_selection->resource, _selection->gain);
}
} // namespace HackerElite
