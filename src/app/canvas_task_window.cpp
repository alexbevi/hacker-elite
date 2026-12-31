// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/canvas_task_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "engine/view.h"
#include <iterator>
#include <utility>

namespace HackerElite {

CanvasTaskWindow::CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                                   std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _model(std::move(model)), _task(task),
      _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)), _now(now) {
    if (const auto *input = editor()) {
        if (!input->taskActive()) throw std::logic_error("Canvas task is unavailable");
        const std::array<ScriptValue, 1> args{input->alternate()};
        compose(content(), content().invokeView(_target, "open", args, {}), now);
        return;
    }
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

CanvasTaskWindow::~CanvasTaskWindow() {
    if (auto *input = editor()) input->detach();
}

CanvasTaskWindow::Editor *CanvasTaskWindow::editor() const {
    const auto *value = std::get_if<std::shared_ptr<Editor>>(&_model);
    return value ? value->get() : nullptr;
}

const ContentSet &CanvasTaskWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool CanvasTaskWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_page.controls, button) != _page.controls.end();
}

void CanvasTaskWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    if (_page.field && (!active() || *_page.action || _page.field->input->composing()))
        throw std::runtime_error("Canvas task input reload is busy or inactive");
    compose(*source, _page.state, now);
    _accepted = std::move(source);
}

bool CanvasTaskWindow::active() const {
    if (const auto *rows = std::get_if<Rows>(&_model)) return rows->count().has_value();
    if (const auto *document = std::get_if<Document>(&_model)) return document->active();
    return _page.field && editor()->taskActive() &&
           std::ranges::all_of(_page.controls, [&](const auto &button) { return _buttons.contains(button); });
}

void CanvasTaskWindow::compose(const ContentSet &source, std::string state, std::uint32_t now) {
    using namespace ViewArguments;
    using enum ScriptKind;
    const bool opening = !_page.canvas;
    const bool focused = _page.field && _buttons.highlighted() == _page.field->control;
    auto reveal = _page.field ? _page.field->input->committedReveal(_page.field->control->id()) : std::nullopt;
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
    std::string inputId;
    std::vector<ScriptValue> args{next.state};
    if (const auto *rows = std::get_if<Rows>(&_model)) {
        const auto count = rows->count();
        if (!count) throw std::logic_error("Canvas task rows are unavailable");
        auto fields = rows->bindings(caption);
        std::move(fields.begin(), fields.end(), std::back_inserter(hosts));
        args.emplace_back(*count);
    } else if (editor()) {
        hosts.push_back({"input", {String, String, String, Integer}, Nil, [&](auto values) -> ScriptValue {
            if (next.field || string(values[0]).empty()) throw std::runtime_error("Expected one canvas task input");
            inputId = string(values[0]);
            next.field.emplace();
            next.field->prompt = source.viewText(_target, _shared.locale, string(values[1])).message.text;
            next.field->missing = source.viewText(_target, _shared.locale, string(values[2])).message.text;
            next.field->revealRate = number(values[3], 1, 1000);
            return {};
        }});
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
    if (const auto *input = editor()) args.emplace_back(input->alternate());
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" ||
        (documentView() ? !next.document : next.canvas->registrations().empty()))
        throw std::runtime_error("Incomplete canvas task layout");

    next.controls = next.canvas->registrations();
    if (auto *input = editor()) {
        if (!next.field) throw std::runtime_error("Missing canvas task input");
        auto &field = *next.field;
        field.control = _buttons.get(inputId);
        const std::array values{InputFieldReplacement{inputId, opening ? field.prompt : _page.field->control->caption}};
        field.input = next.canvas->prepareInput(
            InputConfiguration{{{inputId, InputFieldStyle::OverlayText}}, {}, InputReturnAction::Newline},
            values, next.controls, !_shared.localized && _shared.locale == "en");
        if (reveal) {
            reveal->id = inputId;
            field.input->prepareReplacements({}, std::move(reveal))->publish();
        }
        if (opening) input->attach(*this);
    }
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
    using Replacement = ButtonManager::Replacement;
    replacement.commit(Replacement::Interaction::Retain,
        opening && editableView() ? Replacement::Placement::Front : Replacement::Placement::PreviousLayer);
    _page = std::move(next);
    _now = now;
    if (focused) _buttons.highlight(_page.field->control);
}

