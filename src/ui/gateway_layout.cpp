/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/gateway_layout.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view, 5> kinds{"cpu", "memory", "security", "modem", "power"};
constexpr std::array<SDL_Point, 5> sizes{SDL_Point{32, 32}, {10, 25}, {32, 32}, {50, 20}, {40, 30}};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Item {
    std::size_t kind;
    SDL_Rect bounds;
    std::string id, tooltip;
    bool filled = false;
    std::shared_ptr<Button> control;
};
} // namespace
SDL_Rect gatewayLayoutBounds(int width, int height) {
    if (width < 1 || width > 32767 || height < 1 || height > 32767)
        throw std::invalid_argument("Gateway layout requires screen axes in 1..32767");
    const float scaleX = static_cast<float>(width) / 640, scaleY = static_cast<float>(height) / 480;
    const auto w = static_cast<int>(600.0 * static_cast<double>(scaleX));
    const auto h = static_cast<int>(350.0 * static_cast<double>(scaleY));
    if (w < 1 || h < 1)
        throw std::invalid_argument("Gateway layout screen is too small");
    return {20, 50, w, h};
}
struct GatewayLayout::State {
    SDL_Renderer *renderer;
    const ContentSet *content;
    ButtonManager *buttons;
    MessageBox *messages;
    const GameSession *session;
    SessionGateway snapshot;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::optional<RemoteText> title;
    RemoteTextPainter painter;
    SDL_Rect background = gatewayLayoutBounds(1024, 768), picture{}, close{};
    Rgb backgroundColor;
    std::unique_ptr<ImageTexture> diagram;
    std::array<std::unique_ptr<ImageTexture>, 5> images;
    std::array<std::unique_ptr<ImageTexture>, 3> closeImages;
    std::vector<Item> items;
    std::vector<std::shared_ptr<Button>> controls;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::uint32_t now;
    bool cancelled = false, failed = false, requested = false;
    State(SDL_Renderer &r, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, const GameSession &s, const GatewayDefinition &def, std::string language, std::uint32_t time,
          bool localized, ScriptCancellation token)
        : renderer(&r), content(&c), buttons(&b), messages(&m), session(&s),
          snapshot(s.state()->gateway), locale(std::move(language)), agent(s.state()->profile.registration.name),
          revision(s.revision()), reference(!localized && locale == "en"), cancellation(std::move(token)),
          painter(r, f, t), backgroundColor(t.color("Background").rgb()), now(time) {
        picture = {background.x - def.width / 2 + background.w / 2, background.y - def.height / 2 + background.h / 2,
                   def.width, def.height};
        close = {background.w + 5, 52, 13, 13};
        const auto append = [&](std::size_t type, std::span<const GatewayPoint> points) {
            for (std::size_t i = 0; i < points.size(); ++i)
                items.push_back({type,
                                 {picture.x + points[i].x, picture.y + points[i].y, sizes[type].x, sizes[type].y},
                                 "gateway_" + std::string(kinds[type]) + (type < 3 ? " " + std::to_string(i) : ""),
                                 {},
                                 false,
                                 {}});
        };
        append(0, def.cpus);
        append(1, def.memory);
        append(2, def.security);
        append(3, std::span(&def.modem, 1));
        append(4, std::span(&def.power, 1));
    }
    ~State() { cancel(); }
    bool live() const {
        const auto *model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
    void cancel() {
        cancelled = true;
        requested = false;
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    void activate() {
        if (!live() || failed || requested || messages->visible())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Gateway layout registrations changed");
            if (live())
                requested = true;
        } catch (const std::exception &why) {
            failed = true;
            requested = false;
            error = why.what();
            if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                               content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
                dialog = buttons->get("msgbox_title");
        }
    }
};
GatewayLayout::GatewayLayout(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                             const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                             const GameSession &session, const GatewayDefinition &definition,
                             const Resources &resources, std::uint32_t now, bool localized,
                             ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete || definition.name != session.state()->gateway.definition ||
        definition.width < 1 || definition.height < 1 || definition.bandwidth < 1)
        throw std::runtime_error("Gateway layout requires a live session and its selected definition");
    _state = std::make_shared<State>(renderer, content, fonts, theme, buttons, messages, session, definition,
                                     std::move(locale), now, localized, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto catalog = [&](std::string_view key, const MessageArguments &arguments = {}) {
        const auto id = "org.hackerelite.base:gateway.layout." + std::string(key);
        return arguments.empty() ? content.catalogs().lookup(s.locale, id)
                                 : content.catalogs().format(s.locale, id, arguments);
    };
    s.title = prepareRemoteText(data, fonts, catalog("title"), RemoteTextStyle::OverlayTitle,
                                {25, 55, s.background.w - 15, 30}, s.reference);
    std::array<std::size_t, 5> indices{};
    for (auto &item : s.items) {
        const auto index = indices[item.kind]++;
        item.filled = item.kind == 0   ? index < s.snapshot.cpus.size()
                      : item.kind == 1 ? index < s.snapshot.memory / 8
                      : item.kind == 2 ? index < s.snapshot.security.size()
                                       : true;
        const auto key = std::string(item.filled ? "" : "empty.") + std::string(kinds[item.kind]);
        MessageArguments arguments;
        if (item.filled && item.kind == 0)
            arguments.emplace("speed", std::int64_t(s.snapshot.cpus[index]));
        else if (item.filled && item.kind == 2)
            arguments.emplace("label", s.snapshot.security[index]);
        else if (item.kind == 3)
            arguments.emplace("bandwidth", std::min(std::int64_t(s.snapshot.modem), std::int64_t(definition.bandwidth)));
        item.tooltip = catalog(key, arguments).message.text;
        buttons.validateTooltip(item.tooltip);
    }
    if (!s.live())
        throw std::runtime_error("Gateway layout was cancelled during preparation");
    const auto texture = [&](const std::string &path) {
        auto image = decodeTiff(resources.read(path), path);
        image.setAlpha(.85f);
        return std::make_unique<ImageTexture>(renderer, image);
    };
    s.diagram = texture("graphics/gateway/gateway" + std::to_string(definition.imageIndex) + ".tif");
    constexpr std::array names{"cpu", "memory", "security", "modem", "power"};
    for (unsigned i = 0; i < 5; ++i)
        if (std::ranges::any_of(s.items, [&](const auto &item) { return item.kind == i && item.filled; }))
            s.images[i] = texture("graphics/gateway/" + std::string(names[i]) + ".tif");
    for (unsigned i = 0; i < 3; ++i)
        s.closeImages[i] = texture("graphics/close" + std::string(std::array{"", "_h", "_c"}[i]) + ".tif");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto add = [&](std::string id, SDL_Rect rect) {
        if (buttons.get(id))
            throw std::runtime_error("Gateway layout control is already owned");
        auto b = buttons.add(std::move(id), rect);
        s.controls.push_back(b);
        return b;
    };
    const auto passive = [&](const char *id, SDL_Rect rect) {
        auto b = add(id, rect);
        for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(event, {});
        return b;
    };
    passive("gateway_background", s.background);
    auto close = add("gateway_close", s.close);
    passive("gateway_title", {25, 55, 100, 30})->caption = s.title->text;
    passive("gateway_picture", s.picture);
    for (auto &item : s.items) {
        item.control = add(item.id, item.bounds);
        item.control->caption = " ";
        item.control->tooltip = item.tooltip;
        item.control->on(PointerAction::Up, {});
    }
    close->on(PointerAction::Up, [weak = s.self](Button &) {
        if (auto s = weak.lock())
            s->activate();
    });
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
GatewayLayout::~GatewayLayout() = default;
void GatewayLayout::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool GatewayLayout::takeCloseRequest() { return _state->live() && std::exchange(_state->requested, false); }
std::optional<std::string> GatewayLayout::takeError() { return std::exchange(_state->error, {}); }
void GatewayLayout::cancel() { _state->cancel(); }
std::vector<std::shared_ptr<Button>> GatewayLayout::registrations() const { return _state->controls; }
void GatewayLayout::raise() {
    for (const auto &control : _state->controls)
        if (_state->buttons->contains(control))
            _state->buttons->bringToFront(control->id());
}
void GatewayLayout::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(s.renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, enabled ? &rect : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{s.renderer, clipped, previous, blend};
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(s.renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(s.renderer, s.backgroundColor.r, s.backgroundColor.g, s.backgroundColor.b, 255));
    SDL_FRect box{float(s.background.x), float(s.background.y), float(s.background.w), float(s.background.h)};
    check(SDL_RenderFillRect(s.renderer, &box));
    check(SDL_SetRenderDrawColor(s.renderer, 255, 255, 255, 255));
    check(SDL_RenderRect(s.renderer, &box));
    const auto state = s.buttons->state(s.controls[1]);
    check(SDL_SetRenderClipRect(s.renderer, &s.close));
    s.closeImages[state == ButtonState::Pressed       ? 2
                  : state == ButtonState::Highlighted ? 1
                                                      : 0]
        ->draw(s.close.x, s.close.y, ImageDrawMode::Opaque);
    s.painter.draw(*s.title);
    check(SDL_SetRenderClipRect(s.renderer, &s.picture));
    s.diagram->draw(s.picture.x, s.picture.y, ImageDrawMode::Opaque);
    for (const auto &item : s.items)
        if (item.filled) {
            check(SDL_SetRenderClipRect(s.renderer, &item.bounds));
            s.images[item.kind]->draw(item.bounds.x, item.bounds.y, ImageDrawMode::Opaque);
            if (s.buttons->state(item.control) != ButtonState::Normal) {
                check(SDL_SetRenderDrawColor(s.renderer, 255, 255, 255, 255));
                const SDL_FRect rect{float(item.bounds.x), float(item.bounds.y), float(item.bounds.w),
                                     float(item.bounds.h)};
                check(SDL_RenderRect(s.renderer, &rect));
            }
        }
}
} // namespace HackerElite
