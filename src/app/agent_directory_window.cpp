// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/agent_directory_window.h"
#include "app/view_arguments.h"
#include "engine/view.h"
#include "game/game_session.h"
#include <utility>

namespace HackerElite {

AgentDirectoryWindow::AgentDirectoryWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                           MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now,
                                           std::string target, std::shared_ptr<const ContentSet> accepted,
                                           TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _session(session), _task(task),
      _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)) {
    compose(content(), content().invokeView(_target, "open", {}, {}), now);
}

const ContentSet &AgentDirectoryWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool AgentDirectoryWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_page.canvas->registrations(), button) !=
                                    _page.canvas->registrations().end();
}

void AgentDirectoryWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    compose(*source, _page.state, now);
    _accepted = std::move(source);
}

bool AgentDirectoryWindow::active() const { return _session.agentDirectory(_task); }

void AgentDirectoryWindow::compose(const ContentSet &source, std::string state, std::uint32_t now) {
    using enum ScriptKind;
    using namespace ViewArguments;
    const auto *rows = _session.agentDirectory(_task);
    if (!rows) throw std::logic_error("Agent Directory is unavailable");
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
    const auto row = [&](const ScriptValue &index) -> const AgentDirectoryRow & {
        return (*rows)[number(index, 1, static_cast<int>(rows->size())) - 1];
    };
    hosts.push_back({"encrypted", {Integer}, Boolean, [&](auto args) -> ScriptValue {
        return row(args[0]).encrypted;
    }});
    hosts.push_back({"cell", {Integer, String, String}, String, [&](auto args) -> ScriptValue {
        if (captions.size() == 256) throw std::runtime_error("Too many Agent Directory captions");
        const auto &entry = row(args[0]);
        const auto &column = string(args[1]);
        auto caption = source.viewText(_target, _shared.locale, string(args[2]));
        if (column == "handle") caption.message.text = entry.handle;
        else if (column == "identity") {
            if (entry.name) caption.message.text = *entry.name;
        } else {
            throw std::runtime_error("Unknown Agent Directory column");
        }
        auto key = "@" + std::to_string(captions.size());
        captions.emplace(key, std::move(caption));
        return key;
    }});

    const std::array<ScriptValue, 3> args{next.state, std::int64_t(rows->size()), std::to_string(_task.instance)};
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" ||
        next.canvas->registrations().empty())
        throw std::runtime_error("Incomplete Agent Directory layout");
    replacement.commit(ButtonManager::Replacement::Interaction::Retain,
                       ButtonManager::Replacement::Placement::PreviousLayer);
    _page = std::move(next);
}

void AgentDirectoryWindow::update(std::uint32_t now) {
    const auto *rows = _session.agentDirectory(_task);
    if (!rows) return;
    auto action = std::exchange(*_page.action, {});
    if (action) {
        std::optional<Engine::ViewCommand> command;
        const std::array<ScriptValue, 3> args{_page.state, std::move(*action), std::int64_t(rows->size())};
        auto state = content().invokeView(_target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (command->name != "close" || !command->argument.empty())
                throw std::runtime_error("Unknown Agent Directory command");
            _routeAction(content(), TaskWindowAction::Close);
            if (!active()) return;
        } else if (state != _page.state) {
            compose(content(), std::move(state), now);
        }
    }
    _page.canvas->update(now);
}

void AgentDirectoryWindow::draw() {
    if (active()) _page.canvas->draw();
}

void AgentDirectoryWindow::raise() {
    if (active())
        for (const auto &button : _page.canvas->registrations()) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
