// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_form.h"
#include "app/view_arguments.h"
#include "app/view_diagram.h"
#include "app/view_text.h"
#include <algorithm>
#include <ctime>

namespace HackerElite {
struct ViewForm::Display {
    GameEntry::Form form;
    std::string placeholder;
    std::unique_ptr<ViewList> view;
    std::unique_ptr<ViewCanvas> canvas;
    std::unique_ptr<ViewDiagram> diagram;
    std::unique_ptr<LoginInput> input;
    std::map<std::string, std::shared_ptr<Button>> fields;

    Display(const ContentSet &content, const Model &model, std::vector<ScriptHostFunction> open)
        : form(model.desktopForm ? GameEntry::Form(content, model.operation, GameEntry::Form::Direct::Desktop, model.snapshot)
                                 : GameEntry::Form(content, model.operation, model.collection, model.surface == Surface::Document ? "Notification" : "Editable form",
                                                   "form", model.snapshot, std::move(open), model.initialPage)) {}

    Display(const GameEntry::Form &current, std::string page) : form(current) {
        form.page = std::move(page);
    }

    void draw(int selectedRow = 0) {
        view->draw(selectedRow);
        if (input) input->draw(std::time(nullptr));
    }
};

ViewForm::ViewForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                   ButtonManager &buttons, MessageBox &messages, Model model, Dispatch dispatch,
                   std::vector<ScriptHostFunction> bindings, std::optional<ViewList::Model> initial,
                   std::vector<ScriptHostFunction> open)
    : ViewForm(renderer, ViewSource(shared, content), content, buttons, messages, std::move(model), std::move(dispatch),
               std::move(bindings), std::move(initial), std::move(open)) {}

ViewForm::ViewForm(SDL_Renderer &renderer, ViewSource source, const ContentSet &content, ButtonManager &buttons, MessageBox &messages,
                   Model model, Dispatch dispatch, std::vector<ScriptHostFunction> bindings,
                   std::optional<ViewList::Model> initial, std::vector<ScriptHostFunction> open)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _model(std::move(model)), _dispatch(std::move(dispatch)) {
    _display = prepare(content, _model.start, std::move(bindings), {}, std::move(initial), std::move(open));
}

std::vector<ScriptHostFunction> ViewForm::bindings(Display &display, InputConfiguration &config, bool &configured) {
    using enum ScriptKind;
    using ViewArguments::string;
    return {
        {"editor", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto &role = string(args[0]);
            const auto &id = string(args[1]);
            const auto &style = string(args[2]);
            const auto editor = std::ranges::find(_model.editors, role, &Editor::role);
            if (editor == _model.editors.end() || !display.view->inputRegion(id) ||
                !display.fields.emplace(role, _buttons.get(id)).second)
                throw std::runtime_error("Invalid form editor");
            if (editor->password != (style == "password"))
                throw std::runtime_error("Incorrect masking for form editor");
            InputFieldStyle kind;
            if (style == "text") kind = InputFieldStyle::Text;
            else if (style == "boxed") kind = InputFieldStyle::BoxedText;
            else if (style == "area") kind = InputFieldStyle::TextArea;
            else if (style == "password") kind = InputFieldStyle::Password;
            else throw std::runtime_error("Invalid editor style");
            config.fields.push_back({id, kind});
            return {};
        }},
        {"inputs", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (configured) throw std::runtime_error("Duplicate input configuration");
            configured = true;
            if (!string(args[0]).empty())
                display.placeholder = display.form.content.viewText(display.form.target, _source.locale, string(args[0])).message.text;
            config.submit = string(args[1]);
            if (config.submit.empty()) config.returnAction = InputReturnAction::Newline;
            return {};
        }},
        display.view->feedbackBinding()
    };
}

