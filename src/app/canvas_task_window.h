// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "audio/sound_command.h"
#include "engine/view.h"
#include "game/task_panel_presentation.h"
#include "ui/scroll_text.h"
#include "ui/task_window.h"
#include <variant>

namespace HackerElite {
class TaskControlInput;

class CanvasTaskWindow final : public ReloadableTaskWindow {
public:
    using Caption = std::function<ScriptValue(std::string_view, std::optional<std::string_view>)>;
    struct Rows {
        std::function<std::optional<std::int64_t>()> count;
        std::function<std::vector<ScriptHostFunction>(const Caption &)> bindings;
    };

    enum class ReportPhase { Reveal, Update, Reload };
    struct Document {
        using Arguments = std::function<MessageArguments(int)>;
        using Present = std::function<void(bool known, int count, std::vector<ScriptHostFunction>, const Arguments &)>;
        std::function<bool()> active;
        std::function<void(ReportPhase, const Present &)> observe;
        ScriptLimits limits;
    };
    struct InputFeedback {
        enum class Source { Keep, Text, Value };
        Source source;
        std::string text;
    };
    using InputFeedbacks = std::map<std::string, InputFeedback, std::less<>>;
    class Editor {
    public:
        virtual ~Editor() = default;
        virtual bool taskActive() const noexcept = 0;
        virtual bool running() const = 0;
        virtual bool alternate() const = 0;
        virtual InputFeedbacks feedback(const ContentSet &content, std::string_view prompt,
                                        std::string_view missing) const = 0;
        virtual void attach(CanvasTaskWindow &window) = 0;
        virtual void detach() noexcept = 0;
        virtual void submit(std::uint32_t now) = 0;
    };
    struct Status {
        std::function<bool()> current;
        std::span<const std::string_view> phases;
        std::function<TaskPanelStatus(bool)> caption;
        std::function<void(std::shared_ptr<TaskPanelPresentation>)> attach;
        std::function<bool()> animating;
        std::function<std::pair<float, bool>(const std::optional<TaskPanelSignalStyle> &)> signals;
        std::function<bool()> audioEnabled;
        std::function<void(std::string_view, std::string_view)> command;
        std::vector<SoundCommand> &sounds;
    };
    enum class CommandResult { Applied, Deferred, Unavailable };
    enum class CommandSource { Control, Feedback };
    struct Interactive {
        struct Observation {
            std::string_view event;
            std::function<std::int32_t()> sample;
        };
        TaskWindowService service;
        std::function<bool()> current;
        std::function<void(bool)> visibility;
        std::optional<Observation> observation;
        std::function<CommandResult(CommandSource, const Engine::ViewCommand &)> command;
        std::string_view unavailableEvent;
    };
    struct AnchoredPanel {
        struct Facts {
            std::string_view phase;
            bool selected;
            unsigned speed;
            bool contextVisible;
            bool operator==(const Facts &) const = default;
        };
        TaskWindowService service;
        std::function<bool()> current;
        std::function<bool()> signal;
        std::span<const std::string_view> actions;
        std::function<std::int32_t()> variant;
        std::function<Facts()> facts;
        std::string_view placementView, motionView;
        std::string_view captionOperation, captionArgument;
        std::string_view diagnosticName;
        std::function<void(const ContentSet &, std::string_view)> action;
    };
    using Model = std::variant<Rows, Document, std::shared_ptr<Editor>, Status, Interactive, AnchoredPanel>;

    CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                     std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction);

    ~CanvasTaskWindow() override;
    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool animating() const override;
    const ContentSet &content() const;
    std::string inputText() const;
    std::unique_ptr<InputFieldPublication> prepareInputFeedback(std::string_view outcome,
                                                               const std::function<std::string()> &value);
    TaskInputSlot inputSlot() const override;
    bool inputEvent(const SDL_Event &event, std::uint32_t now) override;
    TaskWindowService updateService() const override;
    void serviceUpdate(std::uint32_t now, bool blocked) override;
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void anchor(SDL_Rect target, std::uint32_t now);
    void draw() override;
    void raise() override;

private:
    class PanelLayout;
    struct Field {
        std::shared_ptr<Button> control;
        std::unique_ptr<LoginInput> input;
        InputFeedbacks feedback;
        int revealRate = 0;
    };
    struct LiveLayout {
        struct CaptionRecipe {
            std::string key;
            MessageArguments example;
        };
        std::shared_ptr<TaskControlInput> input;
        std::map<std::string, CaptionRecipe, std::less<>> captions;
        std::optional<std::size_t> caption;
        std::optional<PlaySound> cue;
        std::optional<TaskPanelSignalStyle> signalStyle;
    };
    struct Page {
        std::string state;
        std::shared_ptr<std::optional<std::string>> action;
        std::unique_ptr<ViewCanvas> canvas;
        std::unique_ptr<ScrollText> document;
        std::optional<Field> field;
        std::optional<LiveLayout> live;
        std::unique_ptr<PanelLayout> panel;
        std::vector<std::shared_ptr<Button>> controls;
    };
    struct Reveal {
        std::string name;
        std::uint32_t started;
    };
    class Observer;
    Editor *editor() const;
    const Status *status() const { return std::get_if<Status>(&_model); }
    void bindStatus(Page &page, std::vector<ScriptHostFunction> &hosts);
    ViewCanvas::Caption prepareStatus(Page &page, const ContentSet &source, const TaskPanelStatus &label);
    void updateStatus(bool blocked);
    const Interactive *interactive() const { return std::get_if<Interactive>(&_model); }
    const AnchoredPanel *anchoredPanel() const { return std::get_if<AnchoredPanel>(&_model); }
    void updateAppearance(Page &page, const ContentSet &source, std::string_view event,
                          std::optional<std::int32_t> sample);
    std::optional<Engine::ViewCommand> respond(std::string_view event);
    void updateInteractive(const Interactive &model, bool blocked);
    bool documentView() const { return std::holds_alternative<Document>(_model); }
    bool publishReport(Page &page, const ContentSet &source, ReportPhase phase, int scroll);
    bool editableView() const { return editor() != nullptr; }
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
    std::shared_ptr<Observer> _observer;
    std::optional<Reveal> _reveal;
    std::optional<std::int32_t> _sample;
    std::optional<Engine::ViewCommand> _pendingCommand;
    const std::uint32_t _started;
    std::uint32_t _now;
};
} // namespace HackerElite
