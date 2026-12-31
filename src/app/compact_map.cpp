// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/compact_map.h"
#include "app/game_entry.h"
#include "app/map_failure_feedback.h"
#include "app/view_audio.h"
#include "app/map_route_view.h"
#include "app/view_source.h"
#include "ui/public_server_controls.h"
#include "ui/restore_clip.h"
#include "ui/view_image.h"
#include <utility>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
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
        result.points.push_back(
            {bounds.x + static_cast<int>(static_cast<long double>(host->location.x) / 594 * bounds.w),
             bounds.y + static_cast<int>(static_cast<long double>(host->location.y) / 315 * bounds.h)});
    }
    return result;
}
struct Pending {
    CompactMapAction action;
    std::vector<std::string> route;
    bool connected;
};

} // namespace
struct CompactMap::State : std::enable_shared_from_this<State> {
    GameEntry::Form form;
    const FontSet *fonts;
    std::string locale, agent;
    std::uint64_t revision = 0;
    GatewaySelection gateway;
    PublicServerControls controls;
    const GameSession *session;
    ScriptCancellation cancellation;
    std::shared_ptr<Button> surface, strip;
    SDL_Rect bounds{};
    Presentation initial{};
    MapRouteView routeView;
    MapRouteAnimation routeAnimation;
    MapFailureFeedback failureFeedback;
    Image image;
    RemoteText disconnect;
    Rgb border{}, highlight{};
    float radius = 0;
    std::uint32_t interval = 0;
    std::optional<std::string> error;
    std::optional<Pending> pending;
    std::optional<PlaySound> transition;
    std::uint32_t now = 0;
    bool started = false, failed = false, cancelled = false;

