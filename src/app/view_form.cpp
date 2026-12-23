// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_form.h"
#include "app/view_arguments.h"
#include <algorithm>
#include <ctime>

namespace HackerElite {
struct ViewForm::Display {
    const ContentSet &content;
    std::string page, placeholder;
    std::unique_ptr<ViewList> view;
    std::unique_ptr<LoginInput> input;
    std::map<std::string, std::shared_ptr<Button>> fields;
    std::map<std::string, std::pair<std::string, std::string>> feedback;

    Display(const ContentSet &content, std::string_view target)
        : content(content), page(content.invokeView(target, "open", {}, {})) {
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid form state");
    }
    void draw() {
        view->draw();
        if (input) input->draw(std::time(nullptr));
    }
};

ViewForm::ViewForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                   ButtonManager &buttons, MessageBox &messages, Model model, Dispatch dispatch,
                   std::vector<ScriptHostFunction> bindings)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages),
      _model(std::move(model)), _dispatch(std::move(dispatch)) {
    _display = prepare(content, _model.start, std::move(bindings));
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
            else if (style == "password") kind = InputFieldStyle::Password;
            else throw std::runtime_error("Invalid editor style");
            config.fields.push_back({id, kind});
            return {};
        }},
        {"inputs", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (configured) throw std::runtime_error("Duplicate input configuration");
            configured = true;
            if (!string(args[0]).empty())
                display.placeholder = display.content.viewText(_model.target, _shared.locale, string(args[0])).message.text;
            config.submit = string(args[1]);
            if (config.submit.empty()) config.returnAction = InputReturnAction::Newline;
            return {};
        }},
        {"feedback", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            if (display.feedback.size() >= 8 ||
                !display.feedback.try_emplace(string(args[0]), string(args[1]), string(args[2])).second)
                throw std::runtime_error("Invalid form feedback");
            return {};
        }}
    };
}

std::shared_ptr<ViewForm::Display> ViewForm::prepare(const ContentSet &content, std::uint32_t now,
                                                     std::vector<ScriptHostFunction> extra) {
    auto next = std::make_shared<Display>(content, _model.target);
    next->view = std::make_unique<ViewList>(_renderer, ViewSource(_shared, content), _buttons, _messages,
        std::string(_model.target), [this, weak = std::weak_ptr(next)](const std::string &action, int) {
            if (weak.lock()) _dispatch(action);
        });

    ViewList::Model form{0, false, false, {}, {}};
    form.layout = ViewList::Layout::Form;
    form.extra = _model.extra;
    InputConfiguration config;
    bool configured = false;
    if (!_model.editors.empty()) form.bindings = bindings(*next, config, configured);
    form.bindings.insert(form.bindings.end(), extra.begin(), extra.end());
    next->view->compose(next->page, _model.address, form, _model.start);
    if (!_model.editors.empty()) {
        if (!configured || next->fields.size() != _model.editors.size())
            throw std::runtime_error("Incomplete form inputs");
        const auto &controls = next->view->registrations();
        if (!config.submit.empty() && std::ranges::find(controls, _buttons.get(config.submit)) == controls.end())
            throw std::runtime_error("Missing form submit control");
        for (const auto &editor : _model.editors) {
            auto &field = next->fields.at(editor.role);
            if (!next->view->inputRegion(field->id())) throw std::runtime_error("Moving form editor");
            if (_display) field->caption = _display->fields.at(editor.role)->caption;
            else if (!editor.password) field->caption = editor.initial.value_or(next->placeholder);
        }
        for (const auto &binding : config.fields) _buttons.makeEditable(binding.id);
        next->input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&_renderer), _renderer, _shared.data,
            _shared.assets->fonts, _buttons, _messages, content.catalogs(), _shared.assets->theme,
            _shared.locale, !next->view->localized(), std::move(config));
    }
    next->view->update(now);
    next->draw();
    return next;
}

void ViewForm::reload(const ContentSet &content, std::uint32_t now) {
    const auto focus = _buttons.highlighted();
    ButtonManager::Replacement replacement(_buttons, registrations());
    auto next = prepare(content, now);
    std::shared_ptr<Button> restore;
    for (const auto &[role, field] : _display->fields)
        if (field == focus) restore = next->fields.at(role);
    _display = std::move(next);
    replacement.commit();
    if (restore) _buttons.highlight(restore);
}

std::optional<ViewCommand> ViewForm::handle(const std::string &action, std::vector<ScriptValue> extra) const {
    extra.insert(extra.begin(), {_display->page, action});
    auto [state, command] = handleView(content(), _model.target, extra);
    if (!state.empty() && state != _display->page) throw std::runtime_error("Unexpected form state");
    return command;
}
void ViewForm::show(const std::string &reason, std::uint32_t now) {
    const auto &[title, body] = _display->feedback.at(reason);
    _display->view->showError(title, body, now);
}
void ViewForm::draw() { _display->draw(); }
void ViewForm::update(std::uint32_t now) { _display->view->update(now); }
bool ViewForm::animating() const {
    return _display->view->animating() || (input() && input()->animating());
}
const ContentSet &ViewForm::content() const { return _display->content; }
const std::string &ViewForm::placeholder() const { return _display->placeholder; }
const std::shared_ptr<Button> &ViewForm::field(const std::string &role) const { return _display->fields.at(role); }
const std::vector<std::shared_ptr<Button>> &ViewForm::registrations() const { return _display->view->registrations(); }
LoginInput *ViewForm::input() const { return _display->input.get(); }
} // namespace HackerElite
