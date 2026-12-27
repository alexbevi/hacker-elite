// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class SecurityBypassWindow : public TaskWindow {
public:
    enum class Request { Select, Pause, Close };
    SecurityBypassWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, TaskHandle task,
                         std::uint32_t now, std::string target);
    TaskHandle task() const override { return _task; }
    bool active() const override;
    std::optional<Request> takeRequest();
    void anchor(SDL_Rect device, std::uint32_t now);
    void update(std::uint32_t now, bool analysisVisible);
    void raise() override;
    void draw() override;

private:
    void position(SDL_Point origin);

    ButtonManager &_buttons;
    GameSession &_session;
    TaskHandle _task;
    std::shared_ptr<std::optional<Request>> _request = std::make_shared<std::optional<Request>>();
    ViewCanvas _canvas;
    std::vector<SDL_Rect> _offsets;
    SDL_Point _origin{}, _from{}, _to{};
    std::uint32_t _started = 0;
    bool _moving = false, _visible = true;
};
} // namespace HackerElite
