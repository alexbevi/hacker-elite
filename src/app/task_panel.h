// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "audio/sound_command.h"
#include "game/task_panel_presentation.h"
#include "ui/task_window.h"

namespace HackerElite {

class GameSession;

class TaskPanel final : public ReloadableTaskWindow {
public:
    struct Driver {
        std::span<const std::string_view> phases;
        std::function<TaskPanelStatus(bool opening)> status;
        std::function<void(std::shared_ptr<TaskPanelPresentation>)> attach;
        std::function<bool()> animating;
        std::function<std::pair<float, bool>(const std::optional<TaskPanelSignalStyle> &)> signals;
        std::function<bool()> audioEnabled;
        std::function<void(std::string_view, std::string_view)> command;
    };

    TaskPanel(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
              GameSession &session, TaskHandle task, std::vector<SoundCommand> &sounds, std::uint32_t now,
              std::string target, std::shared_ptr<const ContentSet> accepted, Driver driver,
              TaskWindowActionHandler routeAction);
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

} // namespace HackerElite
