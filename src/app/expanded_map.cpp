// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/expanded_map.h"
#include "app/game_entry.h"
#include "app/view_audio.h"
#include "ui/view_image.h"
#include "ui/render_state.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/legacy_text.h"
#include "game/access_codes.h"
#include "game/session_command.h"
#include "ui/map_route.h"
#include "ui/map_trace.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/world_map_layout.h"
#include "ui/world_map_viewport.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <type_traits>
#include <utility>

namespace HackerElite {
namespace {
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
        if (model.findHost(address) && std::find(order.begin(), order.end(), address) == order.end())
            order.push_back(address);
    for (const auto &host : model.hosts)
        if (host.display > 2 || host.location.x < 0 || host.location.x >= 594 || host.location.y < 0 ||
            host.location.y >= 315)
            throw std::runtime_error("Invalid expanded map location");
    std::set<std::string_view, std::less<>> references;
    for (const auto &message : model.messages)
        references.insert(message.links.begin(), message.links.end());
    for (const auto &mission : model.missions)
        references.insert(mission.links.begin(), mission.links.end());
    std::vector<Input> result;
    result.reserve(order.size());
    for (const auto &address : order) {
        const auto *host = model.findHost(address);
        if (!host)
            throw std::runtime_error("Invalid expanded map location");
        result.push_back({address, host->location, host->name, host->owner, host->display, address == "127.0.0.1",
                          std::find(model.links.begin(), model.links.end(), address) != model.links.end(),
                          std::find(model.route.begin(), model.route.end(), address) != model.route.end(),
                          references.contains(address)});
    }
    return result;
}
int accountSecurity(const SessionState &model, std::string_view address) {
    const SessionComputer *computer = nullptr;
    int best = -1;
    for (const auto &stored : model.codes) {
        if (stored.address != address || stored.lanNode)
            continue;
        const auto code = parseAccessCode(stored.value);
        if (!code)
            continue;
        if (!computer) {
            computer = model.computerAt(address);
            if (!computer)
                return -1;
        }
        std::string name(code->key), password(code->code);
        std::ranges::replace(name, ';', '.');
        std::ranges::replace(password, ';', '.');
        const auto &records = computer->records.entries();
        const auto account = std::ranges::find_if(records, [&](const DataRecord &record) {
            const auto *recordName = record.field("Name"), *recordPassword = record.field("Password");
            return recordName && recordPassword && *recordName == name && *recordPassword == password;
        });
        if (account == records.end())
            continue;
        const auto *security = account->field("Security");
        if (!security)
            continue;
        const auto *start = security->c_str();
        char *end;
        const auto level = std::strtoll(start, &end, 10);
        if (end != start && level >= std::numeric_limits<std::int32_t>::min() &&
            level <= std::numeric_limits<std::int32_t>::max() && level != -1 && (best == -1 || level < best))
            best = static_cast<int>(level);
    }
    return best;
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
    std::shared_ptr<const ImageTexture> panel;
    int access = -1;
};
struct Control {
    std::shared_ptr<Button> button;
    MapText caption;
    std::array<std::unique_ptr<ImageTexture>, 3> images;
};
struct Request {
    ExpandedMapAction action;
    std::vector<std::string> route;
    bool connected;
    std::optional<Input> location;
};
struct Status {
    CatalogSelection selected;
    std::uint32_t duration;
};
} // namespace
struct ExpandedMap::State : std::enable_shared_from_this<ExpandedMap::State> {
    SDL_Renderer *renderer;
    IcuData data;
    GameEntry::Form form;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent;
    GatewaySelection gateway;
    std::uint32_t seed, now = 0, lastPhase = 0;
    std::optional<std::uint32_t> lastAccess;
    std::uint64_t revision = 0;
    unsigned phase = 0;
    bool force, started = false, failed = false, cancelled = false, connected = false;
    ScriptCancellation cancellation;
    std::optional<WorldMapViewport> camera;
    std::optional<WorldMapViewportView> viewport;
    std::unique_ptr<WorldMapLayout> layout;
    std::vector<Input> observed;
    std::vector<Node> nodes;
    std::vector<WorldPoint> route;
    std::vector<std::string> routeAddresses;
    std::shared_ptr<Button> surface, statusField, slider, connection;
    std::vector<Control> controls;
    std::string locationAction, connectTip, disconnectTip;
    std::uint32_t interval = 0, revealRate = 0;
    float zoomStep = 0;
    std::optional<PlaySound> transition, editSound;
    std::map<std::string, std::shared_ptr<Button>, std::less<>> locations;
    std::vector<std::shared_ptr<Button>> registrationOrder;
    MapText disconnectText, statusText;
    std::string connectLabel;
    ButtonBackgrounds backgrounds;
    TextRenderer legacy, shaped;
    Rgb foreground, background;
    CaptionReveal reveal;
    std::optional<TextBox> statusBox;
    std::optional<CatalogSelection> statusSelection;
    std::weak_ptr<Button> ownedDialog;
    std::optional<std::string> error;
    std::optional<Request> pending;
    SoundCommandQueue sounds;

