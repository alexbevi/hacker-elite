// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "resources/resources.h"
#include <atomic>
#include <memory>
#include <optional>
#include <string>

namespace HackerElite {
struct ClickSelection {
    std::string resource;
    float gain;
};
enum class ClickAvailability { Ready, Unavailable };
// Preloads the native shared-control sample once. Output outlives this owner;
// play performs no resource I/O. Frontend guards feedback after accepted close.
class ClickSound {
public:
    ClickSound(const Resources &resources, AudioOutput &output,
               std::shared_ptr<const std::atomic_bool> cancellation = {});
    ClickSound(const ClickSound &) = delete;
    ClickSound &operator=(const ClickSound &) = delete;
    std::optional<EffectVoice> play();
    ClickAvailability availability() const { return _availability; }
    const ClickSelection &selection() const { return _selection; }

private:
    AudioOutput &_output;
    const ClickSelection _selection{"sounds/mouseclick.wav", 0.25f};
    ClickAvailability _availability = ClickAvailability::Unavailable;
};
} // namespace HackerElite
