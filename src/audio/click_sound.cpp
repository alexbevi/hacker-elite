// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/click_sound.h"
#include <stdexcept>

namespace HackerElite {
ClickSound::ClickSound(const Resources &resources, AudioOutput &output, PlaySound selection,
                       std::shared_ptr<const std::atomic_bool> cancellation)
    : _output(output), _selection(std::move(selection)) {
    if (cancellation && cancellation->load())
        throw std::runtime_error("Click sound preparation cancelled");
    try {
        _output.loadEffect(_selection.resource, resources.read(_selection.resource));
        _availability = ClickAvailability::Ready;
    } catch (const std::exception &) {
        // Keep the source preload model: unavailable samples need a fresh owner to retry.
    }
}
std::optional<EffectVoice> ClickSound::play() {
    if (_availability != ClickAvailability::Ready)
        return {};
    return _output.playEffect(_selection.resource, _selection.gain);
}
} // namespace HackerElite
