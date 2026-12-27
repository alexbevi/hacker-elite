// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class DecypherWindow : public ReloadableTaskWindow {
  public:
    // Services/session outlive this view. Destruction hides it; Close or the
    // next visible terminal/wrong-page tick removes the task.
    DecypherWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                   const FontSet &fonts, const Resources &resources, ButtonManager &buttons,
                   GameSession &session, TaskHandle task, std::uint32_t now, bool localized, std::string target,
                   std::function<std::shared_ptr<DecypherGrid>()> resolveGrid, TaskWindowActionHandler routeAction,
                   std::shared_ptr<const ContentSet> accepted = {});
    ~DecypherWindow() override;
    DecypherWindow(const DecypherWindow &) = delete;
    DecypherWindow &operator=(const DecypherWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now, bool blocked);
    void draw() override;
    void raise() override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
std::int32_t decypherProgressWidth(const DecypherState &state);
} // namespace HackerElite