    State(SDL_Renderer &output, const IcuData &runtime, const ContentSet &packs, std::string language,
          const FontSet &faces, const Theme &theme, ButtonManager &manager, MessageBox &dialogs, GameSession &owner,
          const SessionState &initial, std::uint32_t uiSeed, bool localized,
          ScriptCancellation token)
        : renderer(&output), data(runtime), form(packs, "map.expanded", "", "Expanded map"),
          fonts(&faces), buttons(&manager), messages(&dialogs),
          session(&owner), locale(std::move(language)), agent(initial.profile.registration.name),
          gateway(initial.profile.gateway), seed(uiSeed), force(localized), cancellation(std::move(token)),
          backgrounds(output, theme),
          legacy(output, faces.get(FontRole::Small)), shaped(output, faces.cascade(FontRole::Small)),
          foreground(theme.color("DefaultText").rgb()), background(theme.color("Background").rgb()), reveal(runtime) {}
    ~State() { retire(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        const auto *model = session->state();
        return !stopped() && started && buttons->contains(surface) && model && session->revision() == revision &&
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
        closeOwned();
        buttons->remove(surface);
        for (const auto &control : controls)
            buttons->remove(control.button);
        for (const auto &[key, control] : locations)
            buttons->remove(control);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        sounds.clear();
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->showError(form.content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.title"),
                                form.content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = "hacker-elite:" + std::string(key);
        return args.empty() ? form.content.catalogs().lookup(locale, id) : form.content.catalogs().format(locale, id, args);
    }
    MapText text(CatalogSelection value, bool payload = false) const {
        MapText result;
        if (value.message.text.size() > 65536)
            throw std::runtime_error("Map text exceeds 65536 bytes");
        result.legacy = !force && locale == "en" && value.provider == "hacker-elite" &&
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
                                            {0, 0, camera->bounds().w, 13}, FontRole::Small);
            const auto &line = result.shaped->lines.front();
            result.width = line.right - line.left;
            result.height = std::max(13, result.shaped->above + result.shaped->below);
            result.baseline = (result.height - result.shaped->above - result.shaped->below) / 2 + result.shaped->above;
        }
        return result;
    }
    MapText sessionText(const SessionText &value) const {
        return text(form.content.format(value.behavior, locale, value.key, value.arguments), true);
    }
    void compose(const Resources &resources, int width, const SessionState &initial) {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        std::size_t bytes = 0, images = 0;
        const auto catalogText = [&](const ScriptValue &key) {
            return form.content.viewText(form.target, locale, string(key));
        };
        const auto tip = [&](const ScriptValue &key) {
            auto value = catalogText(key).message.text;
            buttons->validateTooltip(value);
            return value;
        };
        const auto add = [&](const std::string &id, SDL_Rect box) {
            if (id.empty() || id.size() > 256 || id.find('\0') != id.npos || id.starts_with("worldmap ") ||
                id.starts_with("worldmaptempcon ") || buttons->get(id) || box.x + box.w > width)
                throw std::runtime_error("Invalid or duplicate expanded map control");
            return buttons->add(id, box);
        };
        const auto addSurface = [&](Args a) -> ScriptValue {
            const auto box = region(a.subspan(2));
            locationAction = string(a[6]);
            if (surface || box.w < 32 || box.h < 32 || locationAction.empty() || locationAction.size() > 128 ||
                buttons->get("worldmap 127.0.0.1"))
                throw std::runtime_error("Invalid expanded map surface");
            interval = number(a[7], 0, 60000);
            camera.emplace(box);
            viewport.emplace(*renderer, loadViewImage(resources, string(a[1]), 100, images++, bytes), *camera);
            surface = add(string(a[0]), box);
            surface->on(PointerAction::Move, [weak = weak_from_this()](Button &) {
                if (auto owner = weak.lock())
                    owner->fixedPointer({}, PointerAction::Move, owner->surface);
            });
            surface->on(PointerAction::Down, {});
            surface->on(PointerAction::Up, {});
            const auto point = camera->project(initial.findHost("127.0.0.1")->location);
            auto &local = locations["127.0.0.1"];
            local = buttons->add("worldmap 127.0.0.1", {point.x - 3, point.y - 3, 7, 7});
            return {};
        };
        const auto item = [&](Args a, std::size_t geometry) -> Control & {
            if (!surface || controls.size() >= 32) throw std::runtime_error("Unexpected expanded map control");
            auto &control = controls.emplace_back();
            control.button = add(string(a[0]), region(a.subspan(geometry)));
            return control;
        };
        const auto bind = [&](Control &control, const std::string &action, const ScriptValue &tooltip) {
            if (action.empty() || action.size() > 128) throw std::runtime_error("Invalid expanded map action");
            control.button->tooltip = tip(tooltip);
            const std::weak_ptr<Button> button = control.button;
            for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                control.button->on(event, [weak = weak_from_this(), event, button, action](Button &) {
                    if (auto owner = weak.lock()) owner->fixedPointer(action, event, button.lock());
                });
        };
        const auto field = [&](Args a) -> ScriptValue {
            auto &control = item(a, 1);
            if (statusField || control.button->bounds.w <= 20 || control.button->bounds.h <= 4)
                throw std::runtime_error("Invalid expanded map status field");
            statusField = control.button;
            revealRate = number(a[5], 1, 60000);
            for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                statusField->on(event, {});
            return {};
        };
        const auto button = [&](Args a) -> ScriptValue {
            auto &control = item(a, 1);
            control.caption = text(catalogText(a[6]));
            control.button->caption = control.caption.text;
            bind(control, string(a[5]), a[7]);
            if (a.size() == 9) {
                if (slider || control.button->bounds.w < 5) throw std::runtime_error("Invalid map zoom slider");
                slider = control.button;
                zoomStep = number(a[8], 1, 300) / 100.f;
            }
            return {};
        };
        const auto alternate = [&](Args a) -> ScriptValue {
            if (controls.empty() || connection || controls.back().button == slider ||
                controls.back().button == statusField || controls.back().images[0])
                throw std::runtime_error("Connection labels require a button");
            connection = controls.back().button;
            connectLabel = connection->caption;
            connectTip = connection->tooltip;
            disconnectText = text(catalogText(a[0]));
            disconnectTip = tip(a[1]);
            return {};
        };
        const auto image = [&](Args a) -> ScriptValue {
            auto &control = item(a, 4);
            const int opacity = number(a[8], 0, 100);
            for (std::size_t i = 0; i < control.images.size(); ++i) {
                auto pixels = loadViewImage(resources, string(a[i + 1]), opacity, images++, bytes);
                control.images[i] = std::make_unique<ImageTexture>(*renderer, pixels);
            }
            bind(control, string(a[9]), a[10]);
            return {};
        };
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(width), gateway.defcon};
        const auto result = form.content.invokeView(form.target, "compose", args, {
            {"surface", {String, String, Integer, Integer, Integer, Integer, String, Integer}, Nil, addSurface},
            {"status", {String, Integer, Integer, Integer, Integer, Integer}, Nil, field},
            {"button", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil, button},
            {"slider", {String, Integer, Integer, Integer, Integer, String, String, String, Integer}, Nil, button},
            {"connected", {String, String}, Nil, alternate},
            {"image", {String, String, String, String, Integer, Integer, Integer, Integer, Integer, String, String}, Nil, image},
            ViewAudio::cue("transition_sound", transition), ViewAudio::cue("edit_sound", editSound)});
        if (result != "form" || !surface || !statusField || !connection || stopped())
            throw std::runtime_error("Incomplete expanded map");
    }
    bool current(const Request &request) const {
        const auto *model = live();
        if (!model || model->route != request.route || model->connected != request.connected)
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
    Status status(std::string_view key) const {
        auto selected = form.content.viewText(form.target, locale, key);
        (void)text(selected);
        const auto count = TextBuffer(data, selected.message.text).graphemes();
        if (!count || count * std::uint64_t(revealRate) >= 0x80000000ULL)
            throw std::runtime_error("Map status reveal timing is invalid");
        return {std::move(selected), static_cast<std::uint32_t>(count * revealRate)};
    }
    void position() {
        for (const auto &node : nodes) {
            if (node.input.local)
                continue;
            const auto point = camera->project(node.input.point);
            const auto found = locations.find(node.input.address);
            if (found != locations.end() && buttons->contains(found->second))
                found->second->bounds = {point.x - 3, point.y - 3, 7, 7};
        }
    }
    void zoom(std::string_view name) {
        if (!slider) throw std::runtime_error("Zoom requires a slider");
        auto candidate = *camera;
        if (name == "zoom") {
            const auto pointer = buttons->pointerPosition();
            if (!pointer) return;
            const auto b = slider->bounds;
            candidate.setZoom(static_cast<float>(static_cast<long double>(pointer->x - b.x) / b.w * 3 + 1));
        } else {
            const float delta = name == "zoom-in" ? zoomStep : -zoomStep;
            candidate.setZoom(static_cast<float>(static_cast<long double>(candidate.zoom()) + delta));
        }
        viewport->prepare(candidate);
        *camera = candidate;
        position();
    }
    void changeRoute(const ViewCommand &command, const Request &clicked, const SessionState &model) {
        const auto &name = command.name;
        auto route = clicked.route;
        if (name == "save") {
            auto message = status(command.argument);
            CaptionReveal caption(data, reveal.text());
            caption.start(message.selected.message.text, now, message.duration);
            SessionRouteEdit edit(*session, form.content, SessionRouteEdit::Target::SavedRoute, std::move(route));
            edit.commit(*session);
            static_assert(std::is_nothrow_move_assignable_v<CaptionReveal>);
            static_assert(std::is_nothrow_move_assignable_v<std::optional<CatalogSelection>>);
            reveal = std::move(caption);
            statusSelection = std::move(message.selected);
            return;
        }
        if (name == "load") {
            route = model.savedRoute;
        } else if (name == "reset") {
            route.resize(1);
        } else if ((name == "append" || name == "remove") && clicked.location) {
            const auto &address = clicked.location->address;
            const auto found = std::ranges::find(route, address);
            if (name == "append" && found == route.end()) route.push_back(address);
            else if (name == "remove" && found != route.end()) route.erase(found);
            else throw std::runtime_error("Invalid route membership change");
            if (editSound) sounds.stage(*editSound);
        } else {
            throw std::runtime_error("Invalid expanded map command");
        }
        SessionRouteEdit edit(*session, form.content, SessionRouteEdit::Target::Route, std::move(route));
        sounds.preparePublication();
        refresh(edit.state(), weak_from_this(), &edit);
        sounds.publish();
    }
    void activate(const std::string &action, const std::string &address = {}) {
        const auto *model = live();
        if (!model || failed || pending || messages->visible()) return;
        try {
            Request clicked{ExpandedMapAction::Close, model->route, model->connected, {}};
            if (!address.empty()) {
                const auto values = inputs(*model);
                const auto found = std::ranges::find(values, address, &Input::address);
                if (found == values.end() || found->local) return;
                clicked.location = *found;
            }
            const auto result = form.dispatch({"action", action}, clicked.connected, false, clicked.route.size() > 1,
                                              !model->savedRoute.empty(), clicked.location && clicked.location->routed);
            if (!result.command || !current(clicked)) return;
            const auto &command = *result.command;
            const auto &name = command.name;
            if (name != "status" && name != "save" && !command.argument.empty())
                throw std::runtime_error("Unexpected map command argument");
            if (name == "close" || name == "connect" || name == "disconnect") {
                if (name != "close") {
                    if ((name == "connect") == clicked.connected)
                        throw std::runtime_error("Map command conflicts with the connection state");
                    clicked.action = clicked.connected ? ExpandedMapAction::Disconnect : ExpandedMapAction::Connect;
                }
                pending = std::move(clicked);
            } else if (name == "zoom-in" || name == "zoom-out" || name == "zoom") {
                zoom(name);
            } else if (name == "status") {
                auto message = status(command.argument);
                reveal.start(message.selected.message.text, now, message.duration);
                statusSelection = std::move(message.selected);
            } else {
                changeRoute(command, clicked, *model);
            }
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void fixedPointer(const std::string &action, PointerAction event, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control)) return;
        if (event == PointerAction::Move) buttons->hover(control, now);
        else if (event == PointerAction::Down) buttons->press(control);
        else activate(action);
    }
    void locationPointer(const std::string &address, PointerAction action, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        const auto found = locations.find(address);
        if (found == locations.end() || found->second != control)
            return;
        const auto pointer = buttons->pointerPosition();
        if (pointer && !SDL_PointInRect(&*pointer, &surface->bounds))
            return;
        if (action == PointerAction::Move) {
            buttons->hover(control, now);
        } else if (address != "127.0.0.1") {
            if (action == PointerAction::Down)
                buttons->press(control);
            else
                activate(locationAction, address);
        }
    }
    void refresh(const SessionState &model, const std::weak_ptr<State> &weak, SessionRouteEdit *edit = nullptr) {
        const auto publishRoute = [&] {
            if (edit)
                edit->commit(*session);
        };
        auto values = inputs(model);
        auto nextAddresses = model.route;
        std::vector<WorldPoint> nextRoute;
        for (const auto &address : model.route)
            nextRoute.push_back(model.findHost(address)->location);
        auto nextCaption = model.connected ? disconnectText.text : connectLabel;
        auto nextTip = model.connected ? disconnectTip : connectTip;
        if (values != observed) {
            std::map<std::pair<int, int>, std::shared_ptr<const ImageTexture>> panels;
            for (const auto &node : nodes)
                panels[{node.popupWidth, node.popupHeight}] = node.panel;
            std::vector<Node> next;
            unsigned temporary = 0;
            for (const auto &input : values) {
                if (!(input.local || input.routed || (input.saved && input.display > 0)))
                    continue;
                const Rgb color = input.referenced    ? Rgb{0, 255, 0}
                                  : input.display == 2 ? Rgb{255, 127, 0}
                                                       : Rgb{255, 255, 255};
                auto name = sessionText(input.name), owner = sessionText(input.owner);
                auto ip = text(catalog("map.location.ip", {{"address", input.address}}));
                owner = text(catalog("map.location.owner", {{"owner", owner.text}}));
                const bool temp = !input.local && !(input.saved && input.display);
                const auto id = temp ? "worldmaptempcon " + std::to_string(temporary++) : "worldmap " + input.address;
                const auto tooltip = input.local ? catalog("map.location.localhost-tooltip")
                                                 : catalog("map.location.tooltip", {{"address", input.address}});
                buttons->validateTooltip(tooltip.message.text);
                const int width = std::min(camera->bounds().w - 2, std::max(ip.width, owner.width) + 10);
                const int height = ip.legacy && owner.legacy ? 26 : ip.height + owner.height + 6;
                auto &panel = panels[{width, height}];
                if (!panel)
                    panel = std::make_shared<ImageTexture>(
                        *renderer, makeButtonBackground(width, height, {8 / 255.f, 20 / 255.f, 0},
                                                        {8 / 255.f, 20 / 255.f, 124 / 255.f}));
                next.push_back({input, std::move(name), std::move(ip), std::move(owner), color, temp,
                                tooltip.message.text, id, width, height, panel,
                                input.local ? -1 : accountSecurity(model, input.address)});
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
            auto candidate = full ? std::make_unique<WorldMapLayout>(camera->bounds(), seed)
                                  : std::make_unique<WorldMapLayout>(*layout);
            if (!full && !sameTemporary)
                candidate->removeTemporary();
            const WorldMapViewport unzoomed(camera->bounds());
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
                const auto p = camera->project(node.input.point);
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
            publishRoute();
            for (const auto &[control, bounds] : positions)
                control->bounds = bounds;
            replacement.commit(ButtonManager::Replacement::Interaction::Retain);
            locations = std::move(registration.controls);
            registration.committed = true;
            layout = std::move(candidate);
            nodes = std::move(next);
            observed = std::move(values);
            if (lastAccess)
                lastAccess = now;
        } else {
            publishRoute();
        }
        connected = model.connected;
        route = std::move(nextRoute);
        routeAddresses = std::move(nextAddresses);
        connection->caption = std::move(nextCaption);
        connection->tooltip = std::move(nextTip);
    }
    void refreshAccess(const SessionState &model) {
        for (auto &node : nodes)
            if (!node.input.local)
                node.access = accountSecurity(model, node.input.address);
        if (lastAccess)
            lastAccess = now;
    }
    void drawAccessOutline(const SDL_Rect &bounds, const SDL_Rect &marker, int access) {
        const bool dashed = access > 1;
        const int margin = dashed ? 3 : 2;
        const int growth = dashed ? 5 : 3;
        const SDL_Rect outline{marker.x - margin, marker.y - margin, marker.w + growth, marker.h + growth};
        SDL_Rect intersection;
        if (!SDL_GetRectIntersection(&bounds, &outline, &intersection) || !SDL_RectsEqual(&outline, &intersection))
            return;

        const int left = outline.x, top = outline.y, right = left + outline.w - 1, bottom = top + outline.h - 1;
        const auto pattern = dashed ? mapRoutePatterns[phase] : 0xffffU;
        std::array<SDL_FPoint, 3 * 12> points;
        int count = 0;
        unsigned step = 0;
        const auto point = [&](int x, int y) {
            if (pattern & (1U << (step++ % 16)))
                points[count++] = {float(x), float(y)};
        };
        for (int y = bottom; y > top; --y)
            point(left, y);
        for (int x = left; x < right; ++x)
            point(x, top);
        for (int y = top; y <= bottom; ++y)
            point(right, y);
        check(SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255));
        check(SDL_RenderPoints(renderer, points.data(), count));
    }
    void drawText(const MapText &part, int x, int baseline, Rgb color) {
        if (part.text.empty())
            return;
        if (part.legacy)
            legacy.drawLegacy(part.text, x, baseline, color);
        else {
            const auto &line = part.shaped->lines.front();
            shaped.drawShaped(line.shaped.runs, x - line.left, baseline, color);
        }
    }
    void drawText(const MapText &part, SDL_Rect bounds, int baseline, Rgb color, RenderState &outer) {
        if (outer.within(bounds))
            drawText(part, bounds.x, baseline, color);
    }
    void draw() {
        if (stopped() || !buttons->contains(surface) || (started && !live()))
            return;
        RenderState restore(*renderer);
        check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));
        const auto bounds = camera->bounds();
        if (buttons->contains(surface))
            viewport->draw(*camera);
        if (restore.within(bounds)) {
            RenderState mapClip(*renderer);
            const auto scroll = camera->scroll();
            const int dx = static_cast<int>(static_cast<long double>(bounds.w) * scroll.x),
                      dy = static_cast<int>(static_cast<long double>(bounds.h) * scroll.y);
            const auto point = [&](SDL_Point base) {
                return SDL_Point{
                    static_cast<int>(static_cast<long double>(base.x - bounds.x - dx) * camera->zoom() + bounds.x),
                    static_cast<int>(static_cast<long double>(base.y - bounds.y - dy) * camera->zoom() + bounds.y)};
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
                    points.push_back(camera->project(p));
                const auto *model = live();
                const auto boundary = model && connected && model->route == routeAddresses
                    ? mapTraceBoundary(*session) : std::nullopt;
                drawMapRoute(*renderer, points, mapRoutePatterns[phase], 2, boundary);
            }
            for (const auto &node : nodes) {
                const auto control = locations.at(node.input.address);
                const auto b = control->bounds;
                if (node.access > 0 && buttons->contains(control) && restore.within(bounds))
                    drawAccessOutline(bounds, b, node.access);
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
        for (const auto &item : controls) {
            const auto &control = item.button;
            if (!buttons->contains(control) || !restore.within(control->bounds))
                continue;
            const auto b = control->bounds;
            if (control == statusField) {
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
            } else if (item.images[0]) {
                const auto index = static_cast<std::size_t>(buttons->state(control));
                item.images.at(index)->draw(b.x, b.y, b.w, b.h, ImageDrawMode::Blend);
            } else if (control == slider) {
                check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
                const SDL_FRect clear{float(b.x), float(b.y), float(b.w), float(b.h)};
                check(SDL_RenderFillRect(renderer, &clear));
                check(SDL_SetRenderDrawColor(renderer, 81, 138, 215, 255));
                for (int x = 0; x < b.w; ++x) {
                    const SDL_FRect column{float(b.x + x), float(b.y + 5), 1, float(x * 5 / b.w + 1)};
                    check(SDL_RenderFillRect(renderer, &column));
                }
                const float offset =
                    static_cast<float>(static_cast<long double>(camera->zoom() - 1) * (b.w - 4) / 3 + 2);
                const SDL_FRect marker{float(std::floor(b.x + offset - 1 + .5f)), float(b.y), 2, float(b.h)};
                check(SDL_SetRenderDrawColor(renderer, 0, 0, 178, 255));
                check(SDL_RenderFillRect(renderer, &marker));
            } else {
                backgrounds.button(b, buttons->state(control));
                const auto &part = control == connection && connected ? disconnectText : item.caption;
                const int x = part.legacy ? b.x + b.w / 2 - part.width / 2 : b.x + (b.w - part.width) / 2;
                const int baseline = part.legacy ? b.y + b.h / 2 + 2 : b.y + (b.h - part.height) / 2 + part.baseline;
                // Match the native button scissor. Glyph ink can extend beyond the centering width.
                drawText(part, x, baseline, foreground);
            }
        }
    }
};

