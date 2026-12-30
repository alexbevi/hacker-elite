// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/dialog_form.h"
#include <algorithm>

namespace HackerElite {
DialogForm::DialogForm(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                       const ContentSet &content, ViewForm::Model model, Source source)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _source(std::move(source)) {
    ButtonManager::Replacement replacement(buttons, {});
    _form = prepare(content, std::move(model));
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

std::unique_ptr<ViewForm> DialogForm::prepare(const ContentSet &content, ViewForm::Model model) {
    auto next = std::make_unique<ViewForm>(_renderer, _shared, content, _buttons, _messages, std::move(model),
        [this](const ViewForm::Event &event) { activate(event); });
    if (!_source.current()) throw std::logic_error("Dialog retired during presentation preflight");
    return next;
}
bool DialogForm::current() const {
    return _source.current() && std::ranges::all_of(_form->registrations(), [this](const auto &button) {
        return _buttons.contains(button);
    });
}
bool DialogForm::interactive() const {
    return _started && current() && !_return && !_messages.visible() && !_request;
}
bool DialogForm::activate(const ViewForm::Event &event) {
    if (!interactive()) return false;
    try {
        Action staged;
        auto [handled, command] = _form->handle(event, _source.input(*_form), _source.actions(*_form, staged));
        if (staged) {
            if (command || !handled) throw std::runtime_error("Expected one acknowledged dialog action");
            _request = std::move(staged);
        } else if (!command) {
            return handled;
        } else if (command->name == "focus" && _form->input()) {
            _buttons.highlight(_form->field(command->argument));
        } else {
            _request = _source.legacy(*_form, *command);
        }
    } catch (const std::exception &failure) {
        _error = failure.what();
    }
    return true;
}
bool DialogForm::event(const SDL_Event &event, std::uint32_t) {
    if (!_started || !current() || _return) return false;
    if (_request) return true;
    if (_form->input() && _form->input()->event(event)) return true;
    return event.type == SDL_EVENT_KEY_DOWN &&
           event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_renderer)) &&
           activate({{"key", SDL_GetKeyName(event.key.key)}, event.key.repeat});
}
void DialogForm::update(std::uint32_t now) {
    if (!_started || !current()) return;
    try {
        if (auto action = std::exchange(_request, {})) action(*this, now);
        _form->update(now);
    } catch (const std::exception &failure) {
        _error = failure.what();
    }
}
void DialogForm::replace(ViewForm::Model model, const std::function<void()> &publish) {
    ButtonManager::Replacement replacement(_buttons, _form->registrations());
    auto next = prepare(_form->content(), std::move(model));
    publish();
    _form = std::move(next);
    replacement.commit();
}
void DialogForm::showFeedback(const std::string &reason, std::uint32_t now, const std::function<void()> &publish) {
    if (!current()) throw std::logic_error("Dialog is unavailable");
    _form->show(reason, now, publish);
}
void DialogForm::reload(const ContentSet &content, std::uint32_t now) {
    if (!interactive()) throw std::logic_error("Dialog is unavailable");
    _form->reload(content, now);
}
void DialogForm::draw() { if (current()) _form->draw(); }
bool DialogForm::animating() const { return current() && _form->animating(); }
std::vector<std::shared_ptr<Button>> DialogForm::registrations() const { return _form->registrations(); }
std::optional<std::string> DialogForm::takeReturn() { return std::exchange(_return, {}); }
} // namespace HackerElite
