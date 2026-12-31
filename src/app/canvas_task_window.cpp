// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/canvas_task_window.h"
#include "app/view_arguments.h"
#include "engine/view.h"
#include <iterator>
#include <utility>

namespace HackerElite {

CanvasTaskWindow::CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                                   std::shared_ptr<const ContentSet> accepted, Rows rows, TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _rows(std::move(rows)), _task(task),
      _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)) {
    compose(content(), content().invokeView(_target, "open", {}, {}), now);
}

const ContentSet &CanvasTaskWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool CanvasTaskWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_page.canvas->registrations(), button) !=
                                    _page.canvas->registrations().end();
}

void CanvasTaskWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    compose(*source, _page.state, now);
    _accepted = std::move(source);
}

bool CanvasTaskWindow::active() const { return _rows.count().has_value(); }

void CanvasTaskWindow::compose(const ContentSet &source, std::string state, std::uint32_t now) {
    using namespace ViewArguments;
    const auto count = _rows.count();
    if (!count) throw std::logic_error("Canvas task rows are unavailable");
    const auto previous = _page.canvas ? std::span<const std::shared_ptr<Button>>(_page.canvas->registrations())
                                       : std::span<const std::shared_ptr<Button>>{};
    ButtonManager::Replacement replacement(_buttons, previous);
    Page next{std::move(state), std::make_shared<std::optional<std::string>>(), {}};
    next.canvas = std::make_unique<ViewCanvas>(_renderer, ViewSource(_shared, source), _buttons, _messages, _target, now,
        [action = std::weak_ptr(next.action)](const auto &button, std::string name) {
            button->on(PointerAction::Up, [action, name = std::move(name)](Button &) {
                if (auto pending = action.lock()) *pending = name;
            });
        });

    std::map<std::string, CatalogSelection> captions;
    auto hosts = next.canvas->bindings([&](const ScriptValue &reference) {
        const auto &key = string(reference);
        if (const auto found = captions.find(key); found != captions.end()) return found->second;
        return source.viewText(_target, _shared.locale, key);
    });
    const Caption caption = [&](std::string_view fallback, std::optional<std::string_view> value) -> ScriptValue {
        if (captions.size() == 256) throw std::runtime_error("Too many canvas task captions");
        auto selection = source.viewText(_target, _shared.locale, fallback);
        if (value) selection.message.text = *value;
        auto key = "@" + std::to_string(captions.size());
        captions.emplace(key, std::move(selection));
        return key;
    };
    auto fields = _rows.bindings(caption);
    std::move(fields.begin(), fields.end(), std::back_inserter(hosts));

    const std::array<ScriptValue, 3> args{next.state, *count, std::to_string(_task.instance)};
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" ||
        next.canvas->registrations().empty())
        throw std::runtime_error("Incomplete canvas task layout");
    replacement.commit(ButtonManager::Replacement::Interaction::Retain,
                       ButtonManager::Replacement::Placement::PreviousLayer);
    _page = std::move(next);
}

void CanvasTaskWindow::update(std::uint32_t now) {
    const auto count = _rows.count();
    if (!count) return;
    auto action = std::exchange(*_page.action, {});
    if (action) {
        std::optional<Engine::ViewCommand> command;
        const std::array<ScriptValue, 3> args{_page.state, std::move(*action), *count};
        auto state = content().invokeView(_target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (command->name != "close" || !command->argument.empty())
                throw std::runtime_error("Unknown canvas task command");
            _routeAction(content(), TaskWindowAction::Close);
            if (!active()) return;
        } else if (state != _page.state) {
            compose(content(), std::move(state), now);
        }
    }
    _page.canvas->update(now);
}

void CanvasTaskWindow::draw() {
    if (active()) _page.canvas->draw();
}

void CanvasTaskWindow::raise() {
    if (active())
        for (const auto &button : _page.canvas->registrations()) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
