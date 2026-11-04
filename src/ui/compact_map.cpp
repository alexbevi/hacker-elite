// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/compact_map.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.compact-map";
constexpr std::array patterns{0x1111U, 0x1111U, 0x2222U, 0x2222U, 0x4444U, 0x4444U, 0x8888U, 0x8888U};
constexpr std::array ids{"worldmap_smallmap", "worldmap_connect", "worldmap_toprightclick"};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
SDL_Rect mapBounds(int width) {
    if (width <= 0)
        throw std::invalid_argument("Invalid map screen width");
    const int w = static_cast<int>(static_cast<long double>(width) * 0.29);
    const int h = static_cast<int>(static_cast<long double>(w) / 188 * 100);
    if (w < 2 || h < 2)
        throw std::invalid_argument("Compact map screen is too small");
    return {width - w - 3, 3, w, h};
}
struct Presentation {
    bool connected;
    std::vector<SDL_Point> points;
};
Presentation project(const SessionState &model, SDL_Rect bounds) {
    if (model.route.empty() || model.route.size() > 256 || model.route.front() != "127.0.0.1" ||
        (model.connected && model.route.size() < 2))
        throw std::runtime_error("Invalid compact map route");
    Presentation result{model.connected, {}};
    for (const auto &address : model.route) {
        const auto *host = model.findHost(address);
        if (!host || host->location.x < 0 || host->location.x >= 594 || host->location.y < 0 || host->location.y >= 315)
            throw std::runtime_error("Invalid compact map host location");
        if (model.connected || result.points.empty())
            result.points.push_back(
                {bounds.x + static_cast<int>(static_cast<long double>(host->location.x) / 594 * bounds.w),
                 bounds.y + static_cast<int>(static_cast<long double>(host->location.y) / 315 * bounds.h)});
    }
    return result;
}
struct Notice {
    CatalogSelection title, body;
};
using Effect = std::variant<CompactMapAction, Notice>;
struct Pending {
    CompactMapAction action;
    std::vector<std::string> route;
    bool connected;
};
std::vector<SDL_FRect> routePixels(const std::vector<SDL_Point> &points, unsigned pattern) {
    std::vector<SDL_FRect> pixels;
    unsigned phase = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        auto [x, y] = points[i - 1];
        const auto [endX, endY] = points[i];
        const int dx = std::abs(endX - x), dy = -std::abs(endY - y), sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
        int error = dx + dy;
        const bool steep = -dy > dx;
        // Walk from the submitted start, excluding the final endpoint. Pattern
        // phase continues across the strip; each sample covers two minor-axis pixels.
        while (x != endX || y != endY) {
            if (pattern & (1U << (phase++ % 16)))
                pixels.push_back({static_cast<float>(x), static_cast<float>(y), steep ? 2.f : 1.f, steep ? 1.f : 2.f});
            const int twice = error * 2;
            if (twice >= dy) {
                error += dy;
                x += sx;
            }
            if (twice <= dx) {
                error += dx;
                y += sy;
            }
        }
    }
    return pixels;
}
} // namespace
struct CompactMap::State {
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    std::string locale, agent;
    std::uint64_t revision = 0;
    GatewaySelection gateway;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    SDL_Rect bounds;
    Presentation initial;
    Image image;
    RemoteText disconnect;
    std::string mapTip, disconnectTip;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::array<std::shared_ptr<Button>, 3> controls;
    std::weak_ptr<Button> ownedDialog;
    std::optional<std::string> invoking, error;
    std::optional<Effect> staged;
    std::optional<Pending> pending;
    std::uint32_t now = 0, lastUpdate = 0;
    unsigned phase = 0;
    bool started = false, failed = false, cancelled = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          ButtonManager &manager, MessageBox &dialogs, GameSession &owner, const SessionState &model, SDL_Rect rect,
          ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), locale(std::move(language)),
          agent(model.profile.registration.name), gateway(model.profile.gateway), buttons(&manager), messages(&dialogs),
          session(&owner), bounds(rect), initial(project(model, rect)), cancellation(std::move(token)) {}
    ~State() {
        closeOwned();
        for (const auto &control : controls)
            buttons->remove(control);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        if (stopped() || !started)
            return nullptr;
        const auto *model = session->state();
        return model && model->profile.registration.name == agent && session->revision() == revision &&
                       model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void fail(const std::exception &why) {
        instance->cancel();
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Compact map accepts one effect per activation");
        staged = std::move(effect);
    }
    void sync(const SessionState &model) {
        if (buttons->contains(controls[1]))
            controls[1]->caption = model.connected ? disconnect.text : "";
    }
    void activate(std::string_view action) {
        const auto *model = live();
        if (!model || failed || pending || messages->visible() || (action == "disconnect" && !model->connected))
            return;
        if (invoking)
            throw std::logic_error("Compact map activation is already running");
        invoking = action;
        struct Invocation {
            State &state;
            explicit Invocation(State &s) : state(s) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() {
                state.invoking.reset();
                state.staged.reset();
            }
        } call(*this);
        try {
            const std::array<ScriptValue, 2> args{std::string(action), model->connected};
            instance->invoke("activate", args, cancellation);
            if (stopped() || !staged)
                return;
            if (auto *request = std::get_if<CompactMapAction>(&*staged))
                pending = Pending{*request, model->route, model->connected};
            else {
                const auto &notice = std::get<Notice>(*staged);
                if (messages->show(notice.title, notice.body, now))
                    ownedDialog = buttons->get("msgbox_title");
            }
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void pointer(unsigned index, PointerAction action) {
        const auto *model = live();
        if (!model || messages->visible() || !buttons->contains(controls[index]) || (index == 1 && !model->connected))
            return;
        if (action == PointerAction::Move) {
            buttons->highlight(controls[index]);
            buttons->requestTooltip(index == 1 ? disconnectTip : mapTip, now);
        } else if (action == PointerAction::Down)
            buttons->press(controls[index]);
        else
            activate(index == 1 ? "disconnect" : "expand");
    }
};
CompactMap::CompactMap(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                       ButtonManager &buttons, MessageBox &messages, GameSession &session, const SessionState &initial,
                       const Resources &resources, int width, bool force, ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto advance = selected.declaration.exports.find("advance"),
               activate = selected.declaration.exports.find("activate");
    if (!selected.requirements.contains("desktop-compact-map-v1") || selected.declaration.exports.size() != 2 ||
        advance == selected.declaration.exports.end() ||
        advance->second.arguments != std::vector{ScriptKind::Integer} ||
        advance->second.result != ScriptKind::Boolean || activate == selected.declaration.exports.end() ||
        activate->second.arguments != std::vector{ScriptKind::String, ScriptKind::Boolean} ||
        activate->second.result != ScriptKind::Nil)
        throw std::runtime_error("Compact map requires desktop-compact-map-v1 and advance/activate exports");
    for (auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Compact map controls are already registered");
    _state = std::make_shared<State>(data, content, fonts, std::move(locale), buttons, messages, session, initial,
                                     mapBounds(width), std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        auto state = weak.lock();
        if (!state || !state->live() || !state->invoking)
            throw std::runtime_error("Compact map hosts require an active activate call");
        return state;
    };
    _state->instance = content.activate(
        behavior,
        {{"expand",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              owner()->stage(CompactMapAction::Expand);
              return {};
          }},
         {"disconnect",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              auto state = owner();
              const auto *model = state->live();
              if (!model || !model->connected)
                  throw std::runtime_error("Compact map cannot disconnect an inactive route");
              state->stage(CompactMapAction::Disconnect);
              return {};
          }},
         {"show_message",
          {ScriptKind::String, ScriptKind::String},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue> args) -> ScriptValue {
              auto state = owner();
              state->stage(Notice{state->content->lookup(behavior, state->locale, std::get<std::string>(args[0])),
                                  state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]))});
              return {};
          }}},
        _state->cancellation);
    const auto path =
        initial.profile.gateway.defcon ? "graphics/worldmapsmall_defcon.tif" : "graphics/worldmapsmall.tif";
    _state->image = decodeTiff(resources.read(path), path).scaled(_state->bounds.w, _state->bounds.h);
    _state->image.setAlpha(.85f);
    _state->disconnect = prepareRemoteText(
        data, fonts, content.catalogs().lookup(_state->locale, "org.hackerelite.base:map.disconnect.label"),
        RemoteTextStyle::Button, {_state->bounds.x, _state->bounds.y + _state->bounds.h + 1, _state->bounds.w, 15},
        !force && _state->locale == "en");
    _state->mapTip = content.catalogs().lookup(_state->locale, "org.hackerelite.base:map.compact.tooltip").message.text;
    _state->disconnectTip =
        content.catalogs().lookup(_state->locale, "org.hackerelite.base:map.disconnect.tooltip").message.text;
    buttons.validateTooltip(_state->mapTip);
    buttons.validateTooltip(_state->disconnectTip);
    if (_state->stopped())
        throw std::runtime_error("Compact map preparation cancelled");
    const std::array bounds{_state->bounds, _state->disconnect.bounds, SDL_Rect{width - 3, 0, 3, 3}};
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = buttons.add(ids[i], bounds[i]);
        _state->controls[i] = control;
        control->tooltip = i == 1 ? _state->disconnectTip : _state->mapTip;
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, [weak, i, action](Button &) {
                if (auto state = weak.lock())
                    state->pointer(i, action);
            });
    }
    _state->sync(initial);
}
CompactMap::~CompactMap() { cancel(); }
void CompactMap::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->started = true;
    }
}
void CompactMap::cancel() {
    _state->cancelled = true;
    _state->pending.reset();
    _state->instance->cancel();
    _state->closeOwned();
    for (const auto &control : _state->controls)
        _state->buttons->remove(control);
}
void CompactMap::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void CompactMap::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (auto *model = _state->live()) {
        _state->now = now;
        _state->sync(*model);
        _state->buttons->event(renderer, event);
    }
}
void CompactMap::update(std::uint32_t now) {
    auto &state = *_state;
    const auto *model = state.live();
    if (!model)
        return;
    state.now = now;
    state.sync(*model);
    if (state.failed || !model->speed)
        return;
    try {
        const std::array<ScriptValue, 1> args{std::int64_t(now - state.lastUpdate)};
        if (std::get<bool>(state.instance->invoke("advance", args, state.cancellation)) && !state.stopped()) {
            state.phase = (state.phase + 1) % patterns.size();
            state.lastUpdate = now;
        }
    } catch (const std::exception &why) {
        state.fail(why);
    }
}
std::optional<CompactMapAction> CompactMap::takeRequest() {
    auto pending = std::exchange(_state->pending, {});
    const auto *model = _state->live();
    return pending && model && pending->route == model->route && pending->connected == model->connected
               ? std::optional(pending->action)
               : std::nullopt;
}
std::optional<std::string> CompactMap::takeError() { return std::exchange(_state->error, {}); }
CompactMapView::CompactMapView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const CompactMap &map)
    : _renderer(&renderer), _fonts(&fonts), _image(renderer, map._state->image), _backgrounds(renderer, theme),
      _text(renderer, fonts, theme), _legacy(renderer, fonts.get(FontRole::Small)),
      _foreground(theme.color("DefaultText").rgb()) {}
