// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/menu_music.h"
#include "debug/log.h"
#include <array>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array tracks{"music/bluevalley.uni", "music/serenity.uni", "music/mystique.uni",
                             "music/a94final.uni", "music/symphonic.uni", "music/myst2.uni"};
constexpr float gain = 85.0f / 128;
} // namespace
MenuMusic::MenuMusic(const Resources &resources, AudioOutput &output,
                     std::shared_ptr<const std::atomic_bool> cancellation)
    : _resources(resources), _output(output), _cancellation(std::move(cancellation)) {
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
        _nextTrack = 0;
    }
}
void MenuMusic::update() {
    if (!checkActive() || !_requested || !_enabled || !_output.musicFinished())
        return;
    try {
        MusicStart next{tracks[_nextTrack], gain, MusicRepeat::forever};
        _nextTrack = (_nextTrack + 1) % tracks.size();
        _output.stopMusic();
        auto bytes = _resources.read(next.resource);
        _output.playMusic(std::move(bytes), next.repeat, next.gain);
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
