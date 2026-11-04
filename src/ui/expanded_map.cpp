// SPDX-License-Identifier: GPL-3.0-or-later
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

#include "ui/expanded_map.h"
#include "audio/resource_key.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/legacy_text.h"
#include "ui/map_route.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/world_map_layout.h"
#include "ui/world_map_viewport.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <type_traits>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.expanded-map";
constexpr std::array ids{"worldmap_largemap", "worldmap_texthelp", "worldmap_saveconnection", "worldmap_loadconnection",
                         "worldmap_zoomout",  "worldmap_zoom",     "worldmap_zoomin",         "worldmap_cancel",
                         "worldmap_connect",  "worldmap_close"};
constexpr std::array actions{"", "", "save", "load", "zoom-out", "zoom", "zoom-in", "cancel", "connect", "close"};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
bool same(const SessionText &a, const SessionText &b) {
    return a.behavior == b.behavior && a.key == b.key && a.arguments == b.arguments;
}
struct Input {
    std::string address;
    WorldPoint point;
    SessionText name, owner;
    unsigned display;
    bool local, saved, routed, referenced;
    bool operator==(const Input &b) const {
        return address == b.address && point == b.point && same(name, b.name) && same(owner, b.owner) &&
               display == b.display && local == b.local && saved == b.saved && routed == b.routed &&
               referenced == b.referenced;
    }
};
std::vector<Input> inputs(const SessionState &model) {
    if (model.route.empty() || model.route.front() != "127.0.0.1" || model.route.size() > 256 ||
        (model.connected && model.route.size() < 2))
        throw std::runtime_error("Invalid expanded map route");
    std::vector<std::string> order = model.route;
    for (const auto &address : model.links)
        if (std::find(order.begin(), order.end(), address) == order.end())
            order.push_back(address);
    for (const auto &host : model.hosts)
        if (std::find(order.begin(), order.end(), host.address) == order.end())
            order.push_back(host.address);
    std::set<std::string_view, std::less<>> references;
    for (const auto &message : model.messages)
        references.insert(message.links.begin(), message.links.end());
    for (const auto &mission : model.missions)
        references.insert(mission.links.begin(), mission.links.end());
    std::vector<Input> result;
    for (const auto &address : order) {
        const auto *host = model.findHost(address);
        if (!host || host->display > 2 || host->location.x < 0 || host->location.x >= 594 || host->location.y < 0 ||
            host->location.y >= 315)
            throw std::runtime_error("Invalid expanded map location");
        result.push_back({address, host->location, host->name, host->owner, host->display, address == "127.0.0.1",
                          std::find(model.links.begin(), model.links.end(), address) != model.links.end(),
                          std::find(model.route.begin(), model.route.end(), address) != model.route.end(),
                          references.contains(address)});
    }
    return result;
}
struct MapText {
    std::string text;
    bool legacy = false;
    int width = 0, height = 13, baseline = 7;
    std::optional<TextBox> shaped;
};
struct Node {
    Input input;
    MapText name, ip, owner;
    Rgb color;
    bool temporary;
    std::string tooltip, controlId;
    int popupWidth, popupHeight;
    std::unique_ptr<ImageTexture> panel;
};
struct Request {
    ExpandedMapRequest value;
    std::vector<std::string> route, saved;
    bool connected;
    std::optional<Input> location;
};
struct Status {
    CatalogSelection selected;
    std::uint32_t duration;
};
struct RouteChange {
    enum class Target { Route, SavedRoute };
    Target target;
    std::vector<std::string> addresses;
    std::optional<Status> status;
};
using Effect = std::variant<ExpandedMapRequest, float, Status, RouteChange>;
ExpandedMapAction action(std::string_view name) {
    if (name == "close")
        return ExpandedMapAction::Close;
    if (name == "save")
        return ExpandedMapAction::Save;
    if (name == "load")
        return ExpandedMapAction::Load;
    if (name == "reset")
        return ExpandedMapAction::Reset;
    if (name == "edit")
        return ExpandedMapAction::Edit;
    if (name == "connect")
        return ExpandedMapAction::Connect;
    if (name == "disconnect")
        return ExpandedMapAction::Disconnect;
    throw std::runtime_error("Unknown expanded map request");
}
struct RenderState {
    SDL_Renderer &renderer;
    bool clipped;
    SDL_Rect clip;
    SDL_BlendMode blend;
    float r, g, b, a;
    explicit RenderState(SDL_Renderer &value) : renderer(value), clipped(SDL_RenderClipEnabled(&value)) {
        check(SDL_GetRenderClipRect(&renderer, &clip));
        check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
        check(SDL_GetRenderDrawColorFloat(&renderer, &r, &g, &b, &a));
    }
    RenderState(const RenderState &) = delete;
    RenderState &operator=(const RenderState &) = delete;
    ~RenderState() {
        SDL_SetRenderClipRect(&renderer, clipped ? &clip : nullptr);
        SDL_SetRenderDrawBlendMode(&renderer, blend);
        SDL_SetRenderDrawColorFloat(&renderer, r, g, b, a);
    }
    bool within(SDL_Rect bounds) {
        SDL_Rect result = bounds;
        if (clipped && !SDL_GetRectIntersection(&clip, &bounds, &result))
            return false;
        check(SDL_SetRenderClipRect(&renderer, &result));
        return true;
    }
};
} // namespace
struct ExpandedMap::State : std::enable_shared_from_this<ExpandedMap::State> {
    SDL_Renderer *renderer;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent;
    GatewaySelection gateway;
    std::uint32_t seed, now = 0, lastPhase = 0;
    std::uint64_t revision = 0;
    unsigned phase = 0;
    bool force, started = false, failed = false, cancelled = false, invoking = false, connected = false;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    WorldMapViewport camera;
    WorldMapViewportView viewport;
    std::unique_ptr<WorldMapLayout> layout;
    std::vector<Input> observed;
    std::vector<Node> nodes;
    std::vector<WorldPoint> route;
    std::array<std::shared_ptr<Button>, 10> controls;
    std::map<std::string, std::shared_ptr<Button>, std::less<>> locations;
    std::vector<std::shared_ptr<Button>> registrationOrder;
    std::array<MapText, 10> captions;
    MapText connectText, disconnectText, statusText;
    std::array<std::string, 10> tips;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    ButtonBackgrounds backgrounds;
    TextRenderer legacy, shaped;
    Rgb foreground, background;
    CaptionReveal reveal;
    std::optional<TextBox> statusBox;
    std::optional<CatalogSelection> statusSelection;
    std::weak_ptr<Button> ownedDialog;
    std::optional<std::string> error;
    std::optional<Request> pending, call;
    std::optional<Effect> staged;
    SoundCommandQueue sounds;

