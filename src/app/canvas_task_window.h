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
    class Editor {
    public:
        virtual ~Editor() = default;
        virtual bool taskActive() const noexcept = 0;
        virtual bool running() const = 0;
        virtual bool alternate() const = 0;
        virtual void attach(CanvasTaskWindow &window) = 0;
        virtual void detach() noexcept = 0;
        virtual void submit(std::uint32_t now) = 0;
    };
    using Model = std::variant<Rows, Document, std::shared_ptr<Editor>>;
    enum class InputCaption { Prompt, Missing, Result };

    CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                     std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction);

    ~CanvasTaskWindow() override;
    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool documentView() const { return std::holds_alternative<Document>(_model); }
    bool rowsView() const { return std::holds_alternative<Rows>(_model); }
    bool editableView() const { return editor() != nullptr; }
    bool animating() const override;
    const ContentSet &content() const;
    std::string inputText() const;
    std::unique_ptr<InputFieldPublication> prepareInputCaption(InputCaption caption, std::string text = {});
    TaskInputSlot inputSlot() const override;
    bool inputEvent(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now, bool blocked = false);
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void draw() override;
    void raise() override;

private:
    struct Field {
        std::shared_ptr<Button> control;
        std::unique_ptr<LoginInput> input;
        std::string prompt, missing;
        int revealRate = 0;
    };
    struct Page {
        std::string state;
        std::shared_ptr<std::optional<std::string>> action;
        std::unique_ptr<ViewCanvas> canvas;
        std::unique_ptr<ScrollText> document;
        std::optional<Field> field;
        std::vector<std::shared_ptr<Button>> controls;
    };
    Editor *editor() const;
    void dispatchInput(const std::string &action, bool blocked);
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
    std::uint32_t _now;
};
} // namespace HackerElite