std::shared_ptr<ViewForm::Display> ViewForm::prepare(const ContentSet &content, std::uint32_t now,
                                                     std::vector<ScriptHostFunction> extra, std::string page,
                                                     std::optional<ViewList::Model> initial,
                                                     std::vector<ScriptHostFunction> open) {
    const auto start = _model.localNavigation || initial ? now : _model.start;
    auto next = page.empty() ? std::make_shared<Display>(content, _model, std::move(open))
                             : std::make_shared<Display>(_display->form, std::move(page));
    const ViewSource source(_source.data, content, _source.assets, _source.resources, _source.locale, _source.localized);
    if (_model.surface == Surface::Canvas || _model.surface == Surface::Diagram) {
        next->canvas = std::make_unique<ViewCanvas>(_renderer, source, _buttons, _messages,
            next->form.target, start, [this, owner = std::weak_ptr(next)](const auto &button, std::string action) {
                button->on(PointerAction::Up, [this, owner, action = std::move(action)](Button &control) {
                    if (auto display = owner.lock(); display && _buttons.get(control.id()).get() == &control) {
                        const int row = display->diagram ? display->diagram->row(control) : 0;
                        _dispatch({{"action", action}, false, {}, row, control.bounds});
                    }
                });
            });
        if (_model.surface == Surface::Diagram)
            next->diagram = std::make_unique<ViewDiagram>(*next->canvas);
        return next;
    }
    next->view = std::make_unique<ViewList>(_renderer, source, _buttons, _messages,
        next->form.target, [this, weak = std::weak_ptr(next)](const std::string &action, int row) {
            if (weak.lock()) _dispatch({{"action", action}, false, {}, row});
        });

    if (_model.surface == Surface::Document) return next;
    ViewList::Model form{0, false, false, {}, {}};
    form.layout = ViewList::Layout::Form;
    if (initial) form = std::move(*initial);
    if (!_display) form.images = _model.retainedImages;
    if (_model.values) form.extra = _model.values(content);
    else if (!_model.extra.empty()) form.extra = _model.extra;
    form.timed = _model.timed;
    form.diagram = _model.diagram;
    form.reservedPrefix = _model.reservedPrefix;
    if (!_model.numbers.empty()) {
        form.number = [this](int row, std::string_view field) {
            if (row != 0) throw std::runtime_error("Expected a form value");
            return _model.numbers.at(std::string(field));
        };
    }
    if (_model.text) {
        form.cell = [this, &content](int row, std::string_view field) {
            if (row != 0) throw std::runtime_error("Expected a form label");
            return _model.text(content, field);
        };
    }
    InputConfiguration config;
    bool configured = false;
    if (!_model.editors.empty()) form.bindings = bindings(*next, config, configured);
    if (!_model.points.empty()) {
        form.bindings.push_back({"coordinate", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Integer,
            [this](auto args) -> ScriptValue {
                const auto &point = _model.points.at(std::get<std::int64_t>(args[0]));
                const auto &axis = ViewArguments::string(args[1]);
                if (axis == "x") return std::int64_t(point.x);
                if (axis == "y") return std::int64_t(point.y);
                throw std::runtime_error("Invalid coordinate axis");
            }});
    }
    if (!_model.items.empty()) {
        form.count = static_cast<int>(_model.items.size());
        form.bindings.push_back({"item", {ScriptKind::Integer}, ScriptKind::String, [this, count = form.count](auto args) {
            return _model.items.at(ViewArguments::number(args[0], 1, count) - 1);
        }});
    }
    form.bindings.insert(form.bindings.end(), extra.begin(), extra.end());
    std::map<std::string, std::string> hover;
    if (_model.localNavigation) {
        form.bindings.push_back({"on_hover", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](auto args) -> ScriptValue {
                const auto &action = ViewArguments::string(args[1]);
                if (action.empty() || action.size() > 128 || !hover.emplace(ViewArguments::string(args[0]), action).second)
                    throw std::runtime_error("Invalid hover binding");
                return {};
            }});
    }
    next->view->compose(next->form.page, _model.address, form, start);
    for (const auto &[id, action] : hover) {
        const auto &controls = next->view->registrations();
        auto button = _buttons.get(id);
        if (!button || std::ranges::find(controls, button) == controls.end())
            throw std::runtime_error("Hover requires a control on this form");
        button->on(PointerAction::Move, [this, weak = std::weak_ptr(next), action](Button &control) {
            if (weak.expired()) return;
            const auto target = _buttons.get(control.id());
            if (target.get() == &control && _buttons.state(target) == ButtonState::Normal)
                _dispatch({{"action", action}, false, target});
        });
    }
    if (_model.requireControls && next->view->registrations().empty())
        throw std::runtime_error("Empty form");
    if (!_model.editors.empty()) {
        if (!configured || next->fields.size() != _model.editors.size())
            throw std::runtime_error("Incomplete form inputs");
        const auto &controls = next->view->registrations();
        if (!config.submit.empty() && std::ranges::find(controls, _buttons.get(config.submit)) == controls.end())
            throw std::runtime_error("Missing form submit control");
        for (const auto &editor : _model.editors) {
            auto &field = next->fields.at(editor.role);
            if (!next->view->inputRegion(field->id())) throw std::runtime_error("Moving form editor");
            if (_display && editor.retainOnReload) field->caption = _display->fields.at(editor.role)->caption;
            else if (!editor.password) field->caption = editor.initial.value_or(next->placeholder);
        }
        for (const auto &binding : config.fields) _buttons.makeEditable(binding.id);
        next->input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&_renderer), _renderer, _source.data,
            _source.assets.fonts, _buttons, _messages, content.catalogs(), _source.assets.theme,
            _source.locale, !next->view->localized(), std::move(config));
    }
    if (_model.localNavigation && !_model.desktopForm && _display) next->view->behindOverlays();
    next->view->update(now, _animateButtons);
    next->draw();
    if (_model.retainedImages) {
        auto images = next->view->images();
        *_model.retainedImages = std::move(images);
    }
    return next;
}

