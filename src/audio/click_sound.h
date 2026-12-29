// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "audio/sound_command.h"
#include "resources/resources.h"
#include <atomic>
#include <memory>
#include <optional>

namespace HackerElite {
enum class ClickAvailability { Ready, Unavailable };
// Preloads the selected control sample once. Output outlives this owner;
// play performs no resource I/O. Frontend guards feedback after accepted close.
class ClickSound {
public:
    ClickSound(const Resources &resources, AudioOutput &output, PlaySound selection,
               std::shared_ptr<const std::atomic_bool> cancellation = {});
    ClickSound(const ClickSound &) = delete;
    ClickSound &operator=(const ClickSound &) = delete;
    std::optional<EffectVoice> play();
    ClickAvailability availability() const { return _availability; }
    std::string_view resource() const { return _selection.resource; }
    void setGain(float gain) noexcept { _selection.gain = gain; }

private:
    AudioOutput &_output;
    PlaySound _selection;
    ClickAvailability _availability = ClickAvailability::Unavailable;
};
} // namespace HackerElite
