// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/canvas_task_window.h"
#include "app/view_arguments.h"
#include "engine/view.h"
#include <iterator>
#include <utility>

namespace HackerElite {

CanvasTaskWindow::CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                                   std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _model(std::move(model)), _task(task),
      _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)) {
    if (!active()) throw std::logic_error("Canvas task is unavailable");
    if (!documentView()) {
        compose(content(), content().invokeView(_target, "open", {}, {}), now);
        return;
    }

    using enum ScriptKind;
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    auto state = content().invokeView(_target, "open", args, {
        {"wake_at", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto date = std::get<std::int64_t>(values[0]);
            if (_wake || date < 0 || date > UINT32_MAX || std::uint32_t(date) - now >= 0x80000000u)
                throw std::runtime_error("Invalid canvas document wake time");
            _wake = std::uint32_t(date);
            return {};
        }}
    });
    if (!_wake) throw std::runtime_error("Missing canvas document wake time");
    compose(content(), std::move(state), now);
}

const ContentSet &CanvasTaskWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool CanvasTaskWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_page.controls, button) != _page.controls.end();
}

void CanvasTaskWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    compose(*source, _page.state, now);
    _accepted = std::move(source);
}

bool CanvasTaskWindow::active() const {
    if (const auto *rows = std::get_if<Rows>(&_model)) return rows->count().has_value();
    return std::get<Document>(_model).active();
}

void CanvasTaskWindow::compose(const ContentSet &source, std::string state, std::uint32_t now) {
    using namespace ViewArguments;
    using enum ScriptKind;
    ButtonManager::Replacement replacement(_buttons, _page.controls);
    Page next;
    next.state = std::move(state);
    next.action = std::make_shared<std::optional<std::string>>();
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
    std::vector<ScriptValue> args{next.state};
    if (const auto *rows = std::get_if<Rows>(&_model)) {
        const auto count = rows->count();
        if (!count) throw std::logic_error("Canvas task rows are unavailable");
        auto fields = rows->bindings(caption);
        std::move(fields.begin(), fields.end(), std::back_inserter(hosts));
        args.emplace_back(*count);
    } else {
        hosts.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String, String}, Nil,
            [&](auto values) -> ScriptValue {
                if (next.document) throw std::runtime_error("Duplicate canvas task document");
                const auto text = [&](std::size_t index) { return source.viewText(_target, _shared.locale, string(values[index])); };
                const auto &assets = *_shared.assets;
                next.document = std::make_unique<ScrollText>(_renderer, _shared.data, assets.fonts, assets.theme, _buttons,
                    *_shared.resources, string(values[0]), region(values.subspan(1, 4)),
                    wrappedTextInput(text(5), !_shared.localized),
                    ScrollBarText{text(6).message.text, text(7).message.text, text(8).message.text},
                    ScrollTextOptions{.panelBackground = true});
                return {};
            }});
    }
    args.emplace_back(std::to_string(_task.instance));
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" ||
        (documentView() ? !next.document : next.canvas->registrations().empty()))
        throw std::runtime_error("Incomplete canvas task layout");

    next.controls = next.canvas->registrations();
    if (next.document) {
        const auto controls = next.document->registrations();
        next.controls.insert(next.controls.end(), controls.begin(), controls.end());
        for (const auto &button : next.controls) _buttons.bringToFront(button->id());
        if (!_wake) {
            const auto &report = std::get<Document>(_model).report;
            if (auto presented = report(source, _target, next.state, *next.document, _page.document->scrollIndex(), ReportPhase::Reload))
                next.state = std::move(*presented);
        }
    }
    replacement.commit(ButtonManager::Replacement::Interaction::Retain,
                       ButtonManager::Replacement::Placement::PreviousLayer);
    _page = std::move(next);
}

void CanvasTaskWindow::event(const SDL_Event &event) {
    if (_page.document && active()) _page.document->event(event);
}

void CanvasTaskWindow::update(std::uint32_t now) {
    if (!active()) return;
    if (auto action = std::exchange(*_page.action, {})) {
        std::optional<Engine::ViewCommand> command;
        std::vector<ScriptValue> args{_page.state, std::move(*action)};
        if (const auto *rows = std::get_if<Rows>(&_model)) args.emplace_back(*rows->count());
        auto state = content().invokeView(_target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (!command->argument.empty()) throw std::runtime_error("Unexpected canvas task command argument");
            if (command->name == "close") _routeAction(content(), TaskWindowAction::Close);
            else if (documentView() && command->name == "select") _routeAction(content(), TaskWindowAction::Select);
            else throw std::runtime_error("Unknown canvas task command");
            if (!active()) return;
        }
        if (documentView()) _page.state = std::move(state);
        else if (!command && state != _page.state) compose(content(), std::move(state), now);
    }

    _page.canvas->update(now);
    if (!_page.document || (_wake && now - *_wake >= 0x80000000u)) return;
    const auto &report = std::get<Document>(_model).report;
    const auto phase = _wake ? ReportPhase::Reveal : ReportPhase::Update;
    if (auto state = report(content(), _target, _page.state, *_page.document, _page.document->scrollIndex(), phase)) {
        _page.state = std::move(*state);
        _wake.reset();
    }
}

void CanvasTaskWindow::draw() {
    if (!active()) return;
    if (_page.document) _page.canvas->draw(false, [this] { _page.document->draw(); });
    else _page.canvas->draw();
}

void CanvasTaskWindow::raise() {
    if (active())
        for (const auto &button : _page.controls) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
