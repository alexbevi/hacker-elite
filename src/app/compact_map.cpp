// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/compact_map.h"
#include "app/game_entry.h"
#include "app/map_failure_feedback.h"
#include "app/view_audio.h"
#include "app/map_route_view.h"
#include "app/view_canvas.h"
#include "game/world_limits.h"
#include <limits>
#include "ui/render_state.h"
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
SDL_Point selectProjection(const ContentSet &content) {
    using enum ScriptKind;
    using ViewArguments::number;
    std::optional<SDL_Point> extent;
    const auto view = content.activateView("hacker-elite:compact-map-projection", {
        {"extent", {Integer, Integer}, Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (extent) throw std::runtime_error("Repeated compact map projection extent");
            constexpr auto limit = std::numeric_limits<int>::max();
            extent = {number(args[0], worldMapWidth, limit), number(args[1], worldMapHeight, limit)};
            return {};
        }},
    });
    const std::array<ScriptValue, 2> args{std::int64_t(worldMapWidth), std::int64_t(worldMapHeight)};
    if (!std::holds_alternative<std::monostate>(view->invoke("compose", args)) || !extent)
        throw std::runtime_error("Incomplete compact map projection");
    return *extent;
}
Presentation project(const SessionState &model, SDL_Rect bounds, SDL_Point extent) {
    if (model.route.empty() || model.route.size() > 256 || model.route.front() != "127.0.0.1" ||
        (model.connected && model.route.size() < 2))
        throw std::runtime_error("Invalid compact map route");
    Presentation result{model.connected, {}};
    for (const auto &address : model.route) {
        const auto *host = model.findHost(address);
        if (!host || host->location.x < 0 || host->location.x >= worldMapWidth ||
            host->location.y < 0 || host->location.y >= worldMapHeight)
            throw std::runtime_error("Invalid compact map host location");
        result.points.push_back(
            {bounds.x + static_cast<int>(static_cast<long double>(host->location.x) / extent.x * bounds.w),
             bounds.y + static_cast<int>(static_cast<long double>(host->location.y) / extent.y * bounds.h)});
    }
    return result;
}
struct RouteLayer {};
struct SurfaceBorder {
    SDL_Rect bounds;
    Rgb normal, highlighted;
};
using SurfaceLayer = std::variant<SDL_Rect, RouteLayer, SurfaceBorder>;

struct Pending {
    CompactMapAction action;
    std::vector<std::string> route;
    bool connected;
};

} // namespace
struct CompactMap::State : std::enable_shared_from_this<State> {
    GameEntry::Form form;
    std::string agent;
    std::uint64_t revision = 0;
    GatewaySelection gateway;
    ButtonManager &buttons;
    MessageBox &messages;
    std::unique_ptr<ViewCanvas> canvas;
    const GameSession *session;
    ScriptCancellation cancellation;
    std::shared_ptr<Button> surface, strip;
    SDL_Rect bounds{};
    const SDL_Point projection;
    Presentation initial{};
    MapRouteView routeView;
    MapRouteAnimation routeAnimation;
    MapFailureFeedback failureFeedback;
    std::optional<ImageTexture> image;
    std::vector<SurfaceLayer> surfaceLayers;
    float radius = 0;
    std::uint32_t interval = 0;
    std::optional<std::string> error;
    std::optional<Pending> pending;
    std::optional<PlaySound> transition;
    std::uint32_t now = 0;
    bool retainAnimationOnReload = true;
    bool started = false, failed = false, cancelled = false;

