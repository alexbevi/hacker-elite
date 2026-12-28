// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include "audio/resource_key.h"
#include "content/content_set.h"
#include "debug/log.h"
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace HackerElite {
MenuMusic::MenuMusic(const ContentSet &content, const Resources &resources, AudioOutput &output,
                     std::shared_ptr<const std::atomic_bool> cancellation)
    : _content(content), _resources(resources), _output(output), _cancellation(std::move(cancellation)) {
    if (_cancellation && _cancellation->load())
        throw std::runtime_error("Menu music cancelled");
}
MenuMusic::~MenuMusic() { cancel(); }
bool MenuMusic::checkActive() {
    if (_closed)
        return false;
    if (_cancellation && _cancellation->load()) {
        cancel();
        throw std::runtime_error("Menu music cancelled");
    }
    return true;
}
void MenuMusic::request() {
    if (checkActive())
        _requested = true;
}
void MenuMusic::setEnabled(bool enabled) {
    if (!checkActive() || _enabled == enabled)
        return;
    _enabled = enabled;
    HE_DEBUG(2, Debug::Component::Sound, "Menu music enabled=%u", static_cast<unsigned>(enabled));
    if (!enabled) {
        _output.stopMusic();
        _selection.reset();
        _playlistState.clear();
    }
}
void MenuMusic::update() {
    if (!checkActive() || !_requested || !_enabled || !_output.musicFinished())
        return;
    try {
        using enum ScriptKind;
        std::optional<MusicStart> next;
        auto policy = _content.activateView("hacker-elite:menu-music", {
            {"start", {String, Number, Boolean}, Nil, [&](auto args) -> ScriptValue {
                if (next) throw std::runtime_error("Expected one menu music selection");
                const auto gain = std::get<double>(args[1]);
                if (!std::isfinite(gain) || gain < 0 || gain > 1)
                    throw std::runtime_error("Invalid menu music gain");
                const auto repeat = std::get<bool>(args[2]) ? MusicRepeat::forever : MusicRepeat::once;
                next = MusicStart{Detail::audioResourceKey(std::get<std::string>(args[0])),
                                  static_cast<float>(gain), repeat};
                return {};
            }},
        });
        const std::array<ScriptValue, 1> input{_playlistState};
        auto state = std::get<std::string>(policy->invoke("handle", input, _cancellation));
        if (!next) throw std::runtime_error("No menu music selected");

        auto bytes = _resources.read(next->resource);
        if (!checkActive()) return;
        _output.playMusic(std::move(bytes), next->repeat, next->gain);
        _playlistState = std::move(state);
        _selection = std::move(next);
        HE_DEBUG(1, Debug::Component::Sound, "Menu music selected resource=%s", _selection->resource.c_str());
    } catch (...) {
        cancel();
        throw std::runtime_error("Menu music execution failed");
    }
}
void MenuMusic::cancel() {
    if (_closed)
        return;
    _closed = true;
    _output.stopMusic();
    _selection.reset();
}
} // namespace HackerElite
