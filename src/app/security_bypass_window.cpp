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
                                           std::uint32_t now, std::string target)
    : _buttons(buttons), _session(session), _task(task),
      _canvas(renderer, source, buttons, messages, target, now, [this, &messages](const auto &button, std::string action) {
          Request request;
          if (action == "select") request = Request::Select;
          else if (action == "pause") request = Request::Pause;
          else if (action == "close") request = Request::Close;
          else throw std::runtime_error("Unknown Security Bypass action");
          button->on(PointerAction::Up, [owner = std::weak_ptr(_request), &messages, request](Button &) {
              if (auto pending = owner.lock(); pending && !messages.visible()) *pending = request;
          });
      }) {
    const auto *device = session.securityBypass(task);
    if (!device) throw std::logic_error("Security bypass window requires a current task");

    ButtonManager::Replacement replacement(buttons, {});
    using enum ScriptKind;
    const auto state = source.content.invokeView(target, "open", {}, {});
    if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid Security Bypass view state");

    std::optional<std::string> program;
    auto hosts = _canvas.bindings([&](const ScriptValue &key) {
        if (!program) throw std::runtime_error("Missing Security Bypass program label");
        return source.content.viewText(target, source.locale, ViewArguments::string(key), {{"program", *program}});
    });
    hosts.push_back({"program_name", {String}, Nil, [&](auto values) -> ScriptValue {
        if (program) throw std::runtime_error("Duplicate Security Bypass program label");
        program = source.content.viewText(target, source.locale, ViewArguments::string(values[0])).message.text;
        return {};
    }});
    const std::array<ScriptValue, 3> args{state, std::to_string(task.instance), std::int64_t(device->kind)};
    const auto result = source.content.invokeView(target, "compose", args, std::move(hosts));
    const auto &controls = _canvas.registrations();
    if (result != "window" || controls.empty()) throw std::runtime_error("Incomplete Security Bypass layout");

    const auto first = controls.front()->bounds;
    _origin = {first.x, first.y};
    _offsets.reserve(controls.size());
    for (const auto &control : controls) {
        const auto bounds = control->bounds;
        _offsets.push_back({bounds.x - _origin.x, bounds.y - _origin.y, bounds.w, bounds.h});
    }
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

bool SecurityBypassWindow::active() const {
    const auto &controls = _canvas.registrations();
    return _session.securityBypass(_task) && !controls.empty() &&
           std::ranges::all_of(controls, [&](const auto &button) { return _buttons.contains(button); });
}

std::optional<SecurityBypassWindow::Request> SecurityBypassWindow::takeRequest() {
    return std::exchange(*_request, {});
}

void SecurityBypassWindow::position(SDL_Point origin) {
    _origin = origin;
    const auto &controls = _canvas.registrations();
    for (std::size_t i = 0; i < _offsets.size(); ++i) {
        const auto &offset = _offsets[i];
        controls[i]->bounds = {origin.x + offset.x, origin.y + offset.y, offset.w, offset.h};
    }
}

void SecurityBypassWindow::anchor(SDL_Rect device, std::uint32_t now) {
    _from = _origin;
    _to = {device.x, device.y + device.h - _offsets.front().h};
    _started = now;
    _moving = true;
}

void SecurityBypassWindow::update(std::uint32_t now, bool analysisVisible) {
    const auto *state = _session.securityBypass(_task);
    const bool following = _session.state()->speed && _session.tasks()->selected() == _task;
    _visible = analysisVisible || following || state->phase == SecurityBypassPhase::Idle;
    if (!_visible) {
        for (const auto &button : _canvas.registrations()) button->bounds = {-1, -1, 0, 0};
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
    for (const auto &button : _canvas.registrations()) _buttons.bringToFront(button->id());
}

void SecurityBypassWindow::draw() {
    if (!_visible || !active()) return;
    _canvas.signals(0, _session.securityBypass(_task)->effective);
    _canvas.draw();
}
} // namespace HackerElite
