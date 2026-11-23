// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/security_bypass_window.h"
#include "resources/resources.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array offsets{SDL_Rect{0, 0, 32, 32}, SDL_Rect{1, 1, 12, 12}, SDL_Rect{19, 1, 12, 12},
                             SDL_Rect{1, 19, 12, 12}, SDL_Rect{19, 19, 12, 12}};
constexpr std::array ids{"sbypass_main ", "sbypass_pause ", "sbypass_close ", "sbypass_title ", "sbypass_status "};
}

SecurityBypassWindow::SecurityBypassWindow(SDL_Renderer &renderer, const Resources &resources,
                                          const CatalogSet &catalogs, std::string_view locale, ButtonManager &buttons,
                                          const MessageBox &messages, GameSession &session, TaskHandle task)
    : _buttons(buttons), _session(session), _task(task) {
    const auto *device = session.securityBypass(task);
    if (!device)
        throw std::logic_error("Security bypass window requires a current task");
    const auto load = [&](std::string_view name) {
        const auto path = "graphics/" + std::string(name) + ".tif";
        return std::make_unique<ImageTexture>(renderer, decodeTiff(resources.read(path), path));
    };
    _background = load("software/proxybypass");
    _badge = load("software/proxy");
    _green = load("software/greenlight");
    _red = load("software/redlight");
    constexpr std::array suffixes{"", "_h", "_c"};
    for (std::size_t i = 0; i < suffixes.size(); ++i) {
        _pause[i] = load("software/pause" + std::string(suffixes[i]));
        _close[i] = load("close" + std::string(suffixes[i]));
    }

    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto instance = std::to_string(task.instance);
    for (std::size_t i = 0; i < ids.size(); ++i)
        _controls[i] = buttons.add(std::string(ids[i]) + instance, offsets[i]);
    const std::string_view kind = device->kind == 1 ? "proxy" : device->kind == 2 ? "firewall" : "monitor";
    const auto program = catalogs.lookup(locale, "org.hackerelite.base:software.market.product." +
                                                   std::string(kind) + "-bypass.name").message.text;
    constexpr std::array keys{"select", "pause", "close"};
    constexpr std::array requests{Request::Select, Request::Pause, Request::Close};
    for (std::size_t i = 0; i < keys.size(); ++i) {
        auto &button = *_controls[i];
        button.tooltip = catalogs.format(locale, "org.hackerelite.base:desktop.security-bypass." + std::string(keys[i]),
                                         {{"program", program}}).message.text;
        buttons.validateTooltip(button.tooltip);
        button.on(PointerAction::Up, [this, &messages, request = requests[i]](Button &) {
            if (!messages.visible() && active()) _request = request;
        });
    }
    position(_origin);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}

SecurityBypassWindow::~SecurityBypassWindow() {
    for (const auto &button : _controls) _buttons.remove(button);
}

bool SecurityBypassWindow::active() const {
    return _session.securityBypass(_task) && std::ranges::all_of(_controls,
        [&](const auto &button) { return _buttons.contains(button); });
}

std::optional<SecurityBypassWindow::Request> SecurityBypassWindow::takeRequest() {
    return std::exchange(_request, {});
}

void SecurityBypassWindow::position(SDL_Point origin) {
    _origin = origin;
    for (std::size_t i = 0; i < offsets.size(); ++i) {
        _controls[i]->bounds = {origin.x + offsets[i].x, origin.y + offsets[i].y, offsets[i].w, offsets[i].h};
    }
}

void SecurityBypassWindow::anchor(SDL_Rect device, std::uint32_t now) {
    _from = _origin;
    _to = {device.x, device.y + device.h - offsets.front().h};
    _started = now;
    _moving = true;
}

void SecurityBypassWindow::update(std::uint32_t now, bool analysisVisible) {
    const auto *state = _session.securityBypass(_task);
    const bool following = _session.state()->speed && _session.tasks()->selected() == _task;
    _visible = analysisVisible || following || state->phase == SecurityBypassPhase::Idle;
    if (!_visible) {
        for (const auto &button : _controls) button->bounds = {-1, -1, 0, 0};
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
    for (const auto &button : _controls) _buttons.bringToFront(button->id());
}

void SecurityBypassWindow::draw() {
    if (!_visible || !active()) return;
    const auto paint = [&](const ImageTexture &image, std::size_t index) {
        const auto rect = _controls[index]->bounds;
        image.draw(rect.x, rect.y, rect.w, rect.h, ImageDrawMode::Blend);
    };
    paint(*_background, 0);
    paint(*_pause[static_cast<std::size_t>(_buttons.state(_controls[1]))], 1);
    paint(*_close[static_cast<std::size_t>(_buttons.state(_controls[2]))], 2);
    paint(*_badge, 3);
    paint(_session.securityBypass(_task)->effective ? *_green : *_red, 4);
}
}