void CompactMapView::draw(const CompactMap &map) {
    const auto &state = *map._state;
    if (state.fonts != _fonts)
        throw std::invalid_argument("Compact map view requires its preparation's fonts");
    if (state.stopped())
        return;
    const auto *model = state.live();
    if (state.started && !model)
        return;
    const auto presentation = model ? project(*model, state.bounds) : state.initial;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect rect;
        SDL_BlendMode blend;
        ~Clip() {
            SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr);
            SDL_SetRenderDrawBlendMode(renderer, blend);
        }
    } restore{_renderer, clipped, previous, blend};
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderClipRect(_renderer, &state.bounds));
    if (state.buttons->contains(state.controls[0])) {
        _image.draw(state.bounds.x, state.bounds.y, ImageDrawMode::Opaque);
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        check(SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255));
        if (presentation.connected) {
            const auto pixels = routePixels(presentation.points, patterns[state.phase]);
            if (!pixels.empty())
                check(SDL_RenderFillRects(_renderer, pixels.data(), static_cast<int>(pixels.size())));
        }
        for (const auto &point : presentation.points) {
            const SDL_FRect marker{point.x - 1.f, point.y - 1.f, 3, 3};
            check(SDL_RenderFillRect(_renderer, &marker));
        }
        const bool highlighted = state.buttons->state(state.controls[0]) != ButtonState::Normal;
        const Rgb border = highlighted ? Rgb{102, 102, 204} : Rgb{81, 138, 215};
        check(SDL_SetRenderDrawColor(_renderer, border.r, border.g, border.b, 255));
        const auto b = state.bounds;
        const std::array edges{SDL_FRect{float(b.x), float(b.y), float(b.w), 1},
                               SDL_FRect{float(b.x), float(b.y + b.h - 1), float(b.w), 1},
                               SDL_FRect{float(b.x), float(b.y), 1, float(b.h)},
                               SDL_FRect{float(b.x + b.w - 1), float(b.y), 1, float(b.h)}};
        check(SDL_RenderFillRects(_renderer, edges.data(), edges.size()));
    }
    if (presentation.connected && state.buttons->contains(state.controls[1])) {
        check(SDL_SetRenderClipRect(_renderer, &state.disconnect.bounds));
        _backgrounds.button(state.disconnect.bounds, state.buttons->state(state.controls[1]));
        if (state.disconnect.legacy) {
            const auto b = state.disconnect.bounds;
            const auto width = _fonts->get(FontRole::Small).layoutLegacy(state.disconnect.text).width;
            _legacy.drawLegacy(state.disconnect.text, b.x + b.w / 2 - width / 2, b.y + b.h / 2 + 2, _foreground);
        } else
            _text.draw(state.disconnect);
    }
}
} // namespace HackerElite
