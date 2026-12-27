// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_device_window.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view sensorView = "hacker-elite:motion-sensor-window";
constexpr std::string_view confirmationView = "hacker-elite:gateway-confirmation-window";
constexpr std::array<std::string_view, 3> controlRoles{"title", "confirm", "cancel"};
constexpr std::array<std::string_view, 2> revealRoles{"armed", "missing"};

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
    GameSession &session, TaskHandle task, bool localized)
    : _renderer(renderer), _data(data), _content(content), _locale(std::move(locale)), _fonts(fonts),
      _session(session), _task(task), _reference(!localized && _locale == "en"),
      _controls(data, content.catalogs(), fonts, _locale, localized, {&buttons, &messages}),
      _backgrounds(renderer, theme), _text(renderer, fonts, theme), _titleReveal(data) {
    const auto *device = session.gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    _sensor = device->kind == GatewaySecurityDevice::MotionSensor;
    if (_sensor) {
        composeSensor();
        bind(*_controls.registrations().front(), Request::Close);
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

std::string GatewayDeviceWindow::openView(std::string_view view) const {
    auto state = _content.invokeView(view, "open", {}, {});
    if (state.empty() || state.size() > 256)
        throw std::runtime_error("Invalid Gateway device view state");
    return state;
}

void GatewayDeviceWindow::bind(Button &button, Request action) {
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
    std::array<std::optional<TitleReveal>, revealRoles.size()> titles;
    const std::array<ScriptValue, 1> args{openView(confirmationView)};
    const auto message = [&](const ScriptValue &value) {
        return _content.viewText(confirmationView, _locale, ViewArguments::string(value));
    };
    const auto result = _content.invokeView(confirmationView, "compose", args, {
        {"control", {String, Integer, Integer, Integer, Integer, String, String}, Nil, [&](auto values) -> ScriptValue {
            auto &control = controls[roleIndex(controlRoles, values[0])];
            if (control) throw std::runtime_error("Duplicate Gateway confirmation control");
            auto tip = ViewArguments::string(values[6]).empty() ? std::string{} : message(values[6]).message.text;
            _controls.buttons().validateTooltip(tip);
            control = Control{ViewArguments::region(values.subspan(1)), message(values[5]), std::move(tip)};
            return {};
        }},
        {"reveal", {String, String, Integer}, Nil, [&](auto values) -> ScriptValue {
            auto &title = titles[roleIndex(revealRoles, values[0])];
            if (title) throw std::runtime_error("Duplicate Gateway confirmation reveal");
            auto text = message(values[1]);
            const auto count = TextBuffer(_data, text.message.text).graphemes();
            const auto rate = ViewArguments::number(values[2], 1, 60000);
            const auto duration = std::uint64_t(count) * rate;
            if (count > 65536 || duration > std::numeric_limits<std::int32_t>::max())
                throw std::runtime_error("Gateway confirmation reveal is too long");
            title = TitleReveal{std::move(text), static_cast<std::uint32_t>(duration)};
            return {};
        }}
    });
    const auto present = [](const auto &value) { return value.has_value(); };
    if (result != "window" || !std::ranges::all_of(controls, present) || !std::ranges::all_of(titles, present))
        throw std::runtime_error("Incomplete Gateway confirmation layout");

    constexpr std::array ids{"gatenuke_title ", "gatenuke_yes ", "gatenuke_no "};
    const auto instance = std::to_string(_task.instance);
    for (std::size_t i = 0; i < titles.size(); ++i) {
        (void)prepareRemoteText(_data, _fonts, titles[i]->label, RemoteTextStyle::Button,
                                controls.front()->bounds, _reference);
        _confirmationTitles[i] = std::move(*titles[i]);
    }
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
            bind(*button, i == 1 ? Request::Confirm : Request::Close);
        }
    }
}

const GatewayDeviceWindow::TitleReveal &GatewayDeviceWindow::titleFor(Phase phase) const {
    return _confirmationTitles[phase == Phase::Armed ? 0 : 1];
}
void GatewayDeviceWindow::revealTitle(Phase phase, std::uint32_t now) {
    const auto &title = titleFor(phase);
    _titleReveal.start(title.label.message.text, now, title.duration);
    _phase = phase;
}
void GatewayDeviceWindow::arm(std::uint32_t now) {
    revealTitle(Phase::Armed, now);
}
void GatewayDeviceWindow::showMissingDevice(std::uint32_t now) {
    revealTitle(Phase::Missing, now);
}
void GatewayDeviceWindow::composeSensor() {
    using enum ScriptKind;
    _sensorState = openView(sensorView);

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
        auto current = titleFor(_phase).label;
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
        _backgrounds.button(controls[i]->bounds, _controls.buttons().state(controls[i]));
        _text.draw(_labels[i]);
    }
}
} // namespace HackerElite
