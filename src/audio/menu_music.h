// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "resources/resources.h"
#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace HackerElite {
struct MusicStart {
    std::string resource;
    float gain;
    MusicRepeat repeat;
};
// Control-thread owner for menu music. Resources/output outlive this object;
// the caller pumps AudioOutput independently. Failure/cancel stops music only.
// Create a fresh owner for explicit retry.
class MenuMusic {
public:
    MenuMusic(const Resources &resources, AudioOutput &output,
              std::shared_ptr<const std::atomic_bool> cancellation = {});
    ~MenuMusic();
    MenuMusic(const MenuMusic &) = delete;
    MenuMusic &operator=(const MenuMusic &) = delete;
    void request();
    void setEnabled(bool enabled);
    void update();
    void cancel();
    bool active() const { return !_closed; }
    // Last successfully applied selection, cleared by stop/failure/cancel.
    const std::optional<MusicStart> &selection() const { return _selection; }

private:
    bool checkActive();
    const Resources &_resources;
    AudioOutput &_output;
    std::shared_ptr<const std::atomic_bool> _cancellation;
    std::optional<MusicStart> _selection;
    std::size_t _nextTrack = 0;
    bool _requested = false, _enabled = true, _closed = false;
};
} // namespace HackerElite
