// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/gateway_device_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now, std::string target)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _session(session), _task(task),
      _now(now), _target(std::move(target)) {
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _viewState = _source.content.invokeView(_target, "open", {}, {});
    if (_viewState.empty() || _viewState.size() > 256)
        throw std::runtime_error("Invalid Gateway device view state");

    if (device->kind == GatewaySecurityDevice::MotionSensor) composeSensor(messages);
    else composeConfirmation(messages);
    _session.setGatewayDeviceVisible(task, true);
}

GatewayDeviceWindow::~GatewayDeviceWindow() { _session.setGatewayDeviceVisible(_task, false); }

const std::vector<std::shared_ptr<Button>> &GatewayDeviceWindow::registrations() const {
    return _confirmation ? _confirmation->registrations() : _sensorControls->registrations();
}

bool GatewayDeviceWindow::active() const {
    return _session.gatewayDevice(_task) &&
           std::ranges::all_of(registrations(), [this](const auto &button) { return _buttons.contains(button); });
}

bool GatewayDeviceWindow::animating() const {
    return active() && _confirmation && _confirmation->animating(_now);
}

void GatewayDeviceWindow::bind(Button &button, Intent action) {
    button.on(PointerAction::Up, [intent = std::weak_ptr(_intent), action](Button &) {
        if (auto request = intent.lock()) *request = action;
    });
}

void GatewayDeviceWindow::composeConfirmation(MessageBox &messages) {
    _confirmation = std::make_unique<ViewCanvas>(_renderer, _source, _buttons, messages, _target, _now,
        [this](const auto &button, std::string action) {
            if (action == "confirm") bind(*button, Intent::Confirm);
            else if (action == "cancel") bind(*button, Intent::Cancel);
            else if (action == "hover") button->on(PointerAction::Down, {});
            else throw std::runtime_error("Unknown Gateway confirmation action");
        });
    const std::array<ScriptValue, 2> args{_viewState, std::to_string(_task.instance)};
    const auto result = _source.content.invokeView(_target, "compose", args, _confirmation->bindings());
    if (result != "window" || registrations().empty())
        throw std::runtime_error("Incomplete Gateway confirmation layout");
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
    if (reveal) _confirmation->startCaptionReveal(*reveal, now);
    _viewState = std::move(choice.state);
    return {};
}

void GatewayDeviceWindow::composeSensor(MessageBox &messages) {
    using enum ScriptKind;
    _sensorControls.emplace(_source.data, _source.content.catalogs(), _source.assets.fonts, _source.locale,
                            _source.localized, PublicServerPageHost{&_buttons, &messages});
    std::optional<SDL_Rect> bounds;
    const std::array<ScriptValue, 1> args{_viewState};
    const auto result = _source.content.invokeView(_target, "compose", args, {
        {"indicator", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](auto values) -> ScriptValue {
            if (bounds) throw std::runtime_error("Expected one Motion Sensor indicator");
            bounds = ViewArguments::region(values);
            _sensorOutline = ViewArguments::packedColor(values[4]);
            return {};
        }}
    });
    if (result != "window" || !bounds) throw std::runtime_error("Incomplete Motion Sensor layout");
    bind(*_sensorControls->add("motionsensor_main " + std::to_string(_task.instance), *bounds), Intent::Cancel);
    updateSensorAppearance("initial", _proximity);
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
            tooltip = _source.content.viewText(_target, _source.locale, ViewArguments::string(values[1])).message.text;
            _buttons.validateTooltip(tooltip);
            return {};
        }}
    });
    if (result != _viewState || !fill) throw std::runtime_error("Invalid Motion Sensor appearance");
    _sensorColor = *fill;
    registrations().front()->tooltip = std::move(tooltip);
}
void GatewayDeviceWindow::update(std::uint32_t now) {
    _now = now;
    if (_confirmation) {
        _confirmation->update(now);
        return;
    }
    const auto next = _session.gatewayDevice(_task)->proximity;
    if (_proximity == next) return;
    _proximity = next;
    updateSensorAppearance("proximity", next);
}
std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::takeRequest(std::uint32_t now, bool canReplace) {
    if (const auto intent = std::exchange(*_intent, {})) {
        _replacementPending = false;
        if (_sensorControls) return Request::Close;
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
    _buttons.raiseGroup(registrations());
}

void GatewayDeviceWindow::draw() {
    if (!active()) return;
    if (_confirmation) {
        _confirmation->draw();
        return;
    }
    const auto &control = registrations().front();
    const auto &bounds = control->bounds;
    const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
    check(SDL_SetRenderDrawColor(&_renderer, _sensorColor.r, _sensorColor.g, _sensorColor.b, 255));
    check(SDL_RenderFillRect(&_renderer, &area));
    if (_buttons.state(control) != ButtonState::Normal) {
        check(SDL_SetRenderDrawColor(&_renderer, _sensorOutline.r, _sensorOutline.g, _sensorOutline.b, 255));
        check(SDL_RenderRect(&_renderer, &area));
    }
}
} // namespace HackerElite
