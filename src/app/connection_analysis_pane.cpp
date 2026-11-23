// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/connection_analysis_pane.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect panel{724, 192, 292, 166};
constexpr SDL_Rect heading{731, 199, 278, 20};
constexpr SDL_Rect gateway{731, 227, 278, 17};
constexpr SDL_Rect remote{745, 246, 264, 20};
constexpr std::array rows{SDL_Rect{737, 276, 272, 20}, SDL_Rect{737, 301, 272, 20}, SDL_Rect{737, 326, 272, 20}};
constexpr std::array bounds{panel, heading, gateway, remote, rows[0], rows[1], rows[2]};
constexpr std::array ids{"localint_background", "analysis_close", "analysis_gateway", "analysis_remote",
                         "analysis_system 0", "analysis_system 1", "analysis_system 2"};
constexpr std::array types{"unknown", "proxy", "firewall", "encrypter", "monitor"};

void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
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
RemoteText ConnectionAnalysisPane::text(std::string_view key, SDL_Rect bounds, const MessageArguments &arguments) const {
    const auto id = "org.hackerelite.base:desktop.connection-analysis." + std::string(key);
    const auto &catalogs = _shared.content->catalogs();
    const auto selection = arguments.empty() ? catalogs.lookup(_shared.locale, id)
                                             : catalogs.format(_shared.locale, id, arguments);
    return prepareRemoteText(_shared.data, _shared.assets->fonts, selection, RemoteTextStyle::ClippedText,
                             bounds, !_shared.localized && _shared.locale == "en");
}
void ConnectionAnalysisPane::publish(std::string_view target, std::string_view name,
                                     std::span<const SecuritySystemState> systems, bool available, bool revealed) {
    std::array<RemoteText, 4> next{};
    next[0] = target.empty() ? text("disconnected", remote) : text("remote", remote, {{"host", std::string(name)}});
    if (!available && !target.empty())
        next[1] = text("unavailable", rows[0]);
    else if (available && systems.empty())
        next[1] = text("no-systems", rows[0]);
    for (std::size_t i = 0; i < systems.size(); ++i) {
        if (!revealed) {
            next[i + 1] = text("scanning", rows[i]);
            continue;
        }
        const auto &system = systems[i];
        const auto type = system.type >= 0 && std::size_t(system.type) < types.size()
            ? types[system.type] : types.front();
        const auto id = "org.hackerelite.base:desktop.connection-analysis." + std::string(type);
        const auto label = _shared.content->catalogs().lookup(_shared.locale, id).message.text;
        const auto status = system.bypassed ? "bypassed" : system.enabled ? "active" : "disabled";
        next[i + 1] = text(status, rows[i], {{"system", label}});
    }
    for (std::size_t i = 0; i < next.size(); ++i)
        _controls[i + 3]->caption = next[i].text;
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
    const bool available = security && security->systems.size() <= rows.size();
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
    _backgrounds.button(heading, _buttons.state(_controls[1]));
    _painter.draw(_closeLabel);
    _painter.draw(_gateway);
    if (!_target.empty()) {
        const SDL_FPoint link[]{{741, 241}, {741, 252}, {751, 252}};
        check(SDL_SetRenderDrawColor(&_renderer, _routeInk.r, _routeInk.g, _routeInk.b, 255));
        check(SDL_RenderLines(&_renderer, link, std::size(link)));
    }
    for (std::size_t i = 0; i < _details.size(); ++i) {
        if (_details[i].text.empty())
            continue;
        if (i != 0 && i <= _count) {
            _backgrounds.panel(rows[i - 1]);
            if (int(i - 1) == _monitored) {
                const auto &row = rows[i - 1];
                const SDL_FRect frame{float(row.x), float(row.y), float(row.w), float(row.h)};
                check(SDL_SetRenderDrawColor(&_renderer, 233, 115, 82, 255));
                check(SDL_RenderRect(&_renderer, &frame));
            }
        }
        _painter.draw(_details[i]);
    }
}
}
