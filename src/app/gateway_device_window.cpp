// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/gateway_device_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include <algorithm>
#include <utility>

namespace HackerElite {

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
    Commands commands, std::shared_ptr<const ContentSet> accepted)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _session(session), _commands(std::move(commands)), _task(task), _now(now), _target(std::move(target)) {
    if (!_commands.replace || !_commands.close)
        throw std::invalid_argument("Gateway device window requires command handlers");
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _sensor = device->kind == GatewaySecurityDevice::MotionSensor;
    const auto &selection = accepted ? *accepted : _source.content;
    _viewState = selection.invokeView(_target, "open", {}, {});
    if (_viewState.empty() || _viewState.size() > 256)
        throw std::runtime_error("Invalid Gateway device view state");

    _view = compose(std::move(accepted), now);
    _session.setGatewayDeviceVisible(task, true);
}

GatewayDeviceWindow::~GatewayDeviceWindow() { _session.setGatewayDeviceVisible(_task, false); }

const ContentSet &GatewayDeviceWindow::content(const Presentation &view) const {
    return view.accepted ? *view.accepted : _source.content;
}

std::unique_ptr<GatewayDeviceWindow::Presentation> GatewayDeviceWindow::compose(
        std::shared_ptr<const ContentSet> accepted, std::uint32_t now) {
    auto next = std::make_unique<Presentation>();
    next->accepted = std::move(accepted);
    const auto &selection = content(*next);
    auto source = ViewSource(_source.data, selection, _source.assets, _source.resources, _source.locale, _source.localized);
    next->canvas = std::make_unique<ViewCanvas>(_renderer, std::move(source), _buttons, _messages, _target, now,
        [sensor = _sensor, intent = std::weak_ptr(next->intent)](const auto &button, std::string action) {
            if (action == "hover") {
                button->on(PointerAction::Down, {});
                return;
            }
            if (action != "cancel" && (action != "confirm" || sensor))
                throw std::runtime_error("Unknown Gateway device action");
            const auto request = action == "confirm" ? Intent::Confirm : Intent::Cancel;
            button->on(PointerAction::Up, [intent, request](Button &) {
                if (auto pending = intent.lock()) *pending = request;
            });
        });
    const std::array<ScriptValue, 2> args{_viewState, std::to_string(_task.instance)};
    const auto result = selection.invokeView(_target, "compose", args, next->canvas->bindings());
    const auto controls = next->canvas->registrations().size();
    if (result != "window" || controls == 0 || (_sensor && controls != 1))
        throw std::runtime_error("Incomplete Gateway device layout");
    if (_sensor) updateSensorAppearance(*next, _proximity);
    if (_titleReveal)
        next->canvas->startCaptionReveal(_titleReveal->name, _titleReveal->started, now);
    return next;
}

bool GatewayDeviceWindow::active() const {
    return _session.gatewayDevice(_task) &&
           std::ranges::all_of(_view->canvas->registrations(), [this](const auto &button) { return _buttons.contains(button); });
}

bool GatewayDeviceWindow::animating() const {
    return active() && _view->canvas->animating(_now);
}

bool GatewayDeviceWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    const auto &controls = _view->canvas->registrations();
    return button && active() && std::ranges::find(controls, button) != controls.end();
}

void GatewayDeviceWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) {
    if (!active() || *_view->intent)
        throw std::runtime_error("Gateway device reload is inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, _view->canvas->registrations());
    auto next = compose(std::move(content), now);
    _view = std::move(next);
    _now = now;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::respond(std::string_view event, std::uint32_t now) {
    using enum ScriptKind;
    std::optional<std::string> reveal;
    const std::array<ScriptValue, 2> args{_viewState, std::string(event)};
    auto choice = handleView(content(*_view), _target, args, {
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
    if (reveal) {
        _view->canvas->startCaptionReveal(*reveal, now, now);
        _titleReveal = Reveal{std::move(*reveal), now};
    }
    _viewState = std::move(choice.state);
    return {};
}

void GatewayDeviceWindow::updateSensorAppearance(Presentation &view, std::optional<std::int32_t> proximity) {
    using enum ScriptKind;
    std::optional<Rgb> fill;
    std::string tooltip;
    const std::array<ScriptValue, 3> args{
        _viewState, std::string(proximity ? "proximity" : "initial"), std::int64_t(proximity.value_or(0))
    };
    const auto result = content(view).invokeView(_target, "handle", args, {
        {"appearance", {Integer, String}, Nil, [&](auto values) -> ScriptValue {
            if (fill) throw std::runtime_error("Expected one Motion Sensor appearance");
            fill = ViewArguments::packedColor(values[0]);
            tooltip = ViewArguments::string(values[1]);
            return {};
        }}
    });
    if (result != _viewState || !fill) throw std::runtime_error("Invalid Motion Sensor appearance");
    view.canvas->setRegionAppearance(view.canvas->registrations().front()->id(), *fill, tooltip);
}
void GatewayDeviceWindow::updateAppearance(std::uint32_t now) {
    _now = now;
    _view->canvas->update(now);
    if (!_sensor) return;
    const auto next = _session.gatewayDevice(_task)->proximity;
    if (_proximity.value_or(0) == next) return;
    updateSensorAppearance(*_view, next);
    _proximity = next;
}

void GatewayDeviceWindow::serviceUpdate(std::uint32_t now, bool blocked) {
    if (!active()) return;
    updateAppearance(now);
    if (blocked) return;

    if (const auto intent = std::exchange(*_view->intent, {})) {
        _replacementPending = false;
        const auto request = respond(*intent == Intent::Confirm ? "confirm" : "cancel", now);
        if (request == Request::Close) {
            _commands.close();
            return;
        }
        _replacementPending = request == Request::Replace;
    }

    if (!std::exchange(_replacementPending, false)) return;
    switch (_commands.replace()) {
    case ReplacementResult::Deferred:
        _replacementPending = true;
        return;
    case ReplacementResult::Applied:
        return;
    case ReplacementResult::Unavailable:
        if (respond("device-unavailable", now) == Request::Close) _commands.close();
        return;
    }
}

void GatewayDeviceWindow::raise() {
    _buttons.raiseGroup(_view->canvas->registrations());
}

void GatewayDeviceWindow::draw() {
    if (active()) _view->canvas->draw();
}
} // namespace HackerElite
