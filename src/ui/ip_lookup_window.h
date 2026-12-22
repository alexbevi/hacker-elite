// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class IpLookupWindow : public TaskWindow {
  public:
    // Services/session outlive the view. Destruction hides it; Close removes its task.
    IpLookupWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                   const FontSet &fonts, const Theme &theme, const Resources &resources,
                   ButtonManager &buttons, MessageBox &messages, GameSession &session, TaskHandle task,
                   std::uint32_t now, bool localized,
                   std::function<void(const SessionState &, const std::function<void()> &)> publishWorld);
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
