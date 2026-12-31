// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/snapshot_form.h"
#include "app/view_arguments.h"
#include <algorithm>

namespace HackerElite {
SnapshotForm::SnapshotForm(SDL_Renderer &renderer, ViewSource view, ButtonManager &buttons, MessageBox &messages,
                           ViewForm::Model model, Source source, const ContentSet *views)
    : _renderer(renderer), _view(std::move(view)), _buttons(buttons), _messages(messages),
      _source(std::move(source)), _snapshot(_source.capture()), _lastPoll(model.start / 1000) {
    ButtonManager::Replacement replacement(buttons, {});
    const auto &content = views ? *views : _view.content;
    _form = std::make_unique<ViewForm>(renderer, _view, content, buttons, messages, std::move(model),
        [this](const ViewForm::Event &event) { activate(event); }, std::vector<ScriptHostFunction>{},
        compose(_snapshot, content, _interval));
    _poll.emplace(content, _source.pollTarget, _source.speed(), _interval);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

ViewList::Model SnapshotForm::compose(const Snapshot &snapshot, const ContentSet &content, std::uint32_t &interval) const {
    ViewList::Model model{0, false, false, {}, {}};
    model.layout = ViewList::Layout::Form;
    model.extra = snapshot(content);
    model.bindings.push_back({"refresh_after", {ScriptKind::Integer}, ScriptKind::Nil, [&interval](auto args) -> ScriptValue {
        if (interval) throw std::runtime_error("Duplicate refresh interval");
        interval = ViewArguments::number(args[0], 1, 86400);
        return {};
    }});
    model.accept = [this, &interval] {
        if (!interval || !_source.current()) throw std::runtime_error("Snapshot refresh missing or cancelled");
    };
    return model;
}

bool SnapshotForm::registered() const {
    return std::ranges::all_of(_form->registrations(), [this](const auto &button) { return _buttons.contains(button); });
}
void SnapshotForm::reload(const ContentSet &content, std::uint32_t now) {
    if (!_source.current() || _failed || !registered() || _messages.visible() || _request)
        throw std::logic_error("Snapshot form is unavailable");
    ViewPollPolicy poll(content, _source.pollTarget, _source.speed(), _interval);
    std::uint32_t interval = 0;
    _form->reload(content, now, compose(_snapshot, content, interval));
    _poll = std::move(poll);
}
void SnapshotForm::advance(std::uint32_t now) {
    if (_failed || !_source.current()) return;
    try {
        if (!registered()) throw std::runtime_error("Snapshot form registrations changed");
        const auto speed = _source.speed();
        if (speed != 0) _form->update(now);
        const auto seconds = now / 1000;
        if (!_poll->ready(speed, seconds - _lastPoll, _interval)) return;

        auto snapshot = _source.capture();
        std::uint32_t interval = 0;
        _form->refresh(compose(snapshot, _form->content(), interval), now);
        _snapshot = std::move(snapshot);
        _interval = interval;
        _lastPoll = seconds;
    } catch (const std::exception &failure) {
        fail(failure);
    }
}
bool SnapshotForm::activate(const ViewForm::Event &event) {
    if (_failed || _request || _messages.visible() || !_source.current()) return false;
    try {
        if (!registered()) throw std::runtime_error("Snapshot form registrations changed");
        auto result = _form->handle(event, _source.input());
        if (result.command) _source.validate(*result.command);
        _request = std::move(result.command);
        return result.handled;
    } catch (const std::exception &failure) {
        fail(failure);
        return true;
    }
}
void SnapshotForm::fail(const std::exception &failure) {
    _request.reset();
    _failed = true;
    _error = failure.what();
}
bool SnapshotForm::event(const SDL_Event &event) {
    return event.type == SDL_EVENT_KEY_DOWN &&
           event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&_renderer)) &&
           activate({{"key", SDL_GetKeyName(event.key.key)}, event.key.repeat});
}
std::optional<ViewCommand> SnapshotForm::takeRequest() {
    auto request = std::exchange(_request, {});
    return !_failed && _source.current() ? std::move(request) : std::nullopt;
}
std::optional<std::string> SnapshotForm::takeError(std::uint32_t now) {
    if (_error) {
        const auto &catalogs = _view.content.catalogs();
        showMessage(catalogs.lookup(_view.locale, "hacker-elite:ui.action.failed.title"),
                    catalogs.lookup(_view.locale, "hacker-elite:ui.action.failed.body"), now);
    }
    return std::exchange(_error, {});
}
void SnapshotForm::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _form->showError(title, body, now);
}
void SnapshotForm::draw() { if (_source.current() && registered()) _form->draw(); }
bool SnapshotForm::animating() const { return !_failed && _source.current() && _form->animating(); }
std::vector<std::shared_ptr<Button>> SnapshotForm::registrations() const { return _form->registrations(); }
} // namespace HackerElite
