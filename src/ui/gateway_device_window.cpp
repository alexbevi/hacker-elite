// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_device_window.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view sensorView = "hacker-elite:motion-sensor-window";
constexpr std::array confirmationBounds{SDL_Rect{40, 20, 107, 15}, SDL_Rect{20, 20, 20, 15},
                                        SDL_Rect{147, 20, 20, 15}};
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
    GameSession &session, TaskHandle task, bool localized)
    : _renderer(renderer), _data(data), _content(content), _locale(std::move(locale)), _fonts(fonts),
      _session(session), _task(task), _reference(!localized && _locale == "en"),
      _controls(data, content.catalogs(), fonts, _locale, localized, {&buttons, &messages}),
      _backgrounds(renderer, theme), _text(renderer, fonts, theme), _titleReveal(data) {
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _sensor = device->kind == GatewaySecurityDevice::MotionSensor;
    const auto id = std::to_string(task.instance);
    const auto bind = [&](Button &button, Request action) {
        button.on(PointerAction::Up, [intent = std::weak_ptr(_intent), action](Button &) {
            if (auto request = intent.lock()) *request = action;
        });
    };
    if (_sensor) {
        composeSensor();
        bind(*_controls.registrations().front(), Request::Close);
    } else {
        constexpr std::array ids{"gatenuke_title ", "gatenuke_yes ", "gatenuke_no "};
        constexpr std::array keys{"destroy.title", "destroy.yes", "destroy.no"};
        for (std::size_t i = 0; i < keys.size(); ++i) {
            _labels[i] = label(keys[i], confirmationBounds[i]);
            auto button = _controls.add(ids[i] + id, confirmationBounds[i]);
            button->caption = _labels[i].text;
            if (i == 0) {
                button->on(PointerAction::Up, {});
                button->on(PointerAction::Down, {});
            } else {
                button->tooltip = caption(std::string(keys[i]) + ".tooltip").message.text;
                buttons.validateTooltip(button->tooltip);
                bind(*button, i == 1 ? Request::Confirm : Request::Close);
            }
        }
        (void)label("destroy.confirm", confirmationBounds.front());
        (void)label("destroy.missing", confirmationBounds.front());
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

CatalogSelection GatewayDeviceWindow::caption(std::string_view key) const {
    return _content.catalogs().lookup(_locale, "hacker-elite:gateway.devices.ui." + std::string(key));
}
RemoteText GatewayDeviceWindow::label(std::string_view key, SDL_Rect bounds) const {
    return prepareRemoteText(_data, _fonts, caption(key), RemoteTextStyle::Button, bounds, _reference);
}
void GatewayDeviceWindow::revealTitle(std::string_view key, std::uint32_t now) {
    auto target = caption(key);
    const auto count = TextBuffer(_data, target.message.text).graphemes();
    if (count > 65536) throw std::runtime_error("Gateway confirmation is too long");
    _titleReveal.start(target.message.text, now, static_cast<std::uint32_t>(count) * 50);
    _nextTitle = std::move(target);
}
void GatewayDeviceWindow::arm(std::uint32_t now) {
    revealTitle("destroy.confirm", now);
    _phase = Phase::Armed;
}
void GatewayDeviceWindow::showMissingDevice(std::uint32_t now) {
    revealTitle("destroy.missing", now);
    _phase = Phase::Missing;
}
void GatewayDeviceWindow::composeSensor() {
    using enum ScriptKind;
    _sensorState = _content.invokeView(sensorView, "open", {}, {});
    if (_sensorState.empty() || _sensorState.size() > 256)
        throw std::runtime_error("Invalid Motion Sensor view state");

    std::optional<SDL_Rect> bounds;
    const std::array<ScriptValue, 1> args{_sensorState};
    const auto result = _content.invokeView(sensorView, "compose", args, {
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
    const std::array<ScriptValue, 3> args{_sensorState, std::string(phase), std::int64_t(proximity)};
    const auto result = _content.invokeView(sensorView, "handle", args, {
        {"appearance", {Integer, String}, Nil, [&](auto values) -> ScriptValue {
            if (fill) throw std::runtime_error("Expected one Motion Sensor appearance");
            fill = ViewArguments::packedColor(values[0]);
            tooltip = _content.viewText(sensorView, _locale, ViewArguments::string(values[1])).message.text;
            _controls.buttons().validateTooltip(tooltip);
            return {};
        }}
    });
    if (result != _sensorState || !fill) throw std::runtime_error("Invalid Motion Sensor appearance");
    _sensorColor = *fill;
    _controls.registrations().front()->tooltip = std::move(tooltip);
}
void GatewayDeviceWindow::update(std::uint32_t now) {
    if (!_sensor) {
        if (!_titleReveal.active()) return;
        _titleReveal.update(now);
        if (_titleReveal.text() == _labels.front().text) return;
        auto current = *_nextTitle;
        current.message.text = _titleReveal.text();
        auto next = prepareRemoteText(_data, _fonts, current, RemoteTextStyle::Button, confirmationBounds.front(), _reference);
        _controls.registrations().front()->caption = next.text;
        _labels.front() = std::move(next);
        return;
    }
    const auto next = _session.gatewayDevice(_task)->proximity;
    if (_proximity == next) return;
    _proximity = next;
    updateSensorAppearance("proximity", next);
}
std::optional<GatewayDeviceWindow::Request> GatewayDeviceWindow::takeRequest(bool canDestruct) {
    if (!canDestruct && armed() && *_intent == Request::Confirm) return {};
    const auto request = std::exchange(*_intent, {});
    if (request == Request::Confirm && _phase == Phase::Missing) return Request::Close;
    return request;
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
        _backgrounds.button(confirmationBounds[i], _controls.buttons().state(controls[i]));
        _text.draw(_labels[i]);
    }
}
} // namespace HackerElite