TaskInputSlot CanvasTaskWindow::inputSlot() const {
    if (documentView()) return TaskInputSlot::Document;
    if (editableView()) return TaskInputSlot::AddressEditor;
    return TaskInputSlot::None;
}

bool CanvasTaskWindow::inputEvent(const SDL_Event &event, std::uint32_t now) {
    if (_page.document) {
        if (active()) _page.document->event(event);
        return false;
    }
    const auto *input = editor();
    if (!input) return false;
    _now = now;
    if (!active() || !input->running()) return false;
    const bool windowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
    if (_messages.visible() && !windowEvent) return false;
    return _page.field->input->event(event);
}

bool CanvasTaskWindow::animating() const {
    return editableView() && active() && (_page.field->input->animating() || _page.canvas->animating(_now));
}

std::string CanvasTaskWindow::inputText() const {
    if (!_page.field || !active()) throw std::runtime_error("Canvas task input is inactive");
    return _page.field->control->caption;
}

std::unique_ptr<InputFieldPublication> CanvasTaskWindow::prepareInputCaption(InputCaption caption, std::string text) {
    if (!_page.field || !active()) throw std::runtime_error("Canvas task input is inactive");
    auto &field = *_page.field;
    if (caption == InputCaption::Prompt) text = field.prompt;
    else if (caption == InputCaption::Missing) text = field.missing;
    const auto graphemes = TextBuffer(_shared.data, text).graphemes();
    const auto rate = static_cast<std::size_t>(field.revealRate);
    if (graphemes > std::size_t(INT32_MAX) / rate)
        throw std::runtime_error("Canvas task caption is too long");
    const auto duration = static_cast<std::uint32_t>(graphemes * rate);
    const auto &id = field.control->id();
    const std::array values{InputFieldReplacement{id, text}};
    return field.input->prepareReplacements(values, InputFieldReveal{id, std::move(text), duration, _now});
}

void CanvasTaskWindow::dispatchInput(const std::string &action, bool blocked) {
    auto *input = editor();
    const std::array<ScriptValue, 4> args{_page.state, action, input->alternate(), blocked};
    auto result = handleView(content(), _target, args);
    if (result.command) {
        const auto &[name, argument] = *result.command;
        if (!argument.empty()) throw std::runtime_error("Unexpected canvas input command argument");
        if (name == "go") input->submit(_now);
        else if (name == "focus") _buttons.highlight(_page.field->control);
        else if (name == "close") _routeAction(content(), TaskWindowAction::Close);
        else throw std::runtime_error("Unknown canvas input command");
    }
    if (active() && !result.state.empty()) _page.state = std::move(result.state);
}

TaskWindowService CanvasTaskWindow::updateService() const {
    if (editableView()) return {"ip-lookup"};
    return {documentView() ? "revelation-tracker" : "agent-directory"};
}

void CanvasTaskWindow::serviceUpdate(std::uint32_t now, bool blocked) {
    if (!active()) return;
    if (auto *input = editor()) {
        _now = now;
        if (auto action = std::exchange(*_page.action, {})) dispatchInput(*action, blocked);
        if (!active()) return;
        _page.canvas->update(now);
        _page.field->input->updateCaptions(now, !blocked && input->running());
        return;
    }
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
    else if (_page.field) _page.canvas->draw(false, [this] { _page.field->input->draw(_now / 1000); });
    else _page.canvas->draw();
}

void CanvasTaskWindow::raise() {
    if (active())
        for (const auto &button : _page.controls) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
