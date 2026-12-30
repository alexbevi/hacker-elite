// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"

#include <cstdint>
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
    virtual std::optional<int> presentationWakeDelay(std::uint32_t) const { return {}; }
    virtual bool takeRedrawRequest() { return false; }
    virtual std::vector<SoundCommand> takeSoundCommands() { return {}; }
};

class OnDemandPanePresentation : public PanePresentation {
public:
    virtual std::optional<int> nextWakeDelay() const = 0;
    std::optional<int> presentationWakeDelay(std::uint32_t) const final { return nextWakeDelay(); }
    bool takeRedrawRequest() override = 0;
};
} // namespace HackerElite