    State(const IcuData &data, const ContentSet &packs, const FontSet &faces, std::string language,
          ButtonManager &manager, MessageBox &dialogs, const GameSession &owner, const SessionState &model,
          bool force, ScriptCancellation token, std::string_view route)
        : form(packs, route, GameEntry::Form::Direct::Desktop, snapshot), fonts(&faces), locale(std::move(language)),
          agent(model.profile.registration.name), gateway(model.profile.gateway),
          controls(data, packs, faces, locale, force, {&manager, &dialogs}),
          session(&owner), cancellation(std::move(token)), routeAnimation(packs),
          failureFeedback(packs, locale, MapFailureFeedback::Mode::Compact) {}

    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        if (stopped() || !started)
            return nullptr;
        const auto *model = session->state();
        return controls.buttons().contains(surface) && model && model->profile.registration.name == agent &&
                       session->revision() == revision && model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    void fail(MapFailure phase, const std::exception &why) {
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        const auto &[title, body] = failureFeedback.at(phase);
        controls.showError(title, body, now);
    }
    void sync(const SessionState &model) {
        if (controls.buttons().contains(strip)) strip->caption = model.connected ? disconnect.text : "";
    }
    void activate(const std::string &action, const SessionState &model) {
        if (failed || pending) return;
        try {
            const std::array<ScriptValue, 3> args{form.page, action, model.connected};
            const auto command = form.submit(args).command;
            if (!command || stopped()) return;
            if (!command->argument.empty()) throw std::runtime_error("Unexpected compact map command argument");
            CompactMapAction intent;
            if (command->name == "expand") intent = CompactMapAction::Expand;
            else if (command->name == "disconnect" && model.connected) intent = CompactMapAction::Disconnect;
            else throw std::runtime_error("Invalid compact map command");
            pending = Pending{intent, model.route, model.connected};
        } catch (const std::exception &why) {
            fail(MapFailure::Action, why);
        }
    }
    void pointer(Button &button, PointerAction event, const std::string &action) {
        const auto *model = live();
        if (!model || controls.messages().visible() || (&button == strip.get() && !model->connected)) return;
        auto &buttons = controls.buttons();
        const auto current = buttons.get(button.id());
        if (current.get() != &button) return;
        if (event == PointerAction::Move) buttons.hover(current, now);
        else if (event == PointerAction::Down) buttons.press(current);
        else activate(action, *model);
    }
    void compose(const IcuData &data, const Resources &resources, int width, bool force) {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        std::shared_ptr<Button> last;
        const auto text = [&](const ScriptValue &key) {
            return form.content.viewText(form.target, locale, string(key));
        };
        auto hit = [&](Args a) -> ScriptValue {
            const auto &id = string(a[0]);
            const auto &action = string(a[5]);
            const auto box = region(a.subspan(1));
            if (controls.registrations().size() >= 16 || box.x + box.w > width ||
                id.empty() || id.size() > 256 || id.find('\0') != id.npos || controls.buttons().get(id) ||
                action.empty() || action.size() > 128)
                throw std::runtime_error("Invalid or duplicate compact map region");
            last = controls.add(id, box);
            if (!string(a[6]).empty()) {
                last->tooltip = text(a[6]).message.text;
                controls.buttons().validateTooltip(last->tooltip);
            }
            for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                last->on(event, [weak = weak_from_this(), event, action](Button &button) {
                    if (auto state = weak.lock()) state->pointer(button, event, action);
                });
            return {};
        };
        auto routeMap = [&](Args a) -> ScriptValue {
            if (!last || surface || last->bounds.w < 2 || last->bounds.h < 2)
                throw std::runtime_error("Expected one compact map surface");
            surface = std::move(last);
            bounds = surface->bounds;
            interval = number(a[1], 0, 60000);
            radius = number(a[2], 0, 8);
            border = packedColor(a[3]);
            highlight = packedColor(a[4]);
            std::size_t bytes = 0;
            image = loadViewImage(resources, string(a[0]), 100, 0, bytes).scaled(bounds.w, bounds.h);
            return {};
        };
        auto connectedButton = [&](Args a) -> ScriptValue {
            if (!last || strip) throw std::runtime_error("Expected one connection button");
            strip = std::move(last);
            disconnect = prepareRemoteText(data, *fonts, text(a[0]), RemoteTextStyle::Button, strip->bounds,
                                           !force && locale == "en");
            return {};
        };
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(width), gateway.defcon};
        if (form.content.invokeView(form.target, "compose", args, {
                {"region", {String, Integer, Integer, Integer, Integer, String, String}, Nil, hit},
                ViewAudio::cue("transition_sound", transition),
                {"route_map", {String, Integer, Integer, Integer, Integer}, Nil, routeMap},
                {"connected_button", {String}, Nil, connectedButton}}) != "form" || !surface || !strip)
            throw std::runtime_error("Incomplete compact map");
    }
};
CompactMap::CompactMap(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                       ButtonManager &buttons, MessageBox &messages, const GameSession &session, const SessionState &initial,
                       const Resources &resources, int width, std::string_view route, bool force,
                       ScriptCancellation cancellation) {
    _state = std::make_shared<State>(data, content, fonts, std::move(locale), buttons, messages, session, initial,
                                     force, std::move(cancellation), route);
    _state->compose(data, resources, width, force);
    if (_state->stopped()) throw std::runtime_error("Compact map preparation cancelled");
    _state->initial = project(initial, _state->bounds);
    _state->routeView.prepare(_state->form, initial.gateway.upgrades, initial.connected, _state->initial.points.size());
    _state->sync(initial);
}
CompactMap::~CompactMap() { cancel(); }
std::string_view CompactMap::routeName() const { return _state->form.operation; }
void CompactMap::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->started = true;
    }
}
void CompactMap::cancel() {
    _state->cancelled = true;
    _state->pending.reset();
    _state->controls.cancel();
}
void CompactMap::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void CompactMap::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (auto *model = _state->live()) {
        _state->now = now;
        _state->sync(*model);
        _state->controls.buttons().event(renderer, event);
    }
}
void CompactMap::update(std::uint32_t now) {
    auto &state = *_state;
    const auto *model = state.live();
    if (!model)
        return;
    state.now = now;
    state.sync(*model);
    if (state.failed)
        return;
    try {
        state.routeAnimation.update(now, state.interval, model->speed != 0);
    } catch (const std::exception &why) {
        state.fail(MapFailure::Update, why);
    }
}
std::optional<CompactMapAction> CompactMap::takeRequest() {
    auto pending = std::exchange(_state->pending, {});
    if (!pending) return {};
    const auto *model = _state->live();
    return model && pending->route == model->route && pending->connected == model->connected
               ? std::optional(pending->action)
               : std::nullopt;
}
std::optional<std::string> CompactMap::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> CompactMap::registrations() const {
    return _state->controls.registrations();
}
const std::optional<PlaySound> &CompactMap::transitionSound() const noexcept { return _state->transition; }
MapAnimation CompactMap::animation() const noexcept { return _state->routeAnimation.state; }
std::string CompactMap::connectionCaption(bool connected) const {
    return connected ? _state->disconnect.text : std::string{};
}
void CompactMap::publishConnectionCaption(std::string caption) noexcept {
    _state->strip->caption = std::move(caption);
}
std::unique_ptr<CompactMapView> CompactMap::reload(SDL_Renderer &renderer, const ViewSource &view, int screenWidth,
                                                   std::uint32_t now) {
    auto &old = *_state;
    const auto *model = old.live();
    if (!model || old.pending)
        throw std::runtime_error("Compact map cannot reload during a transition");
    using Replacement = ButtonManager::Replacement;
    auto &buttons = old.controls.buttons();
    Replacement replacement(buttons, old.controls.registrations());
    CompactMap next(view.data, view.content, view.locale, view.assets.fonts, buttons, old.controls.messages(),
                    *old.session, *model, view.resources, screenWidth, old.form.operation, view.localized, old.cancellation);
    next.setAnimation(animation());
    next.setEventTime(now);
    next._state->routeView.prepare(next._state->form, model->gateway.upgrades, model->connected, model->route.size(),
                                   old.session->displayedTraceCursor().value_or(-1));
    auto output = std::make_unique<CompactMapView>(renderer, view.assets.fonts, view.assets.theme, next);
    output->draw(next);

    _state.swap(next._state);
    start();
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    return output;
}
void CompactMap::publishDisconnect(const SessionState &candidate, const std::function<void()> &publish) {
    auto &state = *_state;
    auto route = state.routeView;
    const auto presentation = project(candidate, state.bounds);
    route.prepare(state.form, candidate.gateway.upgrades, presentation.connected, presentation.points.size());
    publish();
    state.routeView = std::move(route);
}

