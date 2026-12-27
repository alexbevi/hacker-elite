// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class ProgressToolWindow : public TaskWindow {
  public:
    // Services and session outlive this view. Destruction hides the controls;
    // only Close or a visible terminal/endpoint tick removes the task.
    ProgressToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
        TaskHandle task, std::uint32_t now, bool localized, std::string target,
        std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
        TaskWindowActionHandler routeAction, std::vector<SoundCommand> *sounds = nullptr);
    ~ProgressToolWindow() override;
    ProgressToolWindow(const ProgressToolWindow &) = delete;
    ProgressToolWindow &operator=(const ProgressToolWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    void update(std::uint32_t now, bool blocked);
    void draw() override;
    void raise() override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
std::int32_t securityDisableProgressWidth(const SecurityDisableWork &work);
} // namespace HackerElite