void ViewForm::reload(const ContentSet &content, std::uint32_t now, std::optional<ViewList::Model> initial) {
    const auto focus = _buttons.highlighted();
    ButtonManager::Replacement replacement(_buttons, registrations());
    auto next = prepare(content, now, {}, {}, std::move(initial));
    std::shared_ptr<Button> restore;
    for (const auto &[role, field] : _display->fields)
        if (field == focus) restore = next->fields.at(role);
    _display = std::move(next);
    replacement.commit();
    if (restore) _buttons.highlight(restore);
}

void ViewForm::recompose(std::vector<ScriptValue> values, std::uint32_t now) {
    _model.extra.swap(values);
    try {
        reload(content(), now);
    } catch (...) {
        _model.extra.swap(values);
        throw;
    }
}

void ViewForm::event(const SDL_Event &event) {
    if (auto *editor = input()) {
        editor->event(event);
    } else if (event.type == SDL_EVENT_KEY_DOWN &&
               event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_renderer))) {
        _dispatch({{"key", SDL_GetKeyName(event.key.key)}, event.key.repeat});
    } else {
        _buttons.event(_renderer, event);
    }
}

std::string ViewForm::resolve(const Event &event) const {
    if (_model.desktopForm) {
        if (event.repeated || (event.input.kind != "action" && event.input.kind != "key")) return {};
        return event.input.key;
    }
    return GameEntry::handle(content(), operation(), event.input, event.repeated);
}

ViewForm::Result ViewForm::handle(const Event &event, std::vector<ScriptValue> extra) const {
    const auto &form = _display->form;
    const auto action = resolve(event);
    if (action.empty()) return {};
    extra.insert(extra.begin(), {form.page, action});
    auto result = form.submit(extra);
    return {!result.state.empty(), std::move(result.command)};
}

std::optional<ViewCommand> ViewForm::navigate(const Event &event, std::uint32_t now) {
    if (!_model.localNavigation) throw std::logic_error("Expected a navigation form");
    if (auto hover = event.hover.lock()) _buttons.hover(hover, now);
    const auto &form = _display->form;
    const auto action = resolve(event);
    if (action.empty()) return {};
    const std::array<ScriptValue, 2> args{form.page, action};
    auto result = handleView(form.content, form.target, args);
    if (_model.desktopForm && result.state.size() > 256) throw std::runtime_error("Invalid form state");
    if (!result.state.empty() && result.state != form.page) {
        const auto hover = _buttons.highlighted();
        const auto pointer = _buttons.pointerPosition();
        ButtonManager::Replacement replacement(_buttons, registrations());
        _display = prepare(form.content, now, {}, std::move(result.state));
        using Placement = ButtonManager::Replacement::Placement;
        replacement.commit(ButtonManager::Replacement::Interaction::Reset,
                           _model.desktopForm ? Placement::PreviousLayer : Placement::Front);
        if (hover && pointer) {
            const auto current = _buttons.findAt(*pointer);
            if (current && current->id() == hover->id()) _buttons.highlight(current);
        }
    }
    return result.command;
}

