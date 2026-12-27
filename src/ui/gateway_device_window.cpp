// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_device_window.h"
#include "app/view_arguments.h"
#include "content/view_action.h"
#include "game/game_session.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view, 3> controlRoles{"title", "confirm", "cancel"};

template<std::size_t Size>
std::size_t roleIndex(const std::array<std::string_view, Size> &roles, const ScriptValue &value) {
    const auto match = std::ranges::find(roles, ViewArguments::string(value));
    if (match == roles.end()) throw std::runtime_error("Unknown Gateway confirmation role");
    return static_cast<std::size_t>(match - roles.begin());
}
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
    GameSession &session, TaskHandle task, bool localized, std::string target)
    : _renderer(renderer), _data(data), _content(content), _locale(std::move(locale)), _fonts(fonts),
      _session(session), _task(task), _target(std::move(target)), _reference(!localized && _locale == "en"),
      _controls(data, content.catalogs(), fonts, _locale, localized, {&buttons, &messages}),
      _backgrounds(renderer, theme), _text(renderer, fonts, theme), _titleReveal(data) {
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _sensor = device->kind == GatewaySecurityDevice::MotionSensor;
    _viewState = _content.invokeView(_target, "open", {}, {});
    if (_viewState.empty() || _viewState.size() > 256)
        throw std::runtime_error("Invalid Gateway device view state");

    if (_sensor) {
        composeSensor();
        bind(*_controls.registrations().front(), Intent::Cancel);
    } else {
        composeConfirmation();
    }
    _session.setGatewayDeviceVisible(task, true);
}

GatewayDeviceWindow::~GatewayDeviceWindow() { _session.setGatewayDeviceVisible(_task, false); }

bool GatewayDeviceWindow::active() const {
    return _session.gatewayDevice(_task) &&
           std::ranges::all_of(_controls.registrations(), [this](const auto &button) {
               return _controls.buttons().contains(button);
           });
}

void GatewayDeviceWindow::bind(Button &button, Intent action) {
    button.on(PointerAction::Up, [intent = std::weak_ptr(_intent), action](Button &) {
        if (auto request = intent.lock()) *request = action;
    });
}

void GatewayDeviceWindow::composeConfirmation() {
    using enum ScriptKind;
    struct Control {
        SDL_Rect bounds;
        CatalogSelection label;
        std::string tooltip;
    };
    std::array<std::optional<Control>, controlRoles.size()> controls;
    const std::array<ScriptValue, 1> args{_viewState};
    const auto message = [&](const ScriptValue &value) {
        return _content.viewText(_target, _locale, ViewArguments::string(value));
    };
    const auto result = _content.invokeView(_target, "compose", args, {
        {"control", {String, Integer, Integer, Integer, Integer, String, String}, Nil, [&](auto values) -> ScriptValue {
            auto &control = controls[roleIndex(controlRoles, values[0])];
            if (control) throw std::runtime_error("Duplicate Gateway confirmation control");
            auto tip = ViewArguments::string(values[6]).empty() ? std::string{} : message(values[6]).message.text;
            _controls.buttons().validateTooltip(tip);
            control = Control{ViewArguments::region(values.subspan(1)), message(values[5]), std::move(tip)};
            return {};
        }},
        {"reveal", {String, String, Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto &key = ViewArguments::string(values[0]);
            if (key.empty() || key.size() > 256 || _confirmationTitles.contains(key))
                throw std::runtime_error("Invalid Gateway confirmation reveal key");
            auto text = message(values[1]);
            const auto count = TextBuffer(_data, text.message.text).graphemes();
            const auto rate = ViewArguments::number(values[2], 1, 60000);
            const auto duration = std::uint64_t(count) * rate;
            if (count > 65536 || duration > std::numeric_limits<std::int32_t>::max())
                throw std::runtime_error("Gateway confirmation reveal is too long");
            _confirmationTitles.emplace(key, TitleReveal{std::move(text), static_cast<std::uint32_t>(duration)});
            return {};
        }}
    });
    const auto present = [](const auto &value) { return value.has_value(); };
    if (result != "window" || !std::ranges::all_of(controls, present))
        throw std::runtime_error("Incomplete Gateway confirmation layout");

    constexpr std::array ids{"gatenuke_title ", "gatenuke_yes ", "gatenuke_no "};
    const auto instance = std::to_string(_task.instance);
    for (const auto &entry : _confirmationTitles)
        (void)prepareRemoteText(_data, _fonts, entry.second.label, RemoteTextStyle::Button,
                                controls.front()->bounds, _reference);
    for (std::size_t i = 0; i < controls.size(); ++i) {
        auto &control = *controls[i];
        _labels[i] = prepareRemoteText(_data, _fonts, control.label, RemoteTextStyle::Button, control.bounds, _reference);
        auto button = _controls.add(ids[i] + instance, control.bounds);
        button->caption = _labels[i].text;
        button->tooltip = std::move(control.tooltip);
        if (i == 0) {
            button->on(PointerAction::Up, {});
            button->on(PointerAction::Down, {});
        } else {
            bind(*button, i == 1 ? Intent::Confirm : Intent::Cancel);
        }
    }
}

