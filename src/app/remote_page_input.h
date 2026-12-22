// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/pane_presentation.h"

#include <cstdint>

union SDL_Event;

namespace HackerElite {
class RemotePageInput : public PanePresentation {
public:
    virtual bool event(const SDL_Event &event, std::uint32_t now) = 0;
};
} // namespace HackerElite
