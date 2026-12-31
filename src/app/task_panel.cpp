// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/task_panel.h"
#include "app/task_input_preparation.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include "ui/render_state.h"

namespace HackerElite {
namespace {

struct Commit final : TaskPanelCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};

struct Phase {
    std::string key;
    MessageArguments example;
};

struct Panel {
    std::shared_ptr<TaskControlInput> input;
    std::unique_ptr<ViewCanvas> canvas;
    std::map<std::string, Phase, std::less<>> phases;
    std::optional<std::size_t> caption;
    std::optional<PlaySound> cue;
    std::optional<TaskPanelSignalStyle> signalStyle;
};

} // namespace

TaskControlInput::TaskControlInput(ButtonManager &buttons, ActiveTime activeTime)
    : _buttons(buttons), _activeTime(std::move(activeTime)) {}

ViewCanvas::Bind TaskControlInput::binding() {
    return [owner = shared_from_this()](const auto &button, std::string name) {
        const auto index = owner->_actions.size();
        if (index >= owner->_pending.size()) throw std::runtime_error("Too many task panel actions");
        owner->_actions.push_back({button, std::move(name)});
        ViewCanvas::bindPointerEvents(button, [weak = std::weak_ptr(owner), index](PointerAction event, const auto &control) {
            const auto input = weak.lock();
            if (!input || !control->visible || !input->_buttons.contains(control)) return;
            const auto now = input->_activeTime();
            if (!now) return;
            switch (event) {
            case PointerAction::Move: input->_buttons.hover(control, *now); break;
            case PointerAction::Down: input->_buttons.press(control); break;
            case PointerAction::Up: input->_pending.set(index); break;
            }
        });
    };
}

TaskControlInput::Releases TaskControlInput::take(bool blocked) {
    const auto releases = std::exchange(_pending, {});
    return blocked ? Releases{} : releases;
}

std::size_t TaskControlInput::indexOf(const std::shared_ptr<Button> &control) const {
    const auto entry = std::ranges::find_if(_actions, [&](const Entry &item) { return item.control.lock() == control; });
    return static_cast<std::size_t>(entry - _actions.begin());
}

const std::string *TaskControlInput::action(const Releases &releases, std::size_t index) const {
    if (index >= _actions.size() || !releases[index]) return nullptr;
    const auto &entry = _actions[index];
    const auto control = entry.control.lock();
    return control && control->visible && _buttons.contains(control) ? &entry.name : nullptr;
}

PointerFollow composePointerFollow(const ContentSet &content, std::string_view target) {
    using namespace ViewArguments;
    using enum ScriptKind;
    PointerFollow follow;
    const auto result = content.invokeView(target, "compose", {}, {
        {"follow", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto &mode = string(args[0]);
            if (mode != "running" && mode != "paused") throw std::runtime_error("Unknown pointer follow mode");
            auto &offset = mode == "running" ? follow.running : follow.paused;
            if (offset) throw std::runtime_error("Duplicate pointer follow mode");
            offset = SDL_Point{number(args[1], -1024, 1024), number(args[2], -768, 768)};
            return {};
        }},
    });
    if (result != "pointer-follow") throw std::runtime_error("Invalid pointer follow composition");
    return follow;
}

struct TaskPanel::State final : Surface, TaskPanelPresentation, std::enable_shared_from_this<State> {
    const CatalogLoginData &shared;
    MessageBox &messages;
    std::vector<SoundCommand> &sounds;
    const std::uint32_t started;
    std::string viewState;
    Driver driver;
    TaskWindowActionHandler routeAction;
    Panel panel;

    State(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, MessageBox &m, GameSession &s, TaskHandle task,
          std::vector<SoundCommand> &audio, std::uint32_t tick, std::string name, std::shared_ptr<const ContentSet> source,
          Driver behavior, TaskWindowActionHandler route)
        : Surface(r, b, s, task, *data.content, std::move(source), tick, std::move(name), Service::Caption),
          shared(data), messages(m), sounds(audio), started(tick),
          driver(std::move(behavior)), routeAction(std::move(route)) {}

    std::span<const std::shared_ptr<Button>> controls() const override {
        if (!panel.canvas) return {};
        return panel.canvas->registrations();
    }

    bool active() const noexcept override { return current(); }
    bool animating() const override { return panel.canvas->animating(now) || driver.animating(); }
    bool pending() const override { return panel.input->pending(); }

    ViewCanvas::Caption prepareLabel(Panel &layout, const ContentSet &source, const TaskPanelStatus &status) {
        const auto entry = layout.phases.find(status.phase);
        if (entry == layout.phases.end()) throw std::runtime_error("Unknown task panel caption phase");
        const auto label = source.viewText(target, shared.locale, entry->second.key, status.arguments);
        return layout.canvas->prepareLiveCaption(*layout.caption, label, RemoteTextStyle::CenteredCaption);
    }

