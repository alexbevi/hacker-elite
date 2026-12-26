// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "game/session_hud_state.h"
#include "ui/scroll_text.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class RevelationTrackerWindow : public TaskWindow {
public:
    RevelationTrackerWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                            MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now,
                            std::string target);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;

private:
    void compose(SDL_Renderer &renderer, MessageBox &messages, std::uint32_t now);
    void publishReport(const std::optional<std::vector<RevelationTrackerSite>> &sites);
    CatalogSelection caption(std::string_view key, const MessageArguments &arguments = {}) const;

    ViewSource _source;
    GameSession &_session;
    ButtonManager &_buttons;
    TaskHandle _task;
    std::string _target;
    std::string _state;
    std::optional<std::uint32_t> _wake;
    std::shared_ptr<std::optional<std::string>> _action = std::make_shared<std::optional<std::string>>();
    std::unique_ptr<ViewCanvas> _canvas;
    std::unique_ptr<ScrollText> _document;
    std::optional<std::vector<RevelationTrackerSite>> _displayed;
};
} // namespace HackerElite
