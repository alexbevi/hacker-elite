// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "ui/task_window.h"

namespace HackerElite {
class CanvasTaskWindow final : public ReloadableTaskWindow {
public:
    using Caption = std::function<ScriptValue(std::string_view, std::optional<std::string_view>)>;
    struct Rows {
        std::function<std::optional<std::int64_t>()> count;
        std::function<std::vector<ScriptHostFunction>(const Caption &)> bindings;
    };

    CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                     std::shared_ptr<const ContentSet> accepted, Rows rows, TaskWindowActionHandler routeAction);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void update(std::uint32_t now);
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void draw() override;
    void raise() override;

private:
    struct Page {
        std::string state;
        std::shared_ptr<std::optional<std::string>> action;
        std::unique_ptr<ViewCanvas> canvas;
    };
    const ContentSet &content() const;
    void compose(const ContentSet &content, std::string state, std::uint32_t now);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Rows _rows;
    TaskHandle _task;
    std::string _target;
    std::shared_ptr<const ContentSet> _accepted;
    TaskWindowActionHandler _routeAction;
    Page _page;
};
} // namespace HackerElite
