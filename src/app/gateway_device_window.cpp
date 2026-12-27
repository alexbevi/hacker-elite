// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/gateway_device_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include <algorithm>
#include <utility>

namespace HackerElite {

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now, std::string target)
    : _source(std::move(source)), _buttons(buttons), _session(session), _task(task), _now(now), _target(std::move(target)),
      _canvas(renderer, _source, buttons, messages, _target, now, [this](const auto &button, std::string action) {
          if (action == "confirm" && !_sensor) bind(*button, Intent::Confirm);
          else if (action == "cancel") bind(*button, Intent::Cancel);
          else if (action == "hover") button->on(PointerAction::Down, {});
          else throw std::runtime_error("Unknown Gateway device action");
      }) {
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _sensor = device->kind == GatewaySecurityDevice::MotionSensor;
    _viewState = _source.content.invokeView(_target, "open", {}, {});
    if (_viewState.empty() || _viewState.size() > 256)
        throw std::runtime_error("Invalid Gateway device view state");

    const std::array<ScriptValue, 2> args{_viewState, std::to_string(_task.instance)};
    const auto result = _source.content.invokeView(_target, "compose", args, _canvas.bindings());
    const auto controls = _canvas.registrations().size();
    if (result != "window" || controls == 0 || (_sensor && controls != 1))
        throw std::runtime_error("Incomplete Gateway device layout");
    if (_sensor) updateSensorAppearance("initial", _proximity);
    _session.setGatewayDeviceVisible(task, true);
}

GatewayDeviceWindow::~GatewayDeviceWindow() { _session.setGatewayDeviceVisible(_task, false); }

bool GatewayDeviceWindow::active() const {
    return _session.gatewayDevice(_task) &&
           std::ranges::all_of(_canvas.registrations(), [this](const auto &button) { return _buttons.contains(button); });
}

bool GatewayDeviceWindow::animating() const {
    return active() && _canvas.animating(_now);
}

void GatewayDeviceWindow::bind(Button &button, Intent action) {
    button.on(PointerAction::Up, [intent = std::weak_ptr(_intent), action](Button &) {
        if (auto request = intent.lock()) *request = action;
    });
}

std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::respond(std::string_view event, std::uint32_t now) {
    using enum ScriptKind;
    std::optional<std::string> reveal;
    const std::array<ScriptValue, 2> args{_viewState, std::string(event)};
    auto choice = handleView(_source.content, _target, args, {
        {"reveal_title", {String}, Nil, [&](auto values) -> ScriptValue {
            if (reveal) throw std::runtime_error("Duplicate Gateway confirmation title request");
            reveal = ViewArguments::string(values[0]);
            return {};
        }}
    });
    if (choice.state.empty()) throw std::runtime_error("Invalid Gateway confirmation state");
    if (choice.command) {
        const auto &[name, argument] = *choice.command;
        if (!reveal && argument.empty()) {
            if (name == "close") return Request::Close;
            if (name == "replace" && event == "confirm") return Request::Replace;
        }
        throw std::runtime_error("Invalid Gateway confirmation command");
    }
    if (reveal) _canvas.startCaptionReveal(*reveal, now);
    _viewState = std::move(choice.state);
    return {};
}

void GatewayDeviceWindow::updateSensorAppearance(std::string_view phase, std::int32_t proximity) {
    using enum ScriptKind;
    std::optional<Rgb> fill;
    std::string tooltip;
    const std::array<ScriptValue, 3> args{_viewState, std::string(phase), std::int64_t(proximity)};
    const auto result = _source.content.invokeView(_target, "handle", args, {
        {"appearance", {Integer, String}, Nil, [&](auto values) -> ScriptValue {
            if (fill) throw std::runtime_error("Expected one Motion Sensor appearance");
            fill = ViewArguments::packedColor(values[0]);
            tooltip = ViewArguments::string(values[1]);
            return {};
        }}
    });
    if (result != _viewState || !fill) throw std::runtime_error("Invalid Motion Sensor appearance");
    _canvas.setRegionAppearance(_canvas.registrations().front()->id(), *fill, tooltip);
}
void GatewayDeviceWindow::update(std::uint32_t now) {
    _now = now;
    _canvas.update(now);
    if (!_sensor) return;
    const auto next = _session.gatewayDevice(_task)->proximity;
    if (_proximity == next) return;
    _proximity = next;
    updateSensorAppearance("proximity", next);
}
std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::takeRequest(std::uint32_t now, bool canReplace) {
    if (const auto intent = std::exchange(*_intent, {})) {
        _replacementPending = false;
        const auto request = respond(*intent == Intent::Confirm ? "confirm" : "cancel", now);
        if (request != Request::Replace || canReplace) return request;
        _replacementPending = true;
    }
    if (canReplace && std::exchange(_replacementPending, false)) return Request::Replace;
    return {};
}

std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::deviceUnavailable(std::uint32_t now) {
    return respond("device-unavailable", now);
}

void GatewayDeviceWindow::raise() {
    _buttons.raiseGroup(_canvas.registrations());
}

void GatewayDeviceWindow::draw() {
    if (active()) _canvas.draw();
}
} // namespace HackerElite
