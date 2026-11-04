// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "content/content_set.h"
#include "resources/resources.h"

namespace HackerElite {
struct ClickSelection {
    std::string resource;
    float gain;
};
enum class ClickAvailability { Silent, Ready, Unavailable };
// Resolves the selected transient configuration once, then preloads its sample.
// Output outlives this owner; no resource I/O or VM execution occurs during play.
class ClickSound {
public:
    ClickSound(const ContentSet &content, const Resources &resources, AudioOutput &output,
               ScriptCancellation cancellation = {});
    ClickSound(const ClickSound &) = delete;
    ClickSound &operator=(const ClickSound &) = delete;
    std::optional<EffectVoice> play();
    ClickAvailability availability() const { return _availability; }
    const std::optional<ClickSelection> &selection() const { return _selection; }
    const std::string &provider() const { return _provider; }

private:
    AudioOutput &_output;
    std::string _provider;
    std::optional<ClickSelection> _selection;
    ClickAvailability _availability = ClickAvailability::Silent;
};
} // namespace HackerElite
