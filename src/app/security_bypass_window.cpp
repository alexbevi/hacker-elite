// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/security_bypass_window.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
SecurityBypassWindow::SecurityBypassWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                           MessageBox &messages, GameSession &session, TaskHandle task,
                                           std::uint32_t now, std::string target, std::shared_ptr<const ContentSet> accepted)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _session(session), _task(task), _target(std::move(target)) {
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, {});
    _view = compose(std::move(accepted), now);
    _origin = _view->origin;
    replacement.commit(Replacement::Interaction::Retain);
}

std::unique_ptr<SecurityBypassWindow::Presentation> SecurityBypassWindow::compose(
        std::shared_ptr<const ContentSet> accepted, std::uint32_t now) {
    const auto *device = _session.securityBypass(_task);
    if (!device) throw std::logic_error("Security bypass window requires a current task");

    auto next = std::make_unique<Presentation>();
    next->accepted = std::move(accepted);
    const auto &content = next->accepted ? *next->accepted : _source.content;
    auto source = ViewSource(_source.data, content, _source.assets, _source.resources, _source.locale, _source.localized);
    next->canvas = std::make_unique<ViewCanvas>(_renderer, std::move(source), _buttons, _messages, _target, now,
        [owner = std::weak_ptr(next->request), messages = &_messages](const auto &button, std::string action) {
            Request request;
            if (action == "select") request = Request::Select;
            else if (action == "pause") request = Request::Pause;
            else if (action == "close") request = Request::Close;
            else throw std::runtime_error("Unknown Security Bypass action");
            button->on(PointerAction::Up, [owner, messages, request](Button &) {
                if (auto pending = owner.lock(); pending && !messages->visible()) *pending = request;
            });
        });

    using enum ScriptKind;
    const auto state = content.invokeView(_target, "open", {}, {});
    if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid Security Bypass view state");

    std::optional<std::string> program;
    auto hosts = next->canvas->bindings([&](const ScriptValue &key) {
        if (!program) throw std::runtime_error("Missing Security Bypass program label");
        return content.viewText(_target, _source.locale, ViewArguments::string(key), {{"program", *program}});
    });
    hosts.push_back({"program_name", {String}, Nil, [&](auto values) -> ScriptValue {
        if (program) throw std::runtime_error("Duplicate Security Bypass program label");
        program = content.viewText(_target, _source.locale, ViewArguments::string(values[0])).message.text;
        return {};
    }});
    const std::array<ScriptValue, 3> args{state, std::to_string(_task.instance), std::int64_t(device->kind)};
    const auto result = content.invokeView(_target, "compose", args, std::move(hosts));
    const auto &controls = next->canvas->registrations();
    if (result != "window" || controls.empty()) throw std::runtime_error("Incomplete Security Bypass layout");

    const auto first = controls.front()->bounds;
    next->origin = {first.x, first.y};
    next->offsets.reserve(controls.size());
    for (const auto &control : controls) {
        const auto bounds = control->bounds;
        next->offsets.push_back({bounds.x - first.x, bounds.y - first.y, bounds.w, bounds.h});
    }
    return next;
}

bool SecurityBypassWindow::active() const {
    const auto &controls = _view->canvas->registrations();
    return _session.securityBypass(_task) && !controls.empty() &&
           std::ranges::all_of(controls, [&](const auto &button) { return _buttons.contains(button); });
}

bool SecurityBypassWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto &controls = _view->canvas->registrations();
    return button && _visible && active() && std::ranges::find(controls, button) != controls.end();
}

void SecurityBypassWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    if (!active() || !_visible || *_view->request)
        throw std::runtime_error("Security Bypass reload is inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, _view->canvas->registrations());
    auto next = compose(std::move(content), now);
    place(*next, _origin);
    _view = std::move(next);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

const ContentSet &SecurityBypassWindow::actionContent() const {
    return _view->accepted ? *_view->accepted : _source.content;
}

std::optional<SecurityBypassWindow::Request> SecurityBypassWindow::takeRequest() {
    return std::exchange(*_view->request, {});
}

void SecurityBypassWindow::place(Presentation &view, SDL_Point origin) {
    const auto &controls = view.canvas->registrations();
    for (std::size_t i = 0; i < view.offsets.size(); ++i) {
        const auto &offset = view.offsets[i];
        controls[i]->bounds = {origin.x + offset.x, origin.y + offset.y, offset.w, offset.h};
    }
}

void SecurityBypassWindow::position(SDL_Point origin) {
    _origin = origin;
    place(*_view, origin);
}

void SecurityBypassWindow::anchor(SDL_Rect device, std::uint32_t now) {
    _from = _origin;
    _to = {device.x, device.y + device.h - _view->offsets.front().h};
    _started = now;
    _moving = true;
}

void SecurityBypassWindow::update(std::uint32_t now, bool analysisVisible) {
    const auto *state = _session.securityBypass(_task);
    const bool following = _session.state()->speed && _session.tasks()->selected() == _task;
    _visible = analysisVisible || following || state->phase == SecurityBypassPhase::Idle;
    if (!_visible) {
        for (const auto &button : _view->canvas->registrations()) button->bounds = {-1, -1, 0, 0};
        return;
    }
    if (_moving) {
        const int elapsed = std::min<std::uint32_t>(now - _started, 1000);
        position({_from.x + (_to.x - _from.x) * elapsed / 1000,
                  _from.y + (_to.y - _from.y) * elapsed / 1000});
        _moving = elapsed < 1000;
    } else {
        position(_origin);
    }
    if (following) {
        if (const auto point = _buttons.pointerPosition()) {
            _moving = false;
            position({point->x + 3, point->y});
        }
    }
}

void SecurityBypassWindow::raise() {
    for (const auto &button : _view->canvas->registrations()) _buttons.bringToFront(button->id());
}

void SecurityBypassWindow::draw() {
    if (!_visible || !active()) return;
    _view->canvas->signals(0, _session.securityBypass(_task)->effective);
    _view->canvas->draw();
}
} // namespace HackerElite
