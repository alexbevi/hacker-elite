// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/remote_text.h"
#include "ui/button_manager.h"

namespace HackerElite {
class TraceTrackerWindow : public TaskWindow {
  public:
    // Shared services, session and pending audio outlive this view. Destruction
    // hides the interface; Close removes the task. Prediction/mute stay in the task.
    TraceTrackerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                       const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
                       TaskHandle task, std::vector<SoundCommand> &audio, std::uint32_t now, bool localized,
                       TaskClock clock = {}, std::string target = "hacker-elite:trace-tracker-window");
    ~TraceTrackerWindow() override;
    TraceTrackerWindow(const TraceTrackerWindow &) = delete;
    TraceTrackerWindow &operator=(const TraceTrackerWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    void update(std::uint32_t now, bool inputBlocked);
    void draw() override;
    void raise() override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
