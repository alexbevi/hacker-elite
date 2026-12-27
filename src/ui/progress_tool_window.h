// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
class ProgressToolWindow : public ReloadableTaskWindow {
  public:
    // Services and session outlive this view. Destruction hides the controls;
    // only Close or a visible terminal/endpoint tick removes the task.
    ProgressToolWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
        TaskHandle task, std::uint32_t now, bool localized, std::string target,
        std::function<void(const SessionState &, const std::function<void()> &)> publishWorld,
        TaskWindowActionHandler routeAction, std::vector<SoundCommand> *sounds = nullptr,
        std::shared_ptr<const ContentSet> accepted = {});
    ~ProgressToolWindow() override;
    ProgressToolWindow(const ProgressToolWindow &) = delete;
    ProgressToolWindow &operator=(const ProgressToolWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void update(std::uint32_t now, bool blocked);
    void draw() override;
    void raise() override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
std::int32_t securityDisableProgressWidth(const SecurityDisableWork &work);
} // namespace HackerElite
