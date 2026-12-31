// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "ui/scroll_text.h"
#include "ui/task_window.h"
#include <variant>

namespace HackerElite {
class CanvasTaskWindow final : public ReloadableTaskWindow {
public:
    using Caption = std::function<ScriptValue(std::string_view, std::optional<std::string_view>)>;
    struct Rows {
        std::function<std::optional<std::int64_t>()> count;
        std::function<std::vector<ScriptHostFunction>(const Caption &)> bindings;
    };

    enum class ReportPhase { Reveal, Update, Reload };
    struct Document {
        std::function<bool()> active;
        std::function<std::optional<std::string>(const ContentSet &, std::string_view target, const std::string &state,
            ScrollText &, int scroll, ReportPhase)> report;
    };
    using Model = std::variant<Rows, Document>;

    CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                     std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool documentView() const { return std::holds_alternative<Document>(_model); }
    void event(const SDL_Event &event);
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
        std::unique_ptr<ScrollText> document;
        std::vector<std::shared_ptr<Button>> controls;
    };
    const ContentSet &content() const;
    void compose(const ContentSet &content, std::string state, std::uint32_t now);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Model _model;
    TaskHandle _task;
    std::string _target;
    std::shared_ptr<const ContentSet> _accepted;
    TaskWindowActionHandler _routeAction;
    Page _page;
    std::optional<std::uint32_t> _wake;
};
} // namespace HackerElite
