// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/remote_text.h"

namespace HackerElite {
class PasswordBreakerWindow : public ReloadableTaskWindow {
  public:
    // Shared services, session and pending audio outlive the view. Destruction
    // hides its controls; only Close removes the task.
    PasswordBreakerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                          const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
                          GameSession &session, TaskHandle task, std::vector<SoundCommand> &pendingAudio,
                          bool localized, std::string target, TaskWindowActionHandler routeAction,
                          std::shared_ptr<const ContentSet> accepted = {});
    ~PasswordBreakerWindow() override;
    PasswordBreakerWindow(const PasswordBreakerWindow &) = delete;
    PasswordBreakerWindow &operator=(const PasswordBreakerWindow &) = delete;
    TaskHandle task() const override;
    TaskWindowService updateService() const override { return {"password-breaker"}; }
    void serviceUpdate(std::uint32_t now, bool inputBlocked) override;
    void draw() override;
    void raise() override;
    bool active() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
