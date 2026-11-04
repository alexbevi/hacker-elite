// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include "resources/detail.h"
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto target = "org.hackerelite.base:menu.music";
std::string resourceName(const std::string &input) {
    if (input.empty() || input.size() > 1024 || input.front() == '/' || input.find(':') != input.npos ||
        Detail::normalizeResourceName(input, "Music command") != input)
        throw std::invalid_argument("Music resource must be a bounded canonical relative key");
    std::size_t start = 0;
    do {
        const auto end = input.find('/', start);
        const auto component =
            std::string_view(input).substr(start, end == input.npos ? input.size() - start : end - start);
        if (component.empty() || component == "." || component == "..")
            throw std::invalid_argument("Invalid music resource component");
        if (end == input.npos)
            break;
        start = end + 1;
    } while (true);
    return input;
}
} // namespace
MenuMusicPolicy::MenuMusicPolicy(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto compatible = [&](std::string_view name, const std::vector<ScriptKind> &args) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == args && found->second.result == ScriptKind::Nil;
    };
    if (!selected.requirements.contains("menu-music-v1") || selected.declaration.stateSchema || exports.size() != 3 ||
        !compatible("request", {}) || !compatible("enabled", {ScriptKind::Boolean}) ||
        !compatible("update", {ScriptKind::Boolean, ScriptKind::Boolean}))
        throw std::runtime_error("Menu music requires menu-music-v1 and transient request/enabled/update exports");
    std::vector<ScriptHostFunction> host{
        {"music_start",
         {ScriptKind::String, ScriptKind::Number, ScriptKind::Boolean},
         ScriptKind::Nil,
         [this](std::span<const ScriptValue> args) -> ScriptValue {
             const auto gain = std::get<double>(args[1]);
             if (!std::isfinite(gain) || gain < 0 || gain > 1)
                 throw std::invalid_argument("Music gain must be finite and within 0..1");
             stage(MusicStart{resourceName(std::get<std::string>(args[0])), static_cast<float>(gain),
                              std::get<bool>(args[2]) ? MusicRepeat::forever : MusicRepeat::once});
             return {};
         }},
        {"music_stop", {}, ScriptKind::Nil, [this](std::span<const ScriptValue>) -> ScriptValue {
             stage(MusicStop{});
             return {};
         }}};
    try {
        _instance = content.activate(target, std::move(host), _cancellation);
    } catch (...) {
        throw std::runtime_error("Menu music provider activation failed");
    }
}
void MenuMusicPolicy::stage(MusicCommand command) {
    if (!_collecting || _pending)
        throw std::runtime_error("Music commands require an invocation and at most one command");
    _pending = std::move(command);
}
std::optional<MusicCommand> MenuMusicPolicy::invoke(std::string_view operation, std::span<const ScriptValue> args) {
    if (!_active)
        throw std::runtime_error("Menu music provider is inactive");
    _collecting = true;
    _pending.reset();
    try {
        _instance->invoke(operation, args, _cancellation);
        if (_cancellation && _cancellation->load())
            throw std::runtime_error("Menu music cancelled");
        _collecting = false;
        return std::exchange(_pending, std::nullopt);
    } catch (...) {
        cancel();
        throw std::runtime_error("Menu music provider failed");
    }
}
std::optional<MusicCommand> MenuMusicPolicy::request() { return invoke("request"); }
std::optional<MusicCommand> MenuMusicPolicy::setEnabled(bool enabled) {
    const std::array<ScriptValue, 1> args{enabled};
    return invoke("enabled", args);
}
std::optional<MusicCommand> MenuMusicPolicy::update(bool ready, bool finished) {
    const std::array<ScriptValue, 2> args{ready, finished};
    return invoke("update", args);
}
void MenuMusicPolicy::cancel() {
    _active = false;
    _collecting = false;
    _pending.reset();
    if (_instance)
        _instance->cancel();
}
MenuMusic::MenuMusic(const ContentSet &content, const Resources &resources, AudioOutput &output,
                     ScriptCancellation cancellation)
    : _resources(resources), _output(output), _policy(content, std::move(cancellation)) {}
MenuMusic::~MenuMusic() { cancel(); }
void MenuMusic::apply(std::optional<MusicCommand> command) {
    if (!command)
        return;
    if (const auto *start = std::get_if<MusicStart>(&*command)) {
        _output.stopMusic();
        auto bytes = _resources.read(start->resource);
        _output.setMusicGain(start->gain);
        _output.playMusic(std::move(bytes), start->repeat);
        _selection = *start;
    } else {
        _output.stopMusic();
        _selection.reset();
    }
}
void MenuMusic::dispatch(std::string_view operation, bool enabled) {
    if (!_policy.active())
        return;
    try {
        if (operation == "request")
            apply(_policy.request());
        else if (operation == "enabled")
            apply(_policy.setEnabled(enabled));
        else
            apply(_policy.update(true, _output.musicFinished()));
    } catch (...) {
        cancel();
        throw std::runtime_error("Menu music execution failed");
    }
}
void MenuMusic::request() { dispatch("request"); }
void MenuMusic::setEnabled(bool enabled) { dispatch("enabled", enabled); }
void MenuMusic::update() { dispatch("update"); }
void MenuMusic::cancel() {
    if (_closed)
        return;
    _closed = true;
    _policy.cancel();
    _output.stopMusic();
    _selection.reset();
}
} // namespace HackerElite
