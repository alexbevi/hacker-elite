// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "game/session_hud_state.h"
#include "ui/scroll_text.h"
#include "ui/task_window.h"
#include <functional>

namespace HackerElite {
class GameSession;

class RevelationTrackerWindow : public ReloadableTaskWindow {
public:
    enum class Action { Select, Close };
    using RouteAction = std::function<void(const ContentSet &, Action)>;

    RevelationTrackerWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                            MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now,
                            std::string target, std::shared_ptr<const ContentSet> accepted, RouteAction routeAction);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void draw() override;
    void raise() override;

private:
    struct Page {
        std::shared_ptr<std::optional<std::string>> action;
        std::unique_ptr<ViewCanvas> canvas;
        std::unique_ptr<ScrollText> document;
        std::vector<std::shared_ptr<Button>> controls;
    };
    const ContentSet &content() const;
    void compose(const ContentSet &source, std::uint32_t now);
    std::string publishReport(const ContentSet &source, ScrollText &document,
                              const std::optional<std::vector<RevelationTrackerSite>> &sites, int scroll) const;

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    GameSession &_session;
    ButtonManager &_buttons;
    MessageBox &_messages;
    TaskHandle _task;
    std::string _target;
    std::string _state;
    std::optional<std::uint32_t> _wake;
    std::shared_ptr<const ContentSet> _accepted;
    RouteAction _routeAction;
    Page _page;
    std::optional<std::vector<RevelationTrackerSite>> _displayed;
};
} // namespace HackerElite
