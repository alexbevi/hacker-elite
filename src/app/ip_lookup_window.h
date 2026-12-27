// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "ui/task_window.h"
#include <functional>

namespace HackerElite {
class GameSession;
class MessageBox;
struct SessionState;

class IpLookupWindow : public TaskWindow {
public:
    IpLookupWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                   GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
                   std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
                   TaskWindowActionHandler routeAction);
    ~IpLookupWindow() override;
    IpLookupWindow(const IpLookupWindow &) = delete;
    IpLookupWindow &operator=(const IpLookupWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, bool blocked);
    void draw() override;
    void raise() override;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
