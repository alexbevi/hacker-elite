// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_source.h"
#include "game/task_registry.h"
#include "ui/button_manager.h"

namespace HackerElite {
class HudCpu {
public:
    struct TaskRequest {
        enum class Action { Show, DecreasePriority, IncreasePriority };
        TaskHandle task;
        Action action;
    };
    HudCpu(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons);
    ~HudCpu();
    HudCpu(const HudCpu &) = delete;
    HudCpu &operator=(const HudCpu &) = delete;
    void synchronize(std::span<const TaskRecord> tasks, std::uint32_t now);
    std::optional<TaskRequest> takeTaskRequest();
    bool animating() const;
    void draw();
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
