// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/task_panel.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include "ui/render_state.h"
#include <bitset>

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

struct Actions {
    std::vector<std::string> names;
    std::bitset<256> pending;
};

struct Panel {
    std::shared_ptr<Actions> actions;
    std::unique_ptr<ViewCanvas> canvas;
    std::map<std::string, Phase, std::less<>> phases;
    std::optional<std::size_t> caption;
    std::optional<PlaySound> cue;
    std::optional<TaskPanelSignalStyle> signalStyle;
};

} // namespace

struct TaskPanel::State final : TaskPanelPresentation {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &sounds;
    const std::uint64_t revision;
    std::uint32_t started, now;
    std::string target, viewState;
    std::shared_ptr<const ContentSet> accepted;
    Driver driver;
    TaskWindowActionHandler routeAction;
    Panel panel;

    State(SDL_Renderer &r, const CatalogLoginData &data, ButtonManager &b, MessageBox &m, GameSession &s, TaskHandle task,
          std::vector<SoundCommand> &audio, std::uint32_t tick, std::string name, std::shared_ptr<const ContentSet> source,
          Driver behavior, TaskWindowActionHandler route)
        : renderer(r), shared(data), buttons(b), messages(m), session(s), handle(task), sounds(audio),
          revision(s.revision()), started(tick), now(tick), target(std::move(name)), accepted(std::move(source)),
          driver(std::move(behavior)), routeAction(std::move(route)) {}

    const ContentSet &content() const { return accepted ? *accepted : *shared.content; }

    bool active() const noexcept override {
        return panel.canvas && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.tasks()->contains(handle) &&
               std::ranges::all_of(panel.canvas->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }

    ViewCanvas::Caption prepareLabel(Panel &layout, const ContentSet &source, const TaskPanelStatus &status) {
        const auto entry = layout.phases.find(status.phase);
        if (entry == layout.phases.end()) throw std::runtime_error("Unknown task panel caption phase");
        const auto label = source.viewText(target, shared.locale, entry->second.key, status.arguments);
        return layout.canvas->prepareLiveCaption(*layout.caption, label, RemoteTextStyle::CenteredCaption);
    }

    Panel compose(const ContentSet &source, const TaskPanelStatus &status) {
        using enum ScriptKind;
        using namespace ViewArguments;
        Panel next;
        next.actions = std::make_shared<Actions>();
        next.canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, source), buttons, messages,
            target, started, [this, owner = std::weak_ptr(next.actions)](const auto &button, std::string name) {
                const auto actions = owner.lock();
                const auto index = actions->names.size();
                if (index >= actions->pending.size()) throw std::runtime_error("Too many task panel actions");
                actions->names.push_back(std::move(name));
                const auto current = [this, owner](Button &control) {
                    if (owner.expired() || !active()) return std::shared_ptr<Button>{};
                    auto button = buttons.get(control.id());
                    return button.get() == &control ? button : nullptr;
                };
                button->on(PointerAction::Down, [this, current](Button &control) {
                    if (auto button = current(control)) buttons.press(button);
                });
                button->on(PointerAction::Move, [this, current](Button &control) {
                    if (auto button = current(control)) buttons.hover(button, now);
                });
                button->on(PointerAction::Up, [owner, current, index](Button &control) {
                    if (auto actions = owner.lock(); actions && current(control)) actions->pending.set(index);
                });
            });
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
};

TaskPanel::TaskPanel(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, TaskHandle task, std::vector<SoundCommand> &sounds,
                     std::uint32_t now, std::string target, std::shared_ptr<const ContentSet> accepted, Driver driver,
                     TaskWindowActionHandler routeAction)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, task, sounds, now, std::move(target),
                                     std::move(accepted), std::move(driver), std::move(routeAction))) {
    auto &s = *_state;
    ButtonManager::Replacement replacement(buttons, {});
    s.viewState = s.content().invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256)
        throw std::runtime_error("Invalid task panel view state");
    s.panel = s.compose(s.content(), s.driver.status(true));
    SoundCommand cache = CacheSound{s.panel.cue->resource};
    s.reserveCue();
    s.driver.attach(_state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    sounds.push_back(std::move(cache));
}

TaskHandle TaskPanel::task() const { return _state->handle; }
bool TaskPanel::active() const { return _state->active(); }
bool TaskPanel::animating() const {
    return active() && (_state->panel.canvas->animating(_state->now) || _state->driver.animating());
}
std::string_view TaskPanel::layoutView() const { return _state->target; }
bool TaskPanel::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    if (!button || !active()) return false;
    const auto &controls = _state->panel.canvas->registrations();
    return std::ranges::find(controls, button) != controls.end();
}

void TaskPanel::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_state;
    if (!active() || s.panel.actions->pending.any())
        throw std::runtime_error("Task panel reload is inactive");

    RenderState render(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.panel.canvas->registrations());
    auto next = s.compose(*content, s.driver.status(false));
    next.canvas->update(now, s.panel.canvas->animating(now));
    std::optional<SoundCommand> cache;
    if (next.cue->resource != s.panel.cue->resource) {
        cache = CacheSound{next.cue->resource};
        s.reserveCue();
    }

    s.now = now;
    s.panel = std::move(next);
    s.accepted = std::move(content);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (cache) s.sounds.push_back(std::move(*cache));
}

void TaskPanel::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    if (!active()) return;
    s.now = now;
    s.panel.canvas->update(now);
    const auto &actions = *s.panel.actions;
    const auto requests = std::exchange(s.panel.actions->pending, {});
    if (blocked) return;
    for (std::size_t i = 0; i < actions.names.size(); ++i) {
        if (!requests[i]) continue;
        const std::array<ScriptValue, 3> args{s.viewState, actions.names[i], s.driver.audioEnabled()};
        auto result = handleView(s.content(), s.target, args);
        s.viewState = std::move(result.state);
        if (!result.command) continue;
        const auto &[command, argument] = *result.command;
        if (command == "close") {
            if (!argument.empty()) throw std::runtime_error("Unexpected task panel close argument");
            s.routeAction(s.content(), TaskWindowAction::Close);
        } else {
            s.driver.command(command, argument);
        }
        if (!active()) return;
    }
}

void TaskPanel::draw() {
    if (!active()) return;
    const auto [level, enabled] = _state->driver.signals(_state->panel.signalStyle);
    _state->panel.canvas->signals(level, enabled);
    _state->panel.canvas->draw();
}

void TaskPanel::raise() {
    if (active())
        for (const auto &button : _state->panel.canvas->registrations())
            _state->buttons.bringToFront(button->id());
}

} // namespace HackerElite