    State(SDL_Renderer &output, const IcuData &runtime, const ContentSet &packs, std::string language,
          const FontSet &faces, const Theme &theme, ButtonManager &manager, MessageBox &dialogs, GameSession &owner,
          const SessionState &initial, const Resources &resources, int width, std::uint32_t uiSeed, bool localized,
          ScriptCancellation token)
        : renderer(&output), data(runtime), content(&packs), fonts(&faces), buttons(&manager), messages(&dialogs),
          session(&owner), locale(std::move(language)), agent(initial.profile.registration.name),
          gateway(initial.profile.gateway), seed(uiSeed), force(localized), cancellation(std::move(token)),
          camera(width), viewport(output, resources, gateway.defcon, camera), backgrounds(output, theme),
          legacy(output, faces.get(FontRole::Small)), shaped(output, faces.cascade(FontRole::Small)),
          foreground(theme.color("DefaultText").rgb()), background(theme.color("Background").rgb()), reveal(runtime) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        const auto *model = session->state();
        return !stopped() && started && buttons->contains(controls[0]) && model && session->revision() == revision &&
                       model->profile.registration.name == agent && model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void retire() {
        cancelled = true;
        sounds.clear();
        pending.reset();
        if (instance)
            instance->cancel();
        closeOwned();
        for (const auto &control : controls)
            buttons->remove(control);
        for (const auto &[key, control] : locations)
            buttons->remove(control);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        instance->cancel();
        sounds.clear();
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
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = "org.hackerelite.base:" + std::string(key);
        return args.empty() ? content->catalogs().lookup(locale, id) : content->catalogs().format(locale, id, args);
    }
    MapText text(CatalogSelection value, bool payload = false) const {
        MapText result;
        if (value.message.text.size() > 65536)
            throw std::runtime_error("Map text exceeds 65536 bytes");
        result.legacy = !force && locale == "en" && value.provider == "org.hackerelite.base" &&
                        value.message.locale == "en" &&
                        std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
        if (result.legacy && payload)
            value.message.text.resize(std::min<std::size_t>(63, value.message.text.size()));
        result.text = value.message.text;
        if (result.legacy) {
            if (splitTextLines(result.text).size() != 1)
                throw std::runtime_error("Map text requires one line");
            const auto &font = fonts->get(FontRole::Small);
            font.shapeRun(result.text, {TextDirection::LeftToRight, "Latn", "en"});
            result.width = font.layoutLegacy(result.text).width;
        } else {
            result.shaped = prepareTextLine(data, result.text, value.message.locale, "worldmap.text", *fonts,
                                            {0, 0, camera.bounds().w, 13}, FontRole::Small);
            const auto &line = result.shaped->lines.front();
            result.width = line.right - line.left;
            result.height = std::max(13, result.shaped->above + result.shaped->below);
            result.baseline = (result.height - result.shaped->above - result.shaped->below) / 2 + result.shaped->above;
        }
        return result;
    }
    MapText sessionText(const SessionText &value) const {
        return text(content->format(value.behavior, locale, value.key, value.arguments), true);
    }
    bool current(const Request &request) const {
        const auto *model = live();
        if (!model || model->route != request.route || model->connected != request.connected ||
            (request.value.action == ExpandedMapAction::Load && model->savedRoute != request.saved))
            return false;
        if (request.location) {
            const auto values = inputs(*model);
            const auto found =
                std::ranges::find_if(values, [&](const auto &v) { return v.address == request.location->address; });
            if (found == values.end() || !(*found == *request.location))
                return false;
        }
        return true;
    }
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Expanded map accepts one effect per activation");
        staged = std::move(effect);
    }
    void position() {
        for (const auto &node : nodes) {
            if (node.input.local)
                continue;
            const auto point = camera.project(node.input.point);
            const auto found = locations.find(node.input.address);
            if (found != locations.end() && buttons->contains(found->second))
                found->second->bounds = {point.x - 3, point.y - 3, 7, 7};
        }
    }
    void activate(std::string_view name, std::string address = {}) {
        const auto *model = live();
        if (!model || failed || pending || messages->visible())
            return;
        if (invoking)
            throw std::logic_error("Expanded map activation is already running");
        Request clicked{{ExpandedMapAction::Close, address}, model->route, model->savedRoute, model->connected, {}};
        if (!address.empty()) {
            const auto values = inputs(*model);
            const auto found = std::ranges::find_if(values, [&](const auto &v) { return v.address == address; });
            if (found == values.end() || found->local)
                return;
            clicked.location = *found;
        }
        call = clicked;
        invoking = true;
        struct Invocation {
            State &state;
            explicit Invocation(State &s) : state(s) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                state.invoking = false;
                state.sounds.discardStaged();
                state.staged.reset();
                state.call.reset();
            }
        } invocation(*this);
        try {
            float proposed = camera.zoom();
            if (name == "zoom-in" || name == "zoom-out")
                proposed =
                    static_cast<float>(static_cast<long double>(camera.zoom()) + (name == "zoom-in" ? .1f : -.1f));
            else if (name == "zoom") {
                const auto pointer = buttons->pointerPosition();
                if (!pointer)
                    return;
                const auto b = controls[5]->bounds;
                proposed = static_cast<float>(static_cast<long double>(pointer->x - b.x) / b.w * 3 + 1);
            }
            const std::array<ScriptValue, 5> args{std::string(name), address, model->connected,
                                                  std::int64_t(model->route.size()), double(proposed)};
            instance->invoke("activate", args, cancellation);
            if (stopped() || !current(*call) || !staged)
                return;
            if (auto request = std::get_if<ExpandedMapRequest>(&*staged)) {
                clicked.value = *request;
                if (request->action != ExpandedMapAction::Edit)
                    clicked.location.reset();
                pending = std::move(clicked);
            } else if (auto zoom = std::get_if<float>(&*staged)) {
                auto candidate = camera;
                candidate.setZoom(*zoom);
                viewport.prepare(candidate);
                camera = candidate;
                position();
            } else if (auto change = std::get_if<RouteChange>(&*staged)) {
                auto candidate = *session->state();
                auto &target = change->target == RouteChange::Target::Route ? candidate.route : candidate.savedRoute;
                target = change->addresses;
                candidate.validate(*content);
                std::optional<CaptionReveal> caption;
                if (change->status) {
                    caption.emplace(data, reveal.text());
                    caption->start(change->status->selected.message.text, now, change->status->duration);
                }
                sounds.preparePublication();
                invoking = false;
                if (change->target == RouteChange::Target::Route)
                    refresh(candidate, weak_from_this());
                // All validation/allocation precedes publication; the remaining moves cannot throw.
                static_assert(std::is_nothrow_move_assignable_v<CaptionReveal>);
                static_assert(std::is_nothrow_move_assignable_v<std::optional<CatalogSelection>>);
                static_assert(std::is_nothrow_move_constructible_v<SoundCommand>);
                auto &liveTarget = change->target == RouteChange::Target::Route ? session->state()->route
                                                                                : session->state()->savedRoute;
                liveTarget.swap(target);
                if (caption) {
                    reveal = std::move(*caption);
                    statusSelection = std::move(change->status->selected);
                }
                sounds.publish();
            } else {
                auto status = std::get<Status>(std::move(*staged));
                reveal.start(status.selected.message.text, now, status.duration);
                statusSelection = std::move(status.selected);
            }
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void fixedPointer(unsigned index, PointerAction action, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        if (action == PointerAction::Move) {
            buttons->highlight(control);
            buttons->requestTooltip(control->tooltip, now);
        } else if (index > 1 && action == PointerAction::Down)
            buttons->press(control);
        else if (index > 1 && action == PointerAction::Up)
            activate(actions[index]);
    }
    void locationPointer(const std::string &address, PointerAction action, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        const auto found = locations.find(address);
        if (found == locations.end() || found->second != control)
            return;
        const auto pointer = buttons->pointerPosition();
        if (pointer && !SDL_PointInRect(&*pointer, &controls[0]->bounds))
            return;
        if (action == PointerAction::Move) {
            buttons->highlight(control);
            buttons->requestTooltip(control->tooltip, now);
        } else if (address != "127.0.0.1") {
            if (action == PointerAction::Down)
                buttons->press(control);
            else
                activate("location", address);
        }
    }
    void refresh(const SessionState &model, const std::weak_ptr<State> &weak) {
        auto values = inputs(model);
        std::vector<WorldPoint> nextRoute;
        for (const auto &address : model.route)
            nextRoute.push_back(model.findHost(address)->location);
        auto nextCaption = (model.connected ? disconnectText : connectText).text;
        auto nextTip = model.connected ? catalog("map.disconnect.tooltip").message.text : tips[8];
        if (values != observed) {
            std::vector<Node> next;
            unsigned temporary = 0;
            for (const auto &input : values) {
                const std::array<ScriptValue, 5> args{std::int64_t(input.display), input.saved, input.routed,
                                                      input.local, input.referenced};
                const auto style = std::get<std::string>(instance->invoke("present", args, cancellation));
                if (style == "hidden")
                    continue;
                const Rgb color = style == "white"    ? Rgb{255, 255, 255}
                                  : style == "orange" ? Rgb{255, 127, 0}
                                                      : Rgb{0, 255, 0};
                if (style != "white" && style != "orange" && style != "green")
                    throw std::runtime_error("Unknown map marker style");
                auto name = sessionText(input.name), owner = sessionText(input.owner);
                auto ip = text(catalog("map.location.ip", {{"address", input.address}}));
                owner = text(catalog("map.location.owner", {{"owner", owner.text}}));
                const bool temp = !input.local && !(input.saved && input.display);
                const auto id = temp ? "worldmaptempcon " + std::to_string(temporary++) : "worldmap " + input.address;
                const auto tooltip = input.local ? catalog("map.location.localhost-tooltip")
                                                 : catalog("map.location.tooltip", {{"address", input.address}});
                buttons->validateTooltip(tooltip.message.text);
                const int width = std::min(camera.bounds().w - 2, std::max(ip.width, owner.width) + 10);
                const int height = ip.legacy && owner.legacy ? 26 : ip.height + owner.height + 6;
                auto panel = std::make_unique<ImageTexture>(
                    *renderer, makeButtonBackground(width, height, {8 / 255.f, 20 / 255.f, 0},
                                                    {8 / 255.f, 20 / 255.f, 124 / 255.f}));
                next.push_back({input, std::move(name), std::move(ip), std::move(owner), color, temp,
                                tooltip.message.text, id, width, height, std::move(panel)});
            }
            const auto matching = [](const Node &a, const Node &b) {
                return a.input.address == b.input.address && a.input.point == b.input.point &&
                       a.name.width == b.name.width && a.name.height == b.name.height;
            };
            const auto sameGroup = [&](bool temp) {
                const auto count = [&](const auto &list) {
                    return std::ranges::count_if(list, [&](const auto &node) { return node.temporary == temp; });
                };
                if (count(next) != count(nodes))
                    return false;
                for (const auto &node : next)
                    if (node.temporary == temp && !std::ranges::any_of(nodes, [&](const auto &old) {
                            return old.temporary == temp && matching(node, old);
                        }))
                        return false;
                return true;
            };
            const bool full = !layout || !sameGroup(false), sameTemporary = !full && sameGroup(true);
            auto candidate = full ? std::make_unique<WorldMapLayout>(camera.bounds(), seed)
                                  : std::make_unique<WorldMapLayout>(*layout);
            if (!full && !sameTemporary)
                candidate->removeTemporary();
            const WorldMapViewport unzoomed(camera.bounds().w + 46);
            for (const auto &node : next)
                if (full || (!sameTemporary && node.temporary)) {
                    const auto p = unzoomed.project(node.input.point);
                    candidate->addLocation(node.input.address, {p.x - 3, p.y - 3},
                                           WorldMapLayout::LabelSize{node.name.width, node.name.height},
                                           node.temporary);
                }
            if (full)
                candidate->finish([] { return static_cast<std::uint32_t>(SDL_GetTicks()); });
            for (const auto &node : next) {
                const auto existing = buttons->get(node.controlId);
                const bool own =
                    std::ranges::any_of(locations, [&](const auto &pair) { return pair.second == existing; });
                if (existing && !own)
                    throw std::runtime_error("Map location control is already owned");
            }
            std::vector<std::shared_ptr<Button>> removed;
            for (const auto &[address, control] : locations) {
                if (!std::ranges::any_of(next, [&](const auto &node) {
                        return node.input.address == address && node.controlId == control->id();
                    }))
                    removed.push_back(control);
            }
            ButtonManager::Replacement replacement(*buttons, removed);
            struct Registration {
                State &state;
                std::map<std::string, std::shared_ptr<Button>, std::less<>> controls;
                bool committed = false;
                explicit Registration(State &s) : state(s) {}
                Registration(const Registration &) = delete;
                ~Registration() {
                    if (committed)
                        return;
                    for (const auto &[address, control] : controls) {
                        const auto old = state.locations.find(address);
                        if (old == state.locations.end() || old->second != control)
                            state.buttons->remove(control);
                    }
                }
            } registration(*this);
            std::vector<const Node *> controlOrder;
            for (const auto &address : model.links) {
                const auto node = std::ranges::find_if(
                    next, [&](const auto &n) { return n.input.address == address && !n.temporary && !n.input.local; });
                if (node != next.end())
                    controlOrder.push_back(&*node);
            }
            for (const auto &node : next)
                if (std::find(controlOrder.begin(), controlOrder.end(), &node) == controlOrder.end())
                    controlOrder.push_back(&node);
            std::vector<std::pair<std::shared_ptr<Button>, SDL_Rect>> positions;
            for (const auto *value : controlOrder) {
                const auto &node = *value;
                const auto p = camera.project(node.input.point);
                const auto old = locations.find(node.input.address);
                auto control = buttons->add(node.controlId, {p.x - 3, p.y - 3, 7, 7});
                try {
                    registration.controls.emplace(node.input.address, control);
                } catch (...) {
                    if (old == locations.end() || old->second != control)
                        buttons->remove(control);
                    throw;
                }
                if (!node.input.local || old == locations.end() || old->second != control)
                    positions.emplace_back(control, SDL_Rect{p.x - 3, p.y - 3, 7, 7});
                if (old == locations.end() || old->second != control || observed.empty()) {
                    control->caption =
                        node.input.local ? catalog("map.location.localhost").message.text : node.input.address;
                    control->tooltip = node.tooltip;
                    for (const auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
                        const std::weak_ptr<Button> button = control;
                        control->on(event, [weak, button, address = node.input.address, event](Button &) {
                            if (auto owner = weak.lock())
                                owner->locationPointer(address, event, button.lock());
                        });
                    }
                }
            }
            if (stopped())
                throw std::runtime_error("Map preparation cancelled");
            // Retained controls keep their callbacks and interaction. New controls are complete before this point.
            for (const auto &[control, bounds] : positions)
                control->bounds = bounds;
            replacement.commit(ButtonManager::Replacement::Interaction::Retain);
            locations = std::move(registration.controls);
            registration.committed = true;
            layout = std::move(candidate);
            nodes = std::move(next);
            observed = std::move(values);
        }
        connected = model.connected;
        route = std::move(nextRoute);
        controls[8]->caption = std::move(nextCaption);
        controls[8]->tooltip = std::move(nextTip);
    }
    void drawText(const MapText &part, SDL_Rect bounds, int baseline, Rgb color, const RenderState &outer) {
        if (part.text.empty())
            return;
        SDL_Rect clip = bounds;
        if (outer.clipped && !SDL_GetRectIntersection(&clip, &outer.clip, &clip))
            return;
        check(SDL_SetRenderClipRect(renderer, &clip));
        if (part.legacy)
            legacy.drawLegacy(part.text, bounds.x, baseline, color);
        else {
            const auto &line = part.shaped->lines.front();
            shaped.drawShaped(line.shaped.runs, bounds.x - line.left, baseline, color);
        }
    }
    void draw() {
        if (stopped() || !buttons->contains(controls[0]) || (started && !live()))
            return;
        RenderState restore(*renderer);
        check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));
        const auto bounds = camera.bounds();
        if (buttons->contains(controls[0]))
            viewport.draw(camera);
        if (restore.within(bounds)) {
            RenderState mapClip(*renderer);
            const auto scroll = camera.scroll();
            const int dx = static_cast<int>(static_cast<long double>(bounds.w) * scroll.x),
                      dy = static_cast<int>(static_cast<long double>(bounds.h) * scroll.y);
            const auto point = [&](SDL_Point base) {
                return SDL_Point{
                    static_cast<int>(static_cast<long double>(base.x - bounds.x - dx) * camera.zoom() + bounds.x),
                    static_cast<int>(static_cast<long double>(base.y - bounds.y - dy) * camera.zoom() + bounds.y)};
            };
            for (const auto &location : layout->locations()) {
                const auto node =
                    std::ranges::find_if(nodes, [&](const auto &n) { return n.input.address == location.address; });
                if (node == nodes.end())
                    throw std::logic_error("Map label lost its location");
                if (location.label) {
                    const auto p = point(location.base);
                    const auto r = *location.label;
                    const SDL_Rect textBounds{p.x + r.x - location.base.x, p.y + r.y - location.base.y, r.w, r.h};
                    if (textBounds.x >= 0 && textBounds.y >= 0)
                        drawText(node->name, textBounds, textBounds.y + node->name.baseline, {255, 255, 255}, mapClip);
                }
            }
            for (const auto &location : layout->locations()) {
                const auto node =
                    std::ranges::find_if(nodes, [&](const auto &n) { return n.input.address == location.address; });
                const auto p = point(location.base);
                if (p.x >= 0 && p.y >= 0 && restore.within(bounds)) {
                    check(SDL_SetRenderDrawColor(renderer, node->color.r, node->color.g, node->color.b, 255));
                    const SDL_FRect rect{float(p.x), float(p.y), 7, 7};
                    check(SDL_RenderFillRect(renderer, &rect));
                }
            }
            if (restore.within(bounds)) {
                std::vector<SDL_Point> points;
                for (const auto p : route)
                    points.push_back(camera.project(p));
                const auto pixels = mapRoutePixels(points, mapRoutePatterns[phase], 2);
                check(SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255));
                if (!pixels.empty())
                    check(SDL_RenderFillRects(renderer, pixels.data(), static_cast<int>(pixels.size())));
            }
            for (const auto &node : nodes) {
                const auto control = locations.at(node.input.address);
                const auto b = control->bounds;
                const SDL_Rect extent{b.x - 2, b.y - 2, b.w + 4, b.h + 4};
                SDL_Rect intersection;
                if (!buttons->contains(control) || buttons->state(control) == ButtonState::Normal ||
                    !SDL_GetRectIntersection(&bounds, &extent, &intersection) ||
                    !SDL_RectsEqual(&extent, &intersection))
                    continue;
                const int x = std::min(std::max(0, b.x - 15), bounds.x + bounds.w - node.popupWidth - 2);
                const int y = std::min(std::max(0, b.y + 20), bounds.y + bounds.h - node.popupHeight - 2);
                if (!restore.within(bounds))
                    continue;
                node.panel->draw(x, y, ImageDrawMode::Opaque);
                check(SDL_SetRenderDrawColor(renderer, 81, 138, 215, 255));
                const SDL_FRect border{float(x), float(y), float(node.popupWidth + 1), float(node.popupHeight + 1)};
                check(SDL_RenderRect(renderer, &border));
                const int first = node.ip.legacy && node.owner.legacy ? y + 10 : y + 3 + node.ip.baseline;
                const int second =
                    node.ip.legacy && node.owner.legacy ? y + 20 : y + 3 + node.ip.height + node.owner.baseline;
                drawText(node.ip, {x + 5, y, node.popupWidth - 10, node.popupHeight}, first, {255, 255, 255}, mapClip);
                drawText(node.owner, {x + 5, y, node.popupWidth - 10, node.popupHeight}, second, {255, 255, 255},
                         mapClip);
            }
        }
        for (unsigned i = 1; i < controls.size(); ++i) {
            const auto control = controls[i];
            if (!buttons->contains(control) || !restore.within(control->bounds))
                continue;
            const auto b = control->bounds;
            if (i == 1) {
                check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
                const SDL_FRect clear{float(b.x), float(b.y), float(b.w), float(b.h)};
                check(SDL_RenderFillRect(renderer, &clear));
                if (statusText.legacy) {
                    int baseline = b.y + 10;
                    for (const auto &line : wrapLegacyText(statusText.text, b.w, fonts->get(FontRole::Small))) {
                        legacy.drawLegacy(line, b.x + 10, baseline, foreground);
                        baseline += 15;
                    }
                } else if (statusBox) {
                    int baseline = b.y + 2 + statusBox->above;
                    for (const auto &line : statusBox->lines) {
                        const int x = line.rightToLeft ? b.x + b.w - 10 - line.right : b.x + 10 - line.left;
                        shaped.drawShaped(line.shaped.runs, x, baseline, foreground);
                        baseline += statusBox->lineHeight;
                    }
                }
            } else if (i == 9) {
                const auto state = buttons->state(control);
                close[state == ButtonState::Pressed       ? 2
                      : state == ButtonState::Highlighted ? 1
                                                          : 0]
                    ->draw(b.x, b.y, b.w, b.h, ImageDrawMode::Blend);
            } else if (i == 5) {
                check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
                const SDL_FRect clear{float(b.x), float(b.y), float(b.w), float(b.h)};
                check(SDL_RenderFillRect(renderer, &clear));
                check(SDL_SetRenderDrawColor(renderer, 81, 138, 215, 255));
                for (int x = 0; x < b.w; ++x) {
                    const SDL_FRect column{float(b.x + x), float(b.y + 5), 1, float(x * 5 / b.w + 1)};
                    check(SDL_RenderFillRect(renderer, &column));
                }
                const float offset =
                    static_cast<float>(static_cast<long double>(camera.zoom() - 1) * (b.w - 4) / 3 + 2);
                const SDL_FRect marker{float(std::floor(b.x + offset - 1 + .5f)), float(b.y), 2, float(b.h)};
                check(SDL_SetRenderDrawColor(renderer, 0, 0, 178, 255));
                check(SDL_RenderFillRect(renderer, &marker));
            } else {
                backgrounds.button(b, buttons->state(control));
                const auto &part = i == 8 ? connected ? disconnectText : connectText : captions[i];
                const int x = part.legacy ? b.x + b.w / 2 - part.width / 2 : b.x + (b.w - part.width) / 2;
                const int baseline = part.legacy ? b.y + b.h / 2 + 2 : b.y + (b.h - part.height) / 2 + part.baseline;
                RenderState buttonClip(*renderer);
                drawText(part, {x, b.y, part.width, b.h}, baseline, foreground, buttonClip);
            }
        }
    }
};