const std::string &ViewForm::provider() const {
    return content().views().at(_display->form.target);
}

void ViewForm::show(const std::string &reason, std::uint32_t now) {
    _display->view->showFeedback(reason, now);
}
void ViewForm::showError(const std::string &title, const std::string &body, std::uint32_t now) {
    _display->view->showError(title, body, now);
}

void ViewForm::showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _display->view->showError(title, body, now);
}

ViewCanvas::Caption ViewForm::prepareLabel(std::string_view id, const CatalogSelection &value) {
    return _display->view->prepareLabel(id, value);
}

ViewCanvas::Caption ViewForm::alternateCaption(const std::string &key) const {
    return _display->view->alternateCaption(key);
}

void ViewForm::publishCaption(ViewCanvas::Caption caption) {
    _display->view->publishCaption(std::move(caption));
}

std::string ViewForm::composeText(std::span<const ScriptValue> args, std::vector<ScriptHostFunction> bindings) const {
    return composeViewText(_display->form, _source.locale, args, std::move(bindings));
}

const std::string &ViewForm::target() const { return _display->form.target; }

void ViewForm::refresh(const ViewList::Model &values, std::uint32_t now) {
    _display->view->compose(_display->form.page, _model.address, values, now);
}

void ViewForm::composeDiagram(std::span<const ScriptValue> args, bool initial,
                             std::vector<ScriptHostFunction> bindings) {
    auto hosts = _display->diagram->bindings(initial);
    for (auto &binding : bindings)
        hosts.push_back(std::move(binding));
    const auto &form = _display->form;
    if (form.content.invokeView(form.target, "compose", args, std::move(hosts)) != "diagram")
        throw std::runtime_error("Expected a diagram view");
    if (_model.requireControls && registrations().empty()) throw std::runtime_error("Empty diagram");
}

ViewCanvas &ViewForm::canvas() {
    if (!_display->canvas) throw std::logic_error("Form has no canvas");
    return *_display->canvas;
}

void ViewForm::drawDiagram(std::uint32_t now) { _display->diagram->draw(now); }
const std::string &ViewForm::page() const { return _display->form.page; }

void ViewForm::listEvent(const SDL_Event &event) { _display->view->event(event); }
int ViewForm::listOffset() const { return _display->view->offset(); }
SDL_Rect ViewForm::rowBounds(int row) const { return _display->view->slotBounds(row); }
int ViewForm::highlightRow(int row) { return _display->view->highlightRow(row); }

void ViewForm::draw(int selectedRow) { _display->draw(selectedRow); }
void ViewForm::startTimers(std::uint32_t now) noexcept {
    _display->view->startTimers(now);
}
void ViewForm::update(std::uint32_t now, bool animateButtons) {
    _animateButtons = animateButtons;
    _display->view->update(now, animateButtons);
}
bool ViewForm::animating() const {
    if (_display->diagram) return _display->diagram->animating();
    return _display->view->animating() || (input() && input()->animating());
}
TutorialRemotePage ViewForm::observation() const { return _display->form.observation; }
const ContentSet &ViewForm::content() const { return _display->form.content; }
const std::string &ViewForm::placeholder() const { return _display->placeholder; }
const std::shared_ptr<Button> &ViewForm::field(const std::string &role) const { return _display->fields.at(role); }
const std::vector<std::shared_ptr<Button>> &ViewForm::registrations() const {
    return _display->canvas ? _display->canvas->registrations() : _display->view->registrations();
}
LoginInput *ViewForm::input() const { return _display->input.get(); }
} // namespace HackerElite
