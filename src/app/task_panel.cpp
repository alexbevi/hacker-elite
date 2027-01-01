// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/task_panel.h"
#include "app/task_input_preparation.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include "ui/render_state.h"

namespace HackerElite {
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
    const auto place = [&](std::string_view mode, std::string_view selection, const ScriptValue &x,
                           const ScriptValue &y, bool raise) {
        if (mode != "running" && mode != "paused") throw std::runtime_error("Unknown pointer follow mode");
        if (selection != "selected" && selection != "unselected")
            throw std::runtime_error("Unknown pointer follow selection");
        auto &profile = mode == "running" ? follow.running : follow.paused;
        auto &placement = selection == "selected" ? profile.selected : profile.unselected;
        if (placement) throw std::runtime_error("Duplicate pointer follow mode and selection");
        placement = PointerFollow::Placement{{number(x, -1024, 1024), number(y, -768, 768)}, raise};
    };
    const auto result = content.invokeView(target, "compose", {}, {
        {"follow", {String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            place(string(args[0]), "selected", args[1], args[2], true);
            return {};
        }},
        {"follow_when", {String, String, Integer, Integer, Boolean}, Nil, [&](auto args) -> ScriptValue {
            place(string(args[0]), string(args[1]), args[2], args[3], std::get<bool>(args[4]));
            return {};
        }},
    });
    if (result != "pointer-follow") throw std::runtime_error("Invalid pointer follow composition");
    return follow;
}

TaskPanel::Surface::Surface(SDL_Renderer &r, ButtonManager &b, GameSession &s, TaskHandle task,
                            const CatalogLoginData &shared, std::shared_ptr<const ContentSet> accepted,
                            std::uint32_t tick, std::string name, TaskWindowActionHandler routeAction,
                            FrameServiceCheck supportsFrameService)
    : renderer(r), buttons(b), session(s), handle(task), now(tick), target(std::move(name)),
      _shared(shared), _accepted(std::move(accepted)), _revision(s.revision()),
      _routeAction(std::move(routeAction)), _supportsFrameService(std::move(supportsFrameService)) {
    if (!_routeAction || !_supportsFrameService)
        throw std::invalid_argument("Task panel needs window actions and a frame service check");
    bindCommand("close", [this] {
        if (!_routeAction(content(), TaskWindowAction::Close)) return CommandResult::Continue;
        retire();
        return CommandResult::Retired;
    });
    bindCommand("select", [this] {
        return _routeAction(content(), TaskWindowAction::Select) ? CommandResult::Selected : CommandResult::Continue;
    });
}

void TaskPanel::Surface::bindCommand(std::string name, Command command) {
    if (name.empty() || !command || !_commands.emplace(std::move(name), std::move(command)).second)
        throw std::logic_error("Invalid task panel command binding");
}

TaskPanel::Surface::CommandResult TaskPanel::Surface::dispatchInput(bool blocked) {
    auto input = CommandResult::Continue;
    for (const auto &command : presentation.view->takeInput(blocked)) {
        const auto result = _commands.at(command)();
        if (result == CommandResult::Retired) return result;
        if (result == CommandResult::Selected) input = result;
    }
    return input;
}

TaskPanel::Surface::Services TaskPanel::Surface::prepareServices(const ContentSet &source, std::string_view kind) const {
    using enum ScriptKind;
    Services selected;
    const auto policy = source.activateView("hacker-elite:progress-panel-services", {
        {"services", {String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto &frame = ViewArguments::string(args[0]);
            const auto &preparation = ViewArguments::string(args[1]);
            if (!selected.frame.empty() || frame.empty() || !_supportsFrameService(frame))
                throw std::runtime_error("Invalid progress panel frame service");
            const auto &phases = TaskInputPreparation::phases;
            if (!preparation.empty() && std::ranges::find(phases, preparation) == phases.end())
                throw std::runtime_error("Invalid progress panel input preparation phase");
            selected = {frame, preparation};
            return {};
        }},
    });
    const std::array<ScriptValue, 1> facts{std::string(kind)};
    if (!std::holds_alternative<std::monostate>(policy->invoke("select", facts)) || selected.frame.empty())
        throw std::runtime_error("Incomplete progress panel service assignment");
    return selected;
}

