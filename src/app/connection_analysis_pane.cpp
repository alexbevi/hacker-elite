// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/connection_analysis_pane.h"
#include "game/security_system_text.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <cstdlib>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{724, 192, 292, 386};
constexpr SDL_Rect heading{731, 199, 278, 20};
constexpr SDL_Rect gateway{796, 235, 210, 24};
constexpr SDL_Rect remote{735, 457, 211, 30};
constexpr SDL_Rect notice{735, 385, 269, 22};
constexpr SDL_Rect gatewayIcon{746, 227, 40, 40};
constexpr SDL_Rect remoteIcon{954, 452, 40, 40};
constexpr int systemLimit = 3;
constexpr int routeY = 345;
constexpr SDL_Rect hiddenBounds{-1, -1, 0, 0};
constexpr std::array bounds{panel, heading, gatewayIcon, remoteIcon, hiddenBounds, hiddenBounds, hiddenBounds};
constexpr std::array ids{"localint_background", "analysis_close", "analysis_gateway", "analysis_remote",
                         "analysis_system 0", "analysis_system 1", "analysis_system 2"};

SDL_Rect systemIcon(std::size_t index, std::size_t count) {
    constexpr int spacing = 82;
    const int center = panel.x + panel.w / 2 + (int(index) * 2 - (int(count) - 1)) * spacing / 2;
    return {center - 16, routeY - 16, 32, 32};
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
void clearIconBorder(Image &image, Rgb background) {
    image.setAlpha(1.f);
    const std::size_t width = image.width;
    const std::size_t height = image.height;
    std::vector<std::size_t> pending;
    const auto clearPixel = [&](std::size_t index) {
        auto *pixel = image.rgba.data() + index * 4;
        if (pixel[3] && pixel[0] == background.r && pixel[1] == background.g && pixel[2] == background.b) {
            pixel[3] = 0;
            pending.push_back(index);
        }
    };
    for (std::size_t x = 0; x < width; ++x) {
        clearPixel(x);
        clearPixel((height - 1) * width + x);
    }
    for (std::size_t y = 0; y < height; ++y) {
        clearPixel(y * width);
        clearPixel(y * width + width - 1);
    }
    while (!pending.empty()) {
        const auto index = pending.back();
        pending.pop_back();
        const auto x = index % width;
        const auto y = index / width;
        if (x > 0) clearPixel(index - 1);
        if (x + 1 < width) clearPixel(index + 1);
        if (y > 0) clearPixel(index - width);
        if (y + 1 < height) clearPixel(index + width);
    }
}
void dashedLine(SDL_Renderer &renderer, SDL_Point a, SDL_Point b, unsigned phase) {
    constexpr int period = 8;
    const int dx = (b.x > a.x) - (b.x < a.x);
    const int dy = (b.y > a.y) - (b.y < a.y);
    const int length = std::max(std::abs(b.x - a.x), std::abs(b.y - a.y));
    for (int i = -int(phase % period); i < length; i += period) {
        const int start = std::max(0, i), end = std::min(length, i + 3);
        if (end <= start)
            continue;
        check(SDL_RenderLine(&renderer, float(a.x + start * dx), float(a.y + start * dy),
                             float(a.x + end * dx), float(a.y + end * dy)));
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
    if (!shared.resources)
        throw std::logic_error("Connection Analysis requires its graphics resources");
    const auto background = shared.assets->theme.color("Background").rgb();
    const auto load = [&](std::string_view name, std::string_view suffix, bool securityBadge) {
        const auto path = "graphics/analyser/" + std::string(name) + std::string(suffix) + ".tif";
        auto image = decodeTiff(shared.resources->read(path), path);
        if (securityBadge) clearIconBorder(image, background);
        return std::make_unique<ImageTexture>(renderer, image);
    };
    constexpr std::array names{"localhost", "remotehost", "secure", "nonsecure"};
    constexpr std::array suffixes{"", "_h", "_c"};
    for (std::size_t i = 0; i < names.size(); ++i)
        for (std::size_t state = 0; state < suffixes.size(); ++state)
            _icons[i][state] = load(names[i], suffixes[state], i >= 2);
    _unknown = load("unknown", "", true);

    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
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
    for (std::size_t i = 0; i < systemLimit; ++i)
        _controls[i + 4]->on(PointerAction::Up, [this, &messages, i](Button &button) {
            if (!messages.visible() && i < _count && _buttons.contains(_controls[i + 4]))
                _targetRequest = TargetRequest{_target, i, button.bounds};
        });
    update(session, now);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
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
        const auto icon = systemIcon(i, systems.size());
        const bool above = systems.size() > 1 && i + 1 == systems.size();
        const SDL_Rect label{icon.x - 26, above ? icon.y - 22 : icon.y + icon.h + 6, 84, 18};
        badgeRegions[i] = icon;
        if (!revealed) {
            next[i + 1] = text("scanning", label);
            continue;
        }
        const auto &system = systems[i];
        const auto systemName = _shared.content->catalogs().lookup(_shared.locale, securitySystemNameId(system.type));
        next[i + 1] = prepareRemoteText(_shared.data, _shared.assets->fonts, systemName,
            RemoteTextStyle::ClippedText, label, !_shared.localized && _shared.locale == "en");
        const auto status = system.bypassed ? "bypassed" : system.enabled ? "active" : "disabled";
        tips[i] = catalog(status, {{"system", next[i + 1].text}}).message.text;
        _buttons.validateTooltip(tips[i]);
    }
    _controls[3]->caption = next[0].text;
    _controls[3]->bounds = target.empty() ? hiddenBounds : remoteIcon;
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
    _now = now;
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
std::optional<ConnectionAnalysisPane::TargetRequest> ConnectionAnalysisPane::takeTargetRequest() {
    return std::exchange(_targetRequest, {});
}
bool ConnectionAnalysisPane::takeCloseRequest() { return std::exchange(_close, false); }
void ConnectionAnalysisPane::draw() {
    _backgrounds.panel(panel);
    stroke(_renderer, _routeInk);
    const auto border = frame(panel);
    check(SDL_RenderRect(&_renderer, &border));
    _backgrounds.button(heading, _buttons.state(_controls[1]));
    _painter.draw(_closeLabel);
    _painter.draw(_gateway);
    const auto image = [&](std::size_t group, std::size_t control, SDL_Rect bounds, ImageDrawMode mode) {
        _icons[group][static_cast<std::size_t>(_buttons.state(_controls[control]))]->draw(bounds.x, bounds.y, mode);
    };
    const auto phase = _now / 70;
    image(0, 2, gatewayIcon, ImageDrawMode::Opaque);
    if (!_target.empty()) {
        image(1, 3, remoteIcon, ImageDrawMode::Opaque);
        stroke(_renderer, {224, 235, 255});
        const int from = gatewayIcon.x + gatewayIcon.w / 2;
        const int to = remoteIcon.x + remoteIcon.w / 2;
        const int start = gatewayIcon.y + gatewayIcon.h;
        dashedLine(_renderer, {from, start}, {from, routeY}, phase);
        dashedLine(_renderer, {from, routeY}, {to, routeY}, phase + unsigned(routeY - start));
        dashedLine(_renderer, {to, routeY}, {to, remoteIcon.y}, phase + unsigned(routeY - start + to - from));
    }
    for (std::size_t i = 0; i < _count; ++i) {
        const auto icon = systemIcon(i, _count);
        const auto &system = _systems[i];
        if (!_revealed)
            _unknown->draw(icon.x, icon.y, ImageDrawMode::Blend);
        else
            image(system.enabled && !system.bypassed ? 2 : 3, i + 4, icon, ImageDrawMode::Blend);
        if (int(i) == _monitored) {
            stroke(_renderer, {255, 44, 44});
            const SDL_Point topLeft{icon.x - 5, icon.y - 5}, topRight{icon.x + icon.w + 5, icon.y - 5};
            const SDL_Point bottomLeft{topLeft.x, icon.y + icon.h + 5}, bottomRight{topRight.x, bottomLeft.y};
            dashedLine(_renderer, topLeft, topRight, phase);
            dashedLine(_renderer, topRight, bottomRight, phase);
            dashedLine(_renderer, bottomRight, bottomLeft, phase);
            dashedLine(_renderer, bottomLeft, topLeft, phase);
        }
    }
    for (const auto &detail : _details)
        if (!detail.text.empty())
            _painter.draw(detail);
}
}
