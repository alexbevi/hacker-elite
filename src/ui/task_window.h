// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/task_registry.h"

namespace HackerElite {
class TaskWindow {
public:
    virtual ~TaskWindow() = default;
    virtual TaskHandle task() const = 0;
    virtual bool active() const = 0;
    virtual bool animating() const { return false; }
    virtual void draw() = 0;
    virtual void raise() = 0;
};
} // namespace HackerElite