TaskPanel::Surface::Presentation TaskPanel::Surface::preparePanel(const ContentSet &source, std::uint32_t tick,
                                                                  std::string_view kind, Layout layout) {
    auto selectedProgram = selectProgressPanelProgram(source, kind);
    auto services = prepareServices(source, kind);
    auto view = std::make_unique<TaskProgressView>(renderer, ViewSource(_shared, source), buttons, target);
    view->compose(std::to_string(handle.instance), selectedProgram, {
        .supportsCommand = [this](std::string_view command) { return _commands.contains(command); },
        .activeTime = [weak = weak_from_this()]() -> std::optional<std::uint32_t> {
            if (const auto self = weak.lock(); self && self->current()) return self->now;
            return {};
        },
    });
    if (presentation.view) view->restorePresentation(*presentation.view, tick, layout.keepPosition);
    auto policy = std::make_unique<TaskProgressPolicy>(source, selectedProgram, kind, layout.capabilities);
    return {std::move(selectedProgram), std::move(view), std::move(policy), std::move(services), layout.diagnostic};
}

TaskPanel::Surface::PreparedProgress TaskPanel::Surface::prepareProgress(std::span<const ScriptValue> arguments) {
    PreparedProgress update{presentation.policy->prepare(arguments), {}};
    if (!update.effects.caption.empty())
        update.caption = std::make_shared<std::unique_ptr<TaskProgressView::Caption>>(
            presentation.view->prepareCaption(update.effects.caption, now));
    return update;
}

void TaskPanel::Surface::publishProgress(PreparedProgress &update) noexcept {
    if (update.effects.width) presentation.view->controls()[TaskProgressView::Progress]->bounds.w = *update.effects.width;
    if (update.caption) presentation.view->acceptCaption(std::move(*update.caption));
}

const ContentSet &TaskPanel::Surface::content() const { return _accepted ? *_accepted : *_shared.content; }

std::span<const std::shared_ptr<Button>> TaskPanel::Surface::controls() const {
    if (presentation.view) return presentation.view->controls();
    return {};
}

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

TaskPanel::TaskPanel(std::shared_ptr<Surface> surface) : _surface(std::move(surface)) {
    auto &s = *_surface;
    ButtonManager::Replacement replacement(s.buttons, {});
    s.compose(s.content(), s.now, true);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

TaskPanel::~TaskPanel() { _surface->retire(); }
TaskHandle TaskPanel::task() const { return _surface->handle; }
bool TaskPanel::active() const { return _surface->current(); }
bool TaskPanel::animating() const { return active() && (_surface->moving() || _surface->presentation.view->revealing()); }
std::string_view TaskPanel::layoutView() const { return _surface->target; }
bool TaskPanel::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto controls = _surface->controls();
    return button && active() && std::ranges::find(controls, button) != controls.end();
}

void TaskPanel::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    auto &s = *_surface;
    if (!active() || !s.reloadReady() || s.presentation.view->hasPendingInput())
        throw std::runtime_error("Task panel reload is inactive");

    RenderState render(s.renderer);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.controls());
    s.compose(*content, now, false);
    s.now = now;
    s._accepted = std::move(content);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

std::string_view TaskPanel::inputPreparationPhase() const {
    return _surface->presentation.services.preparation;
}

void TaskPanel::prepareInput(std::uint32_t now) noexcept { _surface->now = now; }

TaskWindowService TaskPanel::updateService() const {
    const auto &presentation = _surface->presentation;
    return {presentation.services.frame, presentation.diagnostic};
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
    if (active()) _surface->presentation.view->draw();
}

void TaskPanel::raise() { _surface->raiseControls(); }

} // namespace HackerElite
