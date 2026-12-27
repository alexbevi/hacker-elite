// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_device_window.h"
#include "game/game_session.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect sensorBounds{280, 20, 40, 5};
constexpr std::array confirmationBounds{SDL_Rect{40, 20, 107, 15}, SDL_Rect{20, 20, 20, 15},
                                        SDL_Rect{147, 20, 20, 15}};
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
}

GatewayDeviceWindow::GatewayDeviceWindow(SDL_Renderer &renderer, const IcuData &data, const CatalogSet &catalogs,
    std::string locale, const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
    GameSession &session, TaskHandle task, bool localized)
    : _renderer(renderer), _data(data), _catalogs(catalogs), _locale(std::move(locale)), _fonts(fonts),
      _session(session), _task(task), _reference(!localized && _locale == "en"),
      _controls(data, catalogs, fonts, _locale, localized, {&buttons, &messages}),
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
        auto button = _controls.add("motionsensor_main " + id, sensorBounds);
        setSensorTooltip("sensor.tooltip");
        bind(*button, Request::Close);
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
    return _catalogs.lookup(_locale, "hacker-elite:gateway.devices.ui." + std::string(key));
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
void GatewayDeviceWindow::setSensorTooltip(std::string_view key) {
    auto tip = caption(key).message.text;
    _controls.buttons().validateTooltip(tip);
    _controls.registrations().front()->tooltip = std::move(tip);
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
    constexpr std::array tips{"sensor.clear", "sensor.one", "sensor.several", "sensor.many"};
    setSensorTooltip(tips[std::clamp(next, 0, 3)]);
    _proximity = next;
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
        constexpr std::array colors{Rgb{51, 51, 51}, Rgb{230, 230, 51}, Rgb{255, 77, 77}};
        const auto color = colors[std::clamp(_proximity, 0, 2)];
        const SDL_FRect area{sensorBounds.x, sensorBounds.y, sensorBounds.w, sensorBounds.h};
        check(SDL_SetRenderDrawColor(&_renderer, color.r, color.g, color.b, 255));
        check(SDL_RenderFillRect(&_renderer, &area));
        if (_controls.buttons().state(controls.front()) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(&_renderer, 255, 255, 255, 255));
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
