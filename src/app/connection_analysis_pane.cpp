// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/connection_analysis_pane.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{724, 192, 292, 310};
constexpr SDL_Rect heading{731, 199, 278, 20};
constexpr SDL_Rect gateway{772, 233, 234, 24};
constexpr SDL_Rect remote{732, 425, 220, 24};
constexpr SDL_Rect notice{732, 348, 276, 22};
constexpr SDL_Rect gatewayIcon{740, 227, 30, 30};
constexpr SDL_Rect remoteIcon{961, 418, 30, 30};
constexpr int systemLimit = 3;
constexpr int routeY = 318;
constexpr SDL_Rect hiddenBounds{-1, -1, 0, 0};
constexpr std::array bounds{panel, heading, gateway, remote, hiddenBounds, hiddenBounds, hiddenBounds};
constexpr std::array ids{"localint_background", "analysis_close", "analysis_gateway", "analysis_remote",
                         "analysis_system 0", "analysis_system 1", "analysis_system 2"};
constexpr std::array types{"unknown", "proxy", "firewall", "encrypter", "monitor"};

int systemX(std::size_t index, std::size_t count) {
    constexpr int spacing = 90;
    return panel.x + panel.w / 2 + (int(index) * 2 - (int(count) - 1)) * spacing / 2;
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void stroke(SDL_Renderer &renderer, Rgb color) {
    check(SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255));
}
SDL_FRect frame(SDL_Rect bounds) {
    return {float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
}
void endpoint(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds, SDL_Rect icon, Rgb ink) {
    backgrounds.button(icon, ButtonState::Normal);
    stroke(renderer, ink);
    const float x = icon.x, y = icon.y;
    const SDL_FRect display{x + 7, y + 7, 16, 11};
    check(SDL_RenderRect(&renderer, &display));
    check(SDL_RenderLine(&renderer, x + 11, y + 21, x + 18, y + 21));
}
void dottedLine(SDL_Renderer &renderer, int x1, int y1, int x2, int y2) {
    if (x1 == x2) {
        for (int y = y1; y < y2; y += 6)
            check(SDL_RenderLine(&renderer, float(x1), float(y), float(x1), float(y + 2)));
    } else {
        for (int x = x1; x < x2; x += 6)
            check(SDL_RenderLine(&renderer, float(x), float(y1), float(x + 2), float(y1)));
    }
}
}