    State(const ViewSource &source, ButtonManager &manager, MessageBox &dialogs, const GameSession &owner,
          const SessionState &model, ScriptCancellation token, std::string_view route)
        : form(source.content, route, GameEntry::Form::Direct::Desktop, snapshot),
          agent(model.profile.registration.name),
          gateway(model.profile.gateway), buttons(manager), messages(dialogs), session(&owner),
          cancellation(std::move(token)), projection(selectProjection(source.content)), routeAnimation(source.content),
          failureFeedback(source.content, source.locale, MapFailureFeedback::Mode::Compact) {}

    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool mounted() const { return buttons.contains(surface); }
    const SessionState *currentModel() const {
        if (stopped() || !started)
            return nullptr;
        const auto *model = session->state();
        return model && model->profile.registration.name == agent &&
                       session->revision() == revision && model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    const SessionState *live() const { return mounted() ? currentModel() : nullptr; }
    void fail(MapFailure phase, const std::exception &why) {
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        const auto &[title, body] = failureFeedback.at(phase);
        canvas->showError(title, body, now);
    }
    void sync(const SessionState &model) {
        if (buttons.contains(strip))
            strip->caption = model.connected ? canvas->captionText(strip) : std::string_view{};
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
    void pointer(const std::shared_ptr<Button> &button, PointerAction event, const std::string &action) {
        const auto *model = live();
        if (!model || messages.visible() || (button == strip && !model->connected) || !buttons.contains(button))
            return;
        if (event == PointerAction::Move) buttons.hover(button, now);
        else if (event == PointerAction::Down) buttons.press(button);
        else activate(action, *model);
    }
    void prepareSurface(const ScriptValue &border, const ScriptValue &highlight) {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        bool hasImage = false, hasRoute = false;
        const auto rect = [&](Args args) -> SDL_Rect {
            const auto x = number(args[0], 0, bounds.w - 1);
            const auto y = number(args[1], 0, bounds.h - 1);
            return {x, y, number(args[2], 1, bounds.w - x), number(args[3], 1, bounds.h - y)};
        };
        const auto view = form.content.activateView("hacker-elite:compact-map-surface", {
            {"image_clip", {Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                if (hasImage) throw std::runtime_error("Repeated compact map image layer");
                surfaceLayers.emplace_back(rect(args));
                hasImage = true;
                return {};
            }},
            {"route", {}, Nil, [&](Args) -> ScriptValue {
                if (hasRoute) throw std::runtime_error("Repeated compact map route layer");
                surfaceLayers.emplace_back(RouteLayer{});
                hasRoute = true;
                return {};
            }},
            {"border", {Integer, Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                surfaceLayers.emplace_back(SurfaceBorder{rect(args), packedColor(args[4]), packedColor(args[5])});
                return {};
            }},
        }, ScriptLimits{.hostCalls = 9});
        const std::array<ScriptValue, 4> facts{std::int64_t(bounds.w), std::int64_t(bounds.h), border, highlight};
        if (!std::holds_alternative<std::monostate>(view->invoke("compose", facts)) || !hasImage || !hasRoute)
            throw std::runtime_error("Incomplete compact map surface");
    }
    void compose(SDL_Renderer &renderer, const ViewSource &source, int width) {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        canvas = std::make_unique<ViewCanvas>(renderer, source, buttons, messages, form.target, now,
            [weak = weak_from_this()](const auto &control, std::string action) {
                ViewCanvas::bindPointerEvents(control, [weak, action = std::move(action)](auto event, const auto &button) {
                    if (auto state = weak.lock()) state->pointer(button, event, action);
                });
            });
        std::shared_ptr<Button> last;
        auto hit = [&](Args a) -> ScriptValue {
            const auto box = region(a.subspan(1));
            if (canvas->registrations().size() >= 16 || box.x + box.w > width || string(a[5]).empty())
                throw std::runtime_error("Invalid compact map region");
            last = canvas->addRegion(a);
            return {};
        };
        auto routeMap = [&](Args a) -> ScriptValue {
            if (!last || surface || last->bounds.w < 2 || last->bounds.h < 2)
                throw std::runtime_error("Expected one compact map surface");
            surface = std::move(last);
            bounds = surface->bounds;
            interval = number(a[1], 0, 60000);
            radius = number(a[2], 0, 8);
            (void)number(a[3], 0, 0xffffff);
            (void)number(a[4], 0, 0xffffff);
            prepareSurface(a[3], a[4]);
            std::size_t bytes = 0;
            image.emplace(renderer, loadViewImage(source.resources, string(a[0]), 100, 0, bytes).scaled(bounds.w, bounds.h));
            return {};
        };
        auto connectedButton = [&](Args a) -> ScriptValue {
            if (!last || strip) throw std::runtime_error("Expected one connection button");
            strip = std::move(last);
            canvas->bindRegionButton(strip, string(a[0]));
            return {};
        };
        std::optional<bool> retainAnimation;
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(width), gateway.defcon};
        if (form.content.invokeView(form.target, "compose", args, {
                {"region", {String, Integer, Integer, Integer, Integer, String, String}, Nil, hit},
                ViewAudio::cue("transition_sound", transition),
                {"route_map", {String, Integer, Integer, Integer, Integer}, Nil, routeMap},
                {"connected_button", {String}, Nil, connectedButton},
                {"restore_animation", {Boolean}, Nil, [&](Args a) -> ScriptValue {
                    if (retainAnimation) throw std::runtime_error("Duplicate compact map animation restore choice");
                    retainAnimation = std::get<bool>(a[0]);
                    return {};
                }}}) != "form" || !image || !strip)
            throw std::runtime_error("Incomplete compact map");
        retainAnimationOnReload = retainAnimation.value_or(true);
    }
};
CompactMap::CompactMap(SDL_Renderer &renderer, const ViewSource &source, ButtonManager &buttons, MessageBox &messages,
                       const GameSession &session, const SessionState &initial, int width, std::string_view route,
                       ScriptCancellation cancellation) {
    _state = std::make_shared<State>(source, buttons, messages, session, initial, std::move(cancellation), route);
    _state->compose(renderer, source, width);
    if (_state->stopped()) throw std::runtime_error("Compact map preparation cancelled");
    _state->initial = project(initial, _state->bounds, _state->projection);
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
    _state->canvas->cancelControls();
}
void CompactMap::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void CompactMap::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (auto *model = _state->live()) {
        _state->now = now;
        _state->sync(*model);
        _state->buttons.event(renderer, event);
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
    return _state->canvas->registrations();
}
const std::optional<PlaySound> &CompactMap::transitionSound() const noexcept { return _state->transition; }
MapAnimation CompactMap::animation() const noexcept { return _state->routeAnimation.state; }
std::string CompactMap::connectionCaption(bool connected) const {
    return connected ? std::string(_state->canvas->captionText(_state->strip)) : std::string{};
}
void CompactMap::publishConnectionCaption(std::string caption) noexcept {
    _state->strip->caption = std::move(caption);
}
void CompactMap::reload(SDL_Renderer &renderer, const ViewSource &view, int screenWidth, std::uint32_t now) {
    auto &old = *_state;
    const auto *model = old.currentModel();
    if (!model || old.pending)
        throw std::runtime_error("Compact map cannot reload during a transition");
    using Replacement = ButtonManager::Replacement;
    const bool mounted = old.mounted();
    const auto registered = old.buttons.registrations();
    // An unmounted map can share control IDs with the visible layout.
    const auto controls = mounted ? registrations()
        : std::vector<std::shared_ptr<Button>>(registered.begin(), registered.end());
    Replacement replacement(old.buttons, controls);
    CompactMap next(renderer, view, old.buttons, old.messages, *old.session, *model, screenWidth,
                    old.form.operation, old.cancellation);
    next.setAnimation(next._state->retainAnimationOnReload ? animation() : MapAnimation{0, now});
    next.setEventTime(now);
    next._state->routeView.prepare(next._state->form, model->gateway.upgrades, model->connected, model->route.size(),
                                   old.session->displayedTraceCursor().value_or(-1));
    next.draw();

    _state.swap(next._state);
    start();
    if (mounted)
        replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}
void CompactMap::publishDisconnect(const SessionState &candidate, const std::function<void()> &publish) {
    auto &state = *_state;
    auto route = state.routeView;
    const auto presentation = project(candidate, state.bounds, state.projection);
    route.prepare(state.form, candidate.gateway.upgrades, presentation.connected, presentation.points.size());
    publish();
    state.routeView = std::move(route);
}

void CompactMap::clearDisconnectCaption() noexcept { _state->strip->caption.clear(); }
void CompactMap::setAnimation(MapAnimation value) noexcept {
    _state->routeAnimation.state = value;
}
void CompactMap::draw() {
    auto &state = *_state;
    if (state.stopped())
        return;
    const auto *model = state.live();
    if (state.started && !model)
        return;
    const auto presentation = model ? project(*model, state.bounds, state.projection) : state.initial;
    if (model && !state.failed) {
        try {
            state.routeView.prepare(state.form, model->gateway.upgrades, presentation.connected,
                                    presentation.points.size(), state.session->displayedTraceCursor().value_or(-1));
        } catch (const std::exception &why) {
            state.fail(MapFailure::RouteDrawing, why);
        }
    }
    auto &renderer = state.canvas->renderer();
    const RenderState restore(renderer);
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    const auto &buttons = state.buttons;
    if (buttons.contains(state.surface)) {
        const bool highlighted = buttons.state(state.surface) != ButtonState::Normal;
        for (const auto &layer : state.surfaceLayers) {
            if (std::holds_alternative<RouteLayer>(layer)) {
                if (const auto &style = state.routeView.style(); style && style->visible <= presentation.points.size())
                    drawMapRoute(renderer, presentation.points, state.routeAnimation.pattern(), *style, state.radius);
                continue;
            }
            ViewCanvas::SurfaceElement element;
            if (const auto *clip = std::get_if<SDL_Rect>(&layer)) {
                element = *clip;
            } else {
                const auto &stroke = std::get<SurfaceBorder>(layer);
                element = ViewCanvas::PanelBorder{stroke.bounds, highlighted ? stroke.highlighted : stroke.normal};
            }
            ViewCanvas::drawSurface(renderer, *state.image, state.bounds, {}, std::span(&element, 1));
        }
    }
    if (presentation.connected && buttons.contains(state.strip)) {
        check(SDL_SetRenderClipRect(&renderer, &state.strip->bounds));
        state.canvas->drawClippedControl(state.strip, state.strip->bounds);
    }
}
} // namespace HackerElite
