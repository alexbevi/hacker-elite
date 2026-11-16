// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class DecypherWindow {
  public:
    // Services/session outlive this view. Destruction hides it; Close or the
    // next visible terminal/wrong-page tick removes the task.
    DecypherWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                   const FontSet &fonts, const Resources &resources, ButtonManager &buttons,
                   GameSession &session, TaskHandle task, std::uint32_t now, bool localized,
                   std::function<std::shared_ptr<DecypherGrid>()> resolveGrid);
    ~DecypherWindow();
    DecypherWindow(const DecypherWindow &) = delete;
    DecypherWindow &operator=(const DecypherWindow &) = delete;
    TaskHandle task() const;
    bool active() const;
    bool animating() const;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now, bool blocked);
    void draw();
    void raise();

  private:
    struct State;
    std::shared_ptr<State> _state;
};
std::int32_t decypherProgressWidth(const DecypherState &state);
} // namespace HackerElite