    Panel composeLayout(const ContentSet &source, const TaskPanelStatus &status) {
        using enum ScriptKind;
        using namespace ViewArguments;
        Panel next;
        next.input = std::make_shared<TaskControlInput>(buttons, [weak = weak_from_this()]() -> std::optional<std::uint32_t> {
            if (auto owner = weak.lock(); owner && owner->active()) return owner->now;
            return {};
        });
        next.canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, source), buttons, messages,
            target, started, next.input->binding());
        auto hosts = next.canvas->bindings();
        hosts.push_back({"live_caption", {Integer}, Nil, [&](auto args) -> ScriptValue {
            if (next.caption) throw std::runtime_error("Duplicate task panel caption");
            next.caption = next.canvas->bindCenteredCaption(number(args[0], 0, 255));
            return {};
        }});
        hosts.push_back({"caption_phase", {String, String, String, String}, Nil, [&](auto args) -> ScriptValue {
            Phase phase{string(args[1]), {}};
            for (const auto &arg : args.subspan(2)) {
                const auto &name = string(arg);
                if (name.empty()) continue;
                if (!scriptIdentifier(name) || !phase.example.emplace(name, std::int64_t(0)).second)
                    throw std::runtime_error("Invalid task caption argument");
            }
            if (!next.phases.emplace(string(args[0]), std::move(phase)).second)
                throw std::runtime_error("Duplicate task caption phase");
            return {};
        }});
        hosts.push_back({"signal_style", {Integer, Number, Number}, Nil, [&](auto args) -> ScriptValue {
            if (next.signalStyle) throw std::runtime_error("Duplicate task panel signal style");
            const auto channel = [](const ScriptValue &arg) {
                const auto value = std::get<double>(arg);
                if (!(value >= 0 && value <= 1)) throw std::runtime_error("Task panel signal level is out of range");
                return static_cast<float>(value);
            };
            next.signalStyle = TaskPanelSignalStyle{number(args[0], 1, INT32_MAX), channel(args[1]), channel(args[2])};
            return {};
        }});
        hosts.push_back(ViewAudio::cue("cue", next.cue));
        const std::array<ScriptValue, 2> args{viewState, std::to_string(handle.instance)};
        if (source.invokeView(target, "compose", args, std::move(hosts)) != "window" || !next.caption || !next.cue)
            throw std::runtime_error("Incomplete task panel layout");
        for (const auto phase : driver.phases)
            if (!next.phases.contains(phase)) throw std::runtime_error("Required task panel caption phase is missing");
        for (const auto &[phase, spec] : next.phases)
            (void)prepareLabel(next, source, {phase, spec.example});
        next.canvas->publishCaption(prepareLabel(next, source, status));
        return next;
    }

    void reserveCue() {
        if (sounds.size() == maxPendingSoundCommands) throw std::runtime_error("Task panel sound queue is full");
        sounds.reserve(sounds.size() + 1);
    }

    std::unique_ptr<TaskPanelCommit> prepare(const TaskPanelStatus &status, bool cue) override {
        if (!active()) throw std::runtime_error("Task panel is no longer current");
        auto label = prepareLabel(panel, content(), status);
        std::optional<SoundCommand> sound;
        if (cue) {
            sound = *panel.cue;
            reserveCue();
        }
        return std::make_unique<Commit>([this, label = std::move(label), sound = std::move(sound)]() mutable {
            panel.canvas->publishCaption(std::move(label));
            if (sound) sounds.push_back(std::move(*sound));
        });
    }

    void compose(const ContentSet &source, std::uint32_t tick, bool opening) override {
        if (opening) {
            viewState = source.invokeView(target, "open", {}, {});
            if (viewState.empty() || viewState.size() > 256)
                throw std::runtime_error("Invalid task panel view state");
        }
        auto next = composeLayout(source, driver.status(opening));
        if (!opening) next.canvas->update(tick, panel.canvas->animating(tick));
        std::optional<SoundCommand> cache;
        if (opening || next.cue->resource != panel.cue->resource) {
            cache = CacheSound{next.cue->resource};
            reserveCue();
        }
        panel = std::move(next);
        if (opening) driver.attach(shared_from_this());
        if (cache) sounds.push_back(std::move(*cache));
    }

    void update(bool blocked) override {
        panel.canvas->update(now);
        const auto input = panel.input;
        const auto releases = input->take(blocked);
        if (releases.none()) return;
        for (std::size_t i = 0; i < input->size(); ++i) {
            const auto *action = input->action(releases, i);
            if (!action) continue;
            const std::array<ScriptValue, 3> args{viewState, *action, driver.audioEnabled()};
            auto result = handleView(content(), target, args);
            viewState = std::move(result.state);
            if (!result.command) continue;
            const auto &[command, argument] = *result.command;
            if (command == "close") {
                if (!argument.empty()) throw std::runtime_error("Unexpected task panel close argument");
                routeAction(content(), TaskWindowAction::Close);
            } else {
                driver.command(command, argument);
            }
            if (!active()) return;
        }
    }

    void draw() override {
        const auto [level, enabled] = driver.signals(panel.signalStyle);
        panel.canvas->signals(level, enabled);
        panel.canvas->draw();
    }
};

