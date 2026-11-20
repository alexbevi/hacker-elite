// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class IpLookupWindow {
  public:
    // Services/session outlive the view. Destruction hides it; Close removes its task.
    IpLookupWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                   const FontSet &fonts, const Theme &theme, const Resources &resources,
                   ButtonManager &buttons, MessageBox &messages, GameSession &session, TaskHandle task,
                   std::uint32_t now, bool localized,
                   std::function<void(const SessionState &, const std::function<void()> &)> publishWorld);
    ~IpLookupWindow();
    IpLookupWindow(const IpLookupWindow &) = delete;
    IpLookupWindow &operator=(const IpLookupWindow &) = delete;
    TaskHandle task() const;
    bool active() const;
    bool animating() const;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, bool blocked);
    void draw();
    void raise();

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