ExpandedMap::ExpandedMap(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                         const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                         GameSession &session, const SessionState &initial, const Resources &resources, int width,
                         std::uint32_t seed, bool force, ScriptCancellation cancellation) {
    initial.validate(content);
    const auto selected = content.behavior(behavior);
    const std::map<std::string, std::pair<std::vector<ScriptKind>, ScriptKind>, std::less<>> expected{
        {"present",
         {{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean},
          ScriptKind::String}},
        {"advance", {{ScriptKind::Integer}, ScriptKind::Boolean}},
        {"activate",
         {{ScriptKind::String, ScriptKind::String, ScriptKind::Boolean, ScriptKind::Integer, ScriptKind::Number},
          ScriptKind::Nil}}};
    if (selected.declaration.stateSchema || !selected.requirements.contains("desktop-expanded-map-v1") ||
        selected.declaration.exports.size() != expected.size())
        throw std::runtime_error(
            "Expanded map requires desktop-expanded-map-v1 and transient present/advance/activate exports");
    for (const auto &[name, signature] : expected) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || found->second.arguments != signature.first ||
            found->second.result != signature.second)
            throw std::runtime_error("Expanded map export signature is invalid");
    }
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("Expanded map controls are already owned");
    if (buttons.get("worldmap 127.0.0.1"))
        throw std::runtime_error("Localhost map control is already owned");
    _state = std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, messages,
                                     session, initial, resources, width, seed, force, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        auto state = weak.lock();
        if (!state || !state->live() || !state->invoking || !state->call || !state->current(*state->call))
            throw std::runtime_error("Expanded map hosts require a live activate call");
        return state;
    };
    std::vector<ScriptHostFunction> hosts{
        {"request",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             const auto operation = action(std::get<std::string>(args[0]));
             const auto address = std::get<std::string>(args[1]);
             if ((operation == ExpandedMapAction::Edit &&
                  (address.empty() || !s->call->location || s->call->location->address != address)) ||
                 (operation != ExpandedMapAction::Edit && !address.empty()) ||
                 (s->call->connected && (operation == ExpandedMapAction::Edit || operation == ExpandedMapAction::Load ||
                                         operation == ExpandedMapAction::Reset)) ||
                 (operation == ExpandedMapAction::Disconnect && !s->call->connected) ||
                 (operation == ExpandedMapAction::Connect && s->call->connected))
                 throw std::runtime_error("Expanded map request is outside the active connection context");
             s->stage(ExpandedMapRequest{operation, address});
             return {};
         }},
        {"set_zoom",
         {ScriptKind::Number},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             const double value = std::get<double>(args[0]);
             if (!std::isfinite(value))
                 throw std::runtime_error("Map zoom must be finite");
             s->stage(static_cast<float>(std::clamp(value, 1.0, 4.0)));
             return {};
         }},
        {"status",
         {ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> args) -> ScriptValue {
             auto s = owner();
             const auto rate = std::get<std::int64_t>(args[1]);
             auto selected = s->content->lookup(behavior, s->locale, std::get<std::string>(args[0]));
             (void)s->text(selected);
             const auto count = TextBuffer(s->data, selected.message.text).graphemes();
             if (rate < 1 || rate > 60000 || !count || count * std::uint64_t(rate) >= 0x80000000ULL)
                 throw std::runtime_error("Map status reveal timing is invalid");
             Status status{std::move(selected), static_cast<std::uint32_t>(count * rate)};
             auto change = s->staged ? std::get_if<RouteChange>(&*s->staged) : nullptr;
             if (change) {
                 if (change->status)
                     throw std::runtime_error("Route change accepts one status caption");
                 change->status = std::move(status);
             } else
                 s->stage(std::move(status));
             return {};
         }}};
    if (selected.requirements.contains("desktop-route-snapshot-v1"))
        hosts.push_back({"save_route", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
                             auto s = owner();
                             s->stage(RouteChange{RouteChange::Target::SavedRoute, s->call->route, {}});
                             return {};
                         }});
    if (selected.requirements.contains("desktop-route-edit-v1")) {
        const auto clickedAddress = [owner](const std::string &address) {
            auto s = owner();
            if (!s->call->location || address != s->call->location->address || address == "127.0.0.1")
                throw std::runtime_error("Route address must be the clicked non-localhost location");
            return s;
        };
        hosts.push_back({"route_contains",
                         {ScriptKind::String},
                         ScriptKind::Boolean,
                         [clickedAddress](std::span<const ScriptValue> args) -> ScriptValue {
                             const auto &address = std::get<std::string>(args[0]);
                             auto s = clickedAddress(address);
                             if (s->staged)
                                 throw std::runtime_error("Route query must precede its effect");
                             return std::ranges::find(s->call->route, address) != s->call->route.end();
                         }});
        hosts.push_back({"change_route",
                         {ScriptKind::String, ScriptKind::String},
                         ScriptKind::Nil,
                         [owner, clickedAddress](std::span<const ScriptValue> args) -> ScriptValue {
                             auto s = owner();
                             if (s->call->connected)
                                 throw std::runtime_error("Connected routes cannot be edited");
                             const auto &operation = std::get<std::string>(args[0]);
                             const auto &address = std::get<std::string>(args[1]);
                             auto route = s->call->route;
                             if (operation == "append" || operation == "remove") {
                                 (void)clickedAddress(address);
                                 const auto found = std::ranges::find(route, address);
                                 if (operation == "append") {
                                     if (found != route.end())
                                         throw std::runtime_error("Route already includes this location");
                                     route.push_back(address);
                                 } else {
                                     if (found == route.end())
                                         throw std::runtime_error("Route does not include this location");
                                     route.erase(found);
                                 }
                             } else {
                                 if (!address.empty() || (operation != "reset" && operation != "load"))
                                     throw std::runtime_error("Unknown route operation or unexpected address");
                                 route = {"127.0.0.1"};
                                 if (operation == "load") {
                                     s->call->value.action = ExpandedMapAction::Load;
                                     if (!s->call->saved.empty())
                                         route = s->call->saved;
                                 }
                             }
                             s->stage(RouteChange{RouteChange::Target::Route, std::move(route), {}});
                             return {};
                         }});
        hosts.push_back({"play_sound",
                         {ScriptKind::String, ScriptKind::Number},
                         ScriptKind::Nil,
                         [owner](std::span<const ScriptValue> args) -> ScriptValue {
                             auto s = owner();
                             const auto change = s->staged ? std::get_if<RouteChange>(&*s->staged) : nullptr;
                             if (!change || change->target != RouteChange::Target::Route)
                                 throw std::runtime_error("Map sound requires a staged route edit");
                             const auto gain = std::get<double>(args[1]);
                             if (!std::isfinite(gain) || gain < 0 || gain > 1)
                                 throw std::runtime_error("Map sound gain must be finite within 0..1");
                             s->sounds.stage(PlaySound{Detail::audioResourceKey(std::get<std::string>(args[0])),
                                                       static_cast<float>(gain)});
                             return {};
                         }});
    }
    _state->instance = content.activate(behavior, std::move(hosts), _state->cancellation);
    auto &s = *_state;
    const std::array stems{"", "", "save", "load", "zoom-out", "zoom", "zoom-in", "cancel", "connect", "close"};
    for (unsigned i = 2; i < ids.size(); ++i) {
        if (i != 9)
            s.captions[i] = s.text(s.catalog("map.expanded." + std::string(stems[i]) + ".label"));
        s.tips[i] = s.catalog("map.expanded." + std::string(stems[i]) + ".tooltip").message.text;
        buttons.validateTooltip(s.tips[i]);
    }
    s.connectText = s.captions[8];
    s.disconnectText = s.text(s.catalog("map.disconnect.label"));
    for (unsigned i = 0; i < 3; ++i) {
        const std::string path = "graphics/close" + std::string(std::array{"", "_h", "_c"}[i]) + ".tif";
        auto image = decodeTiff(resources.read(path), path);
        image.setAlpha(.85f);
        s.close[i] = std::make_unique<ImageTexture>(renderer, image);
    }
    const auto b = s.camera.bounds();
    const int y = b.y + b.h + 5;
    const std::array rectangles{b,
                                SDL_Rect{235, y - 2, 340, 25},
                                SDL_Rect{20, y, 50, 15},
                                SDL_Rect{75, y, 50, 15},
                                SDL_Rect{150, y, 15, 15},
                                SDL_Rect{170, y, 50, 15},
                                SDL_Rect{225, y, 15, 15},
                                SDL_Rect{455, y, 70, 15},
                                SDL_Rect{530, y, 70, 15},
                                SDL_Rect{605, y + 1, 13, 13}};
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = buttons.add(ids[i], rectangles[i]);
        s.controls[i] = control;
        control->caption = s.captions[i].text;
        control->tooltip = s.tips[i];
        for (const auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
            const std::weak_ptr<Button> button = control;
            control->on(event, i == 1 ? Button::Callback{} : Button::Callback([weak, button, i, event](Button &) {
                            if (auto owner = weak.lock())
                                owner->fixedPointer(i, event, button.lock());
                        }));
        }
        if (i == 0) {
            const auto point = s.camera.project(initial.findHost("127.0.0.1")->location);
            const auto local = buttons.add("worldmap 127.0.0.1", {point.x - 3, point.y - 3, 7, 7});
            try {
                s.locations.emplace("127.0.0.1", local);
            } catch (...) {
                buttons.remove(local);
                throw;
            }
        }
    }
    s.refresh(initial, weak);
}
std::vector<std::shared_ptr<Button>> ExpandedMap::registrations() const {
    if (_state->buttons->contains(_state->controls[0])) {
        std::vector<std::shared_ptr<Button>> result;
        for (const auto &entry : _state->buttons->drawing()) {
            const auto control = _state->buttons->get(entry.button->id());
            const bool fixed = std::ranges::find(_state->controls, control) != _state->controls.end();
            const bool location =
                std::ranges::any_of(_state->locations, [&](const auto &pair) { return pair.second == control; });
            if (fixed || location)
                result.push_back(control);
        }
        _state->registrationOrder = std::move(result);
    }
    return _state->registrationOrder;
}
MapAnimation ExpandedMap::animation() const noexcept { return {_state->phase, _state->lastPhase}; }
void ExpandedMap::setAnimation(MapAnimation value) noexcept {
    _state->phase = value.phase;
    _state->lastPhase = value.boundary;
}
void ExpandedMap::prepareResume(const SessionState &model) {
    if (_state->stopped() || _state->failed)
        throw std::runtime_error("Expanded map is retired or failed");
    _state->refresh(model, _state);
    const auto local = _state->locations.find("127.0.0.1");
    if (local != _state->locations.end()) {
        const auto point = _state->camera.project(model.findHost("127.0.0.1")->location);
        local->second->bounds = {point.x - 3, point.y - 3, 7, 7};
    }
}
void ExpandedMap::clearStatus() noexcept {
    _state->sounds.clear();
    _state->reveal.cancel();
    _state->statusSelection.reset();
    _state->statusText.text.clear();
    _state->statusBox.reset();
    _state->controls[1]->caption.clear();
}
ExpandedMap::~ExpandedMap() { cancel(); }
void ExpandedMap::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->started = true;
    }
}
void ExpandedMap::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void ExpandedMap::event(const SDL_Event &event, std::uint32_t now) {
    if (!_state->live())
        return;
    _state->now = now;
    _state->buttons->event(*_state->renderer, event);
}
void ExpandedMap::update(std::uint32_t now) {
    auto &s = *_state;
    const auto *model = s.live();
    if (!model || s.failed)
        return;
    s.now = now;
    try {
        s.refresh(*model, _state);
        if (s.statusSelection) {
            s.reveal.update(now);
            if (s.statusText.text != s.reveal.text()) {
                auto selected = *s.statusSelection;
                selected.message.text = s.reveal.text();
                s.statusText = s.text(std::move(selected));
                if (!s.statusText.legacy) {
                    const auto b = s.controls[1]->bounds;
                    s.statusBox = prepareTextBox(s.data, s.statusText.text, s.statusSelection->message.locale,
                                                 "worldmap.status", *s.fonts, {b.x + 10, b.y + 2, b.w - 20, b.h - 4},
                                                 FontRole::Small, TextAlignment::Start);
                } else
                    s.statusBox.reset();
                s.controls[1]->caption = s.statusText.text;
            }
        }
        if (!model->speed)
            return;
        s.layout->update();
        if (auto pointer = s.buttons->pointerPosition()) {
            if (s.camera.pan(*pointer, now))
                s.position();
        }
        const std::array<ScriptValue, 1> args{std::int64_t(now - s.lastPhase)};
        if (std::get<bool>(s.instance->invoke("advance", args, s.cancellation)) && !s.stopped()) {
            s.phase = (s.phase + 1) % mapRoutePatterns.size();
            s.lastPhase = now;
        }
    } catch (const std::exception &why) {
        s.fail(why);
    }
}
void ExpandedMap::draw() { _state->draw(); }
bool ExpandedMap::animating() const {
    const auto *model = _state->live();
    return model && !_state->failed && (model->speed || _state->reveal.active());
}
std::optional<ExpandedMapRequest> ExpandedMap::takeRequest() {
    auto request = std::exchange(_state->pending, {});
    try {
        return request && _state->current(*request) ? std::optional(request->value) : std::nullopt;
    } catch (const std::exception &why) {
        _state->fail(why);
        return {};
    }
}
std::optional<std::string> ExpandedMap::takeError() { return std::exchange(_state->error, {}); }
std::vector<SoundCommand> ExpandedMap::takeSoundCommands() {
    auto commands = _state->sounds.take();
    return _state->live() && !_state->failed ? std::move(commands) : std::vector<SoundCommand>{};
}
void ExpandedMap::cancel() {
    if (_state)
        _state->retire();
}
} // namespace HackerElite