TaskPanel::Surface::Surface(SDL_Renderer &r, ButtonManager &b, GameSession &s, TaskHandle task,
                            const ContentSet &base, std::shared_ptr<const ContentSet> accepted,
                            std::uint32_t tick, std::string name, Service service)
    : renderer(r), buttons(b), session(s), handle(task), now(tick), target(std::move(name)),
      _base(base), _accepted(std::move(accepted)), _revision(s.revision()), _service(service) {}

const ContentSet &TaskPanel::Surface::content() const { return _accepted ? *_accepted : _base; }
bool TaskPanel::Surface::current() const noexcept {
    return !_retired && session.revision() == _revision && session.tasks() && session.tasks()->active() &&
           session.tasks()->contains(handle) && !controls().empty() &&
           std::ranges::all_of(controls(), [&](const auto &button) { return buttons.contains(button); });
}

void TaskPanel::Surface::raiseControls() {
    if (current())
        for (const auto &button : controls())
            buttons.bringToFront(button->id());
}

void TaskPanel::Surface::retire() noexcept {
    if (std::exchange(_retired, true)) return;
    for (const auto &button : controls()) buttons.remove(button);
}

void TaskPanel::Surface::retireFailedTask() noexcept {
    retire();
    if (auto *tasks = session.tasks(); tasks && tasks->contains(handle)) {
        try {
            if (tasks->active())
                tasks->remove(handle, TaskRetirement::Failed);
            else
                tasks->cancel();
        } catch (...) {
            tasks->cancel();
        }
    }
}

TaskPanel::TaskPanel(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, TaskHandle task, std::vector<SoundCommand> &sounds,
                     std::uint32_t now, std::string target, std::shared_ptr<const ContentSet> accepted, Driver driver,
                     TaskWindowActionHandler routeAction)
    : TaskPanel(std::make_shared<State>(renderer, shared, buttons, messages, session, task, sounds, now, std::move(target),
                                       std::move(accepted), std::move(driver), std::move(routeAction))) {}

TaskPanel::TaskPanel(std::shared_ptr<Surface> surface) : _surface(std::move(surface)) {
    auto &s = *_surface;
    ButtonManager::Replacement replacement(s.buttons, {});
    s.compose(s.content(), s.now, true);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

TaskPanel::~TaskPanel() { _surface->retire(); }
TaskHandle TaskPanel::task() const { return _surface->handle; }
bool TaskPanel::active() const { return _surface->current(); }
bool TaskPanel::animating() const { return active() && _surface->animating(); }
std::string_view TaskPanel::layoutView() const { return _surface->target; }
bool TaskPanel::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto controls = _surface->controls();
    return button && active() && std::ranges::find(controls, button) != controls.end();
}

void TaskPanel::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_surface;
    if (!active() || s.pending()) throw std::runtime_error("Task panel reload is inactive");

    RenderState render(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.controls());
    s.compose(*content, now, false);
    s.now = now;
    s._accepted = std::move(content);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

std::string_view TaskPanel::inputPreparationPhase() const {
    if (_surface->_service == Service::Decypher) return TaskInputPreparation::decypherPanels;
    return {};
}

void TaskPanel::prepareInput(std::uint32_t now) noexcept { _surface->now = now; }

TaskWindowService TaskPanel::updateService() const {
    switch (_surface->_service) {
    case Service::Caption: return {"task-panel"};
    case Service::Progress: return {"progress-tools", "security-disable"};
    case Service::Decypher: return {"decypher"};
    }
    return {};
}

void TaskPanel::update(std::uint32_t now, bool blocked) {
    if (!active()) {
        _surface->retire();
        return;
    }
    _surface->now = now;
    _surface->update(blocked);
}

void TaskPanel::draw() {
    if (active()) _surface->draw();
}

void TaskPanel::raise() { _surface->raiseControls(); }

} // namespace HackerElite