ConnectionAnalysisPane::ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                               ButtonManager &buttons, const MessageBox &messages,
                                               GameSession &session, std::uint32_t now)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _backgrounds(renderer, shared.assets->theme),
      _painter(renderer, shared.assets->fonts, shared.assets->theme),
      _routeInk(shared.assets->theme.color("PanelBorder").rgb()), _gateway(text("gateway", gateway)),
      _closeLabel(text("title", heading)) {
    for (std::size_t i = 0; i < ids.size(); ++i)
        _controls[i] = buttons.add(ids[i], bounds[i]);
    _controls[1]->caption = _closeLabel.text;
    _controls[1]->tooltip = shared.content->catalogs().lookup(shared.locale,
        "org.hackerelite.base:desktop.connection-analysis.close-tooltip").message.text;
    buttons.validateTooltip(_controls[1]->tooltip);
    _controls[1]->on(PointerAction::Up, [this, &messages](Button &) {
        if (!messages.visible())
            _close = true;
    });
    _controls[2]->caption = _gateway.text;
    update(session, now);
}
ConnectionAnalysisPane::~ConnectionAnalysisPane() {
    for (const auto &control : _controls)
        _buttons.remove(control);
}
CatalogSelection ConnectionAnalysisPane::catalog(std::string_view key, const MessageArguments &arguments) const {
    const auto id = "org.hackerelite.base:desktop.connection-analysis." + std::string(key);
    const auto &catalogs = _shared.content->catalogs();
    return arguments.empty() ? catalogs.lookup(_shared.locale, id) : catalogs.format(_shared.locale, id, arguments);
}
RemoteText ConnectionAnalysisPane::text(std::string_view key, SDL_Rect bounds, const MessageArguments &arguments) const {
    return prepareRemoteText(_shared.data, _shared.assets->fonts, catalog(key, arguments), RemoteTextStyle::ClippedText,
                             bounds, !_shared.localized && _shared.locale == "en");
}
void ConnectionAnalysisPane::publish(std::string_view target, std::string_view name,
                                     std::span<const SecuritySystemState> systems, bool available, bool revealed) {
    std::array<RemoteText, 4> next{};
    std::array<SDL_Rect, systemLimit> badgeRegions{hiddenBounds, hiddenBounds, hiddenBounds};
    std::array<std::string, systemLimit> tips;
    next[0] = target.empty() ? text("disconnected", remote) : text("remote", remote, {{"host", std::string(name)}});
    if (!available && !target.empty())
        next[1] = text("unavailable", notice);
    else if (available && systems.empty())
        next[1] = text("no-systems", notice);
    for (std::size_t i = 0; i < systems.size(); ++i) {
        const int x = systemX(i, systems.size());
        const SDL_Rect label{x - 43, routeY + 23, 86, 18};
        badgeRegions[i] = {x - 43, routeY - 15, 86, 56};
        if (!revealed) {
            next[i + 1] = text("scanning", label);
            continue;
        }
        const auto &system = systems[i];
        const auto type = system.type >= 0 && std::size_t(system.type) < types.size()
            ? types[system.type] : types.front();
        next[i + 1] = text(type, label);
        const auto status = system.bypassed ? "bypassed" : system.enabled ? "active" : "disabled";
        tips[i] = catalog(status, {{"system", next[i + 1].text}}).message.text;
        _buttons.validateTooltip(tips[i]);
    }
    _controls[3]->caption = next[0].text;
    for (std::size_t i = 0; i < badgeRegions.size(); ++i) {
        auto &control = _controls[i + 4];
        control->caption = next[i + 1].text;
        control->bounds = badgeRegions[i];
        control->tooltip = std::move(tips[i]);
    }
    _details = std::move(next);
    std::ranges::copy(systems, _systems.begin());
    _count = systems.size();
    _target = target;
    _available = available;
    _revealed = revealed;
    _initialized = true;
}
void ConnectionAnalysisPane::update(GameSession &session, std::uint32_t now) {
    const auto &state = *session.state();
    const auto target = state.connected && !state.route.empty() ? std::string_view(state.route.back()) : std::string_view{};
    const auto *security = target.empty() ? nullptr : session.securityComputer();
    const bool available = security && security->systems.size() <= systemLimit;
    const bool changed = !_initialized || _target != target || _available != available;
    if (const auto *binding = target.empty() ? nullptr : session.security(); binding && binding->progress.monitor == 2)
        _monitored = binding->progress.flagged;
    else
        _monitored = -1;
    if (!changed && (!available || now - _refreshAt >= 0x80000000u))
        return;

    const std::span<const SecuritySystemState> systems = available ? std::span<const SecuritySystemState>(security->systems)
                                                                   : std::span<const SecuritySystemState>{};
    const bool revealed = !changed;
    if (changed || !_revealed || !std::ranges::equal(systems, std::span(_systems).first(_count))) {
        const auto *computer = state.computerAt(target);
        const auto *host = state.findHost(target);
        const auto name = computer && !computer->name.empty() ? computer->name
                          : host ? formatSessionText(*_shared.content, _shared.locale, host->name)
                                 : std::string(target);
        publish(target, name, systems, available, revealed);
    }
    _refreshAt = now + 4000 - now % 1000;
}
bool ConnectionAnalysisPane::scanning() const { return _available && _count && !_revealed; }
bool ConnectionAnalysisPane::takeCloseRequest() { return std::exchange(_close, false); }
void ConnectionAnalysisPane::draw() {
    _backgrounds.panel(panel);
    stroke(_renderer, _routeInk);
    const auto border = frame(panel);
    check(SDL_RenderRect(&_renderer, &border));
    _backgrounds.button(heading, _buttons.state(_controls[1]));
    _painter.draw(_closeLabel);
    _painter.draw(_gateway);
    endpoint(_renderer, _backgrounds, gatewayIcon, _routeInk);
    if (!_target.empty()) {
        endpoint(_renderer, _backgrounds, remoteIcon, _routeInk);
        stroke(_renderer, {164, 196, 247});
        const int from = gatewayIcon.x + gatewayIcon.w / 2;
        const int to = remoteIcon.x + remoteIcon.w / 2;
        dottedLine(_renderer, from, gatewayIcon.y + gatewayIcon.h, from, routeY);
        dottedLine(_renderer, from, routeY, to, routeY);
        dottedLine(_renderer, to, routeY, to, remoteIcon.y);
    }
    for (std::size_t i = 0; i < _count; ++i) {
        const int x = systemX(i, _count);
        const SDL_Rect icon{x - 14, routeY - 14, 28, 28};
        _backgrounds.panel(icon);
        const auto &system = _systems[i];
        const bool active = _revealed && system.enabled && !system.bypassed;
        const Rgb ink = active ? Rgb{131, 203, 255} : Rgb{147, 158, 187};
        stroke(_renderer, ink);
        const SDL_FPoint diamond[]{{float(x), routeY - 8}, {float(x + 8), routeY}, {float(x), routeY + 8},
                                   {float(x - 8), routeY}, {float(x), routeY - 8}};
        check(SDL_RenderLines(&_renderer, diamond, std::size(diamond)));
        if (active) {
            const SDL_FRect core{float(x - 2), routeY - 2, 5, 5};
            check(SDL_RenderFillRect(&_renderer, &core));
        } else if (_revealed) {
            check(SDL_RenderLine(&_renderer, float(x - 4), routeY + 4, float(x + 4), routeY - 4));
        }
        if (int(i) == _monitored) {
            stroke(_renderer, {233, 115, 82});
            const auto outline = frame(icon);
            check(SDL_RenderRect(&_renderer, &outline));
        }
    }
    for (const auto &detail : _details)
        if (!detail.text.empty())
            _painter.draw(detail);
}
}