std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::respond(std::string_view event, std::uint32_t now) {
    using enum ScriptKind;
    const TitleReveal *reveal = nullptr;
    const std::array<ScriptValue, 2> args{_viewState, std::string(event)};
    auto choice = handleView(_content, _target, args, {
        {"reveal_title", {String}, Nil, [&](auto values) -> ScriptValue {
            const auto found = _confirmationTitles.find(ViewArguments::string(values[0]));
            if (reveal || found == _confirmationTitles.end())
                throw std::runtime_error("Invalid Gateway confirmation title request");
            reveal = &found->second;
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
        _titleReveal.start(reveal->label.message.text, now, reveal->duration);
        _revealing = reveal;
    }
    _viewState = std::move(choice.state);
    return {};
}

void GatewayDeviceWindow::composeSensor() {
    using enum ScriptKind;
    std::optional<SDL_Rect> bounds;
    const std::array<ScriptValue, 1> args{_viewState};
    const auto result = _content.invokeView(_target, "compose", args, {
        {"indicator", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](auto values) -> ScriptValue {
            if (bounds) throw std::runtime_error("Expected one Motion Sensor indicator");
            bounds = ViewArguments::region(values);
            _sensorOutline = ViewArguments::packedColor(values[4]);
            return {};
        }}
    });
    if (result != "window" || !bounds) throw std::runtime_error("Incomplete Motion Sensor layout");
    _controls.add("motionsensor_main " + std::to_string(_task.instance), *bounds);
    updateSensorAppearance("initial", _proximity);
}
void GatewayDeviceWindow::updateSensorAppearance(std::string_view phase, std::int32_t proximity) {
    using enum ScriptKind;
    std::optional<Rgb> fill;
    std::string tooltip;
    const std::array<ScriptValue, 3> args{_viewState, std::string(phase), std::int64_t(proximity)};
    const auto result = _content.invokeView(_target, "handle", args, {
        {"appearance", {Integer, String}, Nil, [&](auto values) -> ScriptValue {
            if (fill) throw std::runtime_error("Expected one Motion Sensor appearance");
            fill = ViewArguments::packedColor(values[0]);
            tooltip = _content.viewText(_target, _locale, ViewArguments::string(values[1])).message.text;
            _controls.buttons().validateTooltip(tooltip);
            return {};
        }}
    });
    if (result != _viewState || !fill) throw std::runtime_error("Invalid Motion Sensor appearance");
    _sensorColor = *fill;
    _controls.registrations().front()->tooltip = std::move(tooltip);
}
void GatewayDeviceWindow::update(std::uint32_t now) {
    if (!_sensor) {
        if (!_titleReveal.active()) return;
        _titleReveal.update(now);
        if (_titleReveal.text() == _labels.front().text) return;
        auto current = _revealing->label;
        current.message.text = _titleReveal.text();
        auto &control = *_controls.registrations().front();
        auto next = prepareRemoteText(_data, _fonts, current, RemoteTextStyle::Button, control.bounds, _reference);
        control.caption = next.text;
        _labels.front() = std::move(next);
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
        if (_sensor) return Request::Close;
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
    for (const auto &control : _controls.registrations())
        _controls.buttons().bringToFront(control->id());
}
void GatewayDeviceWindow::draw() {
    if (!active()) return;
    const auto &controls = _controls.registrations();
    if (_sensor) {
        const auto &bounds = controls.front()->bounds;
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_SetRenderDrawColor(&_renderer, _sensorColor.r, _sensorColor.g, _sensorColor.b, 255));
        check(SDL_RenderFillRect(&_renderer, &area));
        if (_controls.buttons().state(controls.front()) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(&_renderer, _sensorOutline.r, _sensorOutline.g, _sensorOutline.b, 255));
            check(SDL_RenderRect(&_renderer, &area));
        }
        return;
    }
    for (std::size_t i = 0; i < controls.size(); ++i) {
        _backgrounds.button(controls[i]->bounds, _controls.buttons().state(controls[i]));
        _text.draw(_labels[i]);
    }
}
} // namespace HackerElite
