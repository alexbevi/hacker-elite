// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class SecurityDisableWindow {
  public:
    // Services and session outlive this view. Destruction hides the controls;
    // only Close or a visible terminal/endpoint tick removes the task.
    SecurityDisableWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
        TaskHandle task, std::uint32_t now, bool localized,
        std::function<void(const SessionState &, const std::function<void()> &)> publishWorld);
    ~SecurityDisableWindow();
    SecurityDisableWindow(const SecurityDisableWindow &) = delete;
    SecurityDisableWindow &operator=(const SecurityDisableWindow &) = delete;
    TaskHandle task() const;
    bool active() const;
    bool animating() const;
    void update(std::uint32_t now, bool blocked);
    void draw();
    void raise();

  private:
    struct State;
    std::shared_ptr<State> _state;
};
std::int32_t securityDisableProgressWidth(const SecurityDisableWork &work);
} // namespace HackerElite
