// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/task_registry.h"
#include <functional>
#include <memory>

namespace HackerElite {
class Button;
class ContentSet;
enum class TaskWindowAction { Select, Close };
using TaskWindowActionHandler = std::function<bool(const ContentSet &, TaskWindowAction)>;

class TaskWindow {
public:
    virtual ~TaskWindow() = default;
    virtual TaskHandle task() const = 0;
    virtual bool active() const = 0;
    virtual bool animating() const { return false; }
    virtual void draw() = 0;
    virtual void raise() = 0;
};
class ReloadableTaskWindow : public TaskWindow {
public:
    virtual std::string_view layoutView() const = 0;
    virtual bool ownsLayoutControl(const std::shared_ptr<Button> &button) const = 0;
    virtual void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) = 0;
};
} // namespace HackerElite
