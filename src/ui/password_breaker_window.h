// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/remote_text.h"

namespace HackerElite {
class PasswordBreakerWindow {
  public:
    // Shared services, session and pending audio outlive the view. Destruction
    // hides its controls; only Close removes the task.
    PasswordBreakerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                          const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
                          GameSession &session, TaskHandle task, std::vector<SoundCommand> &pendingAudio,
                          bool localized);
    ~PasswordBreakerWindow();
    PasswordBreakerWindow(const PasswordBreakerWindow &) = delete;
    PasswordBreakerWindow &operator=(const PasswordBreakerWindow &) = delete;
    TaskHandle task() const;
    void update(bool inputBlocked);
    void draw();
    void raise();
    bool active() const;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
