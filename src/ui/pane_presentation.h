// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"

#include <memory>
#include <optional>
#include <vector>

namespace HackerElite {
class Button;

class PanePresentation {
public:
    virtual ~PanePresentation() = default;
    virtual void draw() = 0;
    virtual std::vector<std::shared_ptr<Button>> registrations() const = 0;
    virtual bool animating() const { return false; }
    virtual std::vector<SoundCommand> takeSoundCommands() { return {}; }
};

class OnDemandPanePresentation : public PanePresentation {
public:
    virtual std::optional<int> nextWakeDelay() const = 0;
    virtual bool takeRedrawRequest() = 0;
};
} // namespace HackerElite