void CompactMap::clearDisconnectCaption() noexcept { _state->strip->caption.clear(); }
void CompactMap::setAnimation(MapAnimation value) noexcept {
    _state->routeAnimation.state = value;
}
CompactMapView::CompactMapView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const CompactMap &map)
    : _renderer(&renderer), _fonts(&fonts), _image(renderer, map._state->image), _backgrounds(renderer, theme),
      _text(renderer, fonts, theme), _legacy(renderer, fonts.get(FontRole::Small)),
      _foreground(theme.color("DefaultText").rgb()) {}
void CompactMapView::draw(const CompactMap &map) {
    auto &state = *map._state;
    if (state.fonts != _fonts)
        throw std::invalid_argument("Compact map view requires its preparation's fonts");
    if (state.stopped())
        return;
    const auto *model = state.live();
    if (state.started && !model)
        return;
    const auto presentation = model ? project(*model, state.bounds) : state.initial;
    if (model && !state.failed) {
        try {
            state.routeView.prepare(state.form, model->gateway.upgrades, presentation.connected,
                                    presentation.points.size(), state.session->displayedTraceCursor().value_or(-1));
        } catch (const std::exception &why) {
            state.fail(MapFailure::RouteDrawing, why);
        }
    }
    const RestoreClip clip(_renderer);
    struct RestoreBlend {
        SDL_Renderer *renderer;
        SDL_BlendMode blend;
        ~RestoreBlend() { SDL_SetRenderDrawBlendMode(renderer, blend); }
    } restore{_renderer, SDL_BLENDMODE_NONE};
    check(SDL_GetRenderDrawBlendMode(_renderer, &restore.blend));
    const auto &buttons = state.controls.buttons();
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderClipRect(_renderer, &state.bounds));
    if (buttons.contains(state.surface)) {
        _image.draw(state.bounds.x, state.bounds.y, ImageDrawMode::Opaque);
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        if (const auto &style = state.routeView.style(); style && style->visible <= presentation.points.size())
            drawMapRoute(*_renderer, presentation.points, state.routeAnimation.pattern(), *style, state.radius);
        const bool highlighted = buttons.state(state.surface) != ButtonState::Normal;
        const Rgb border = highlighted ? state.highlight : state.border;
        check(SDL_SetRenderDrawColor(_renderer, border.r, border.g, border.b, 255));
        const auto b = state.bounds;
        const std::array edges{SDL_FRect{float(b.x), float(b.y), float(b.w), 1},
                               SDL_FRect{float(b.x), float(b.y + b.h - 1), float(b.w), 1},
                               SDL_FRect{float(b.x), float(b.y), 1, float(b.h)},
                               SDL_FRect{float(b.x + b.w - 1), float(b.y), 1, float(b.h)}};
        check(SDL_RenderFillRects(_renderer, edges.data(), edges.size()));
    }
    if (presentation.connected && buttons.contains(state.strip)) {
        check(SDL_SetRenderClipRect(_renderer, &state.disconnect.bounds));
        _backgrounds.button(state.disconnect.bounds, buttons.state(state.strip));
        if (state.disconnect.legacy) {
            const auto b = state.disconnect.bounds;
            const auto width = _fonts->get(FontRole::Small).layoutLegacy(state.disconnect.text).width;
            _legacy.drawLegacy(state.disconnect.text, b.x + b.w / 2 - width / 2, b.y + b.h / 2 + 2, _foreground);
        } else
            _text.draw(state.disconnect);
    }
}
} // namespace HackerElite
