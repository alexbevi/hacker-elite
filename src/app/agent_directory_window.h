// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class AgentDirectoryWindow : public TaskWindow {
public:
    AgentDirectoryWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now,
                         std::string target);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;

private:
    struct Page {
        std::string state;
        std::shared_ptr<std::optional<std::string>> action;
        std::unique_ptr<ViewCanvas> canvas;
    };
    void compose(std::string state, std::uint32_t now);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    TaskHandle _task;
    std::string _target;
    Page _page;
};
} // namespace HackerElite