ExpandedMap::ExpandedMap(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                         const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                         GameSession &session, const SessionState &initial, const Resources &resources, int width,
                         std::uint32_t seed, bool force, ScriptCancellation cancellation) {
    initial.validate(content);
    _state = std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, messages,
                                     session, initial, seed, force, std::move(cancellation));
    _state->compose(resources, width, initial);
    _state->refresh(initial, _state);
}
std::vector<std::shared_ptr<Button>> ExpandedMap::registrations() const {
    if (_state->buttons->contains(_state->surface)) {
        std::vector<std::shared_ptr<Button>> result;
        for (const auto &entry : _state->buttons->drawing()) {
            const auto control = _state->buttons->get(entry.button->id());
            const bool fixed = control == _state->surface ||
                               std::ranges::find(_state->controls, control, &Control::button) != _state->controls.end();
            const bool location =
                std::ranges::any_of(_state->locations, [&](const auto &pair) { return pair.second == control; });
            if (fixed || location)
                result.push_back(control);
        }
        _state->registrationOrder = std::move(result);
    }
    return _state->registrationOrder;
}
const std::optional<PlaySound> &ExpandedMap::transitionSound() const noexcept { return _state->transition; }
MapAnimation ExpandedMap::animation() const noexcept { return {_state->phase, _state->lastPhase}; }
void ExpandedMap::setAnimation(MapAnimation value) noexcept {
    _state->phase = value.phase;
    _state->lastPhase = value.boundary;
}
void ExpandedMap::prepareResume(const SessionState &model) {
    if (_state->stopped() || _state->failed)
        throw std::runtime_error("Expanded map is retired or failed");
    _state->refresh(model, _state);
    _state->refreshAccess(model);
    const auto local = _state->locations.find("127.0.0.1");
    if (local != _state->locations.end()) {
        const auto point = _state->camera->project(model.findHost("127.0.0.1")->location);
        local->second->bounds = {point.x - 3, point.y - 3, 7, 7};
    }
}
void ExpandedMap::clearStatus() noexcept {
    _state->sounds.clear();
    _state->reveal.cancel();
    _state->statusSelection.reset();
    _state->statusText.text.clear();
    _state->statusBox.reset();
    _state->statusField->caption.clear();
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
    if (!s.lastAccess)
        s.lastAccess = now;
    try {
        s.refresh(*model, _state);
        if (s.statusSelection) {
            s.reveal.update(now);
            if (s.statusText.text != s.reveal.text()) {
                auto selected = *s.statusSelection;
                selected.message.text = s.reveal.text();
                s.statusText = s.text(std::move(selected));
                if (!s.statusText.legacy) {
                    const auto b = s.statusField->bounds;
                    s.statusBox = prepareTextBox(s.data, s.statusText.text, s.statusSelection->message.locale,
                                                 "worldmap.status", *s.fonts, {b.x + 10, b.y + 2, b.w - 20, b.h - 4},
                                                 FontRole::Small, TextAlignment::Start);
                } else
                    s.statusBox.reset();
                s.statusField->caption = s.statusText.text;
            }
        }
        if (!model->speed)
            return;
        if (now - *s.lastAccess >= 5000)
            s.refreshAccess(*model);
        s.layout->update();
        if (auto pointer = s.buttons->pointerPosition()) {
            if (s.camera->pan(*pointer, now))
                s.position();
        }
        if (now - s.lastPhase > s.interval && !s.stopped()) {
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
std::optional<ExpandedMapAction> ExpandedMap::takeRequest() {
    auto request = std::exchange(_state->pending, {});
    try {
        return request && _state->current(*request) ? std::optional(request->action) : std::nullopt;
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
