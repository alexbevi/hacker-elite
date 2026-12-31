// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/expanded_map.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "app/view_canvas.h"
#include "app/view_poll_policy.h"
#include "ui/view_image.h"
#include "ui/render_state.h"
#include "ui/scaled_image.h"
#include "ui/caption_reveal.h"
#include "game/access_codes.h"
#include "game/session_command.h"
#include "ui/map_route.h"
#include "app/map_route_view.h"
#include "ui/world_map_layout.h"
#include "ui/world_map_viewport.h"
#include <algorithm>
#include <cmath>
#include <climits>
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
bool validControlId(std::string_view id) {
    return !id.empty() && id.size() <= 256 && id.find('\0') == id.npos;
}
bool same(const SessionText &a, const SessionText &b) {
    return a.behavior == b.behavior && a.key == b.key && a.arguments == b.arguments;
}
struct Input {
    std::string address;
    WorldPoint point;
    SessionText name, owner;
    unsigned display;
    bool local, saved, routed, mailLinked, missionLinked;
    bool operator==(const Input &b) const {
        return address == b.address && point == b.point && same(name, b.name) && same(owner, b.owner) &&
               display == b.display && local == b.local && saved == b.saved && routed == b.routed &&
               mailLinked == b.mailLinked && missionLinked == b.missionLinked;
    }
};
std::vector<Input> inputs(const SessionState &model) {
    if (model.route.empty() || model.route.front() != "127.0.0.1" || model.route.size() > 256 ||
        (model.connected && model.route.size() < 2))
        throw std::runtime_error("Invalid expanded map route");
    const std::set<std::string_view> routed(model.route.begin(), model.route.end());
    const std::set<std::string_view> saved(model.links.begin(), model.links.end());
    auto addresses = routed;
    addresses.insert(saved.begin(), saved.end());
    for (const auto &host : model.hosts)
        if (host.display > 2 || host.location.x < 0 || host.location.x >= 594 || host.location.y < 0 ||
            host.location.y >= 315)
            throw std::runtime_error("Invalid expanded map location");
    const auto linkedLocations = [](const auto &entries) {
        std::set<std::string_view, std::less<>> links;
        for (const auto &entry : entries)
            links.insert(entry.links.begin(), entry.links.end());
        return links;
    };
    const auto mailLinks = linkedLocations(model.messages);
    const auto missionLinks = linkedLocations(model.missions);
    std::vector<Input> result;
    result.reserve(addresses.size());
    for (const auto address : addresses) {
        const auto *host = model.findHost(address);
        if (!host) {
            if (routed.contains(address))
                throw std::runtime_error("Invalid expanded map route location");
            continue;
        }
        result.push_back({host->address, host->location, host->name, host->owner, host->display,
                          address == "127.0.0.1", saved.contains(address), routed.contains(address),
                          mailLinks.contains(address), missionLinks.contains(address)});
    }
    return result;
}

std::vector<std::size_t> selectLocationOrder(const ContentSet &content, const SessionState &model,
                                             const std::vector<Input> &values) {
    using enum ScriptKind;
    using namespace ViewArguments;
    using Args = std::span<const ScriptValue>;
    std::map<std::string_view, std::size_t> remaining;
    for (std::size_t i = 0; i < values.size(); ++i)
        remaining.emplace(values[i].address, i);
    std::vector<std::size_t> order;
    order.reserve(values.size());
    const auto source = [&](const std::vector<std::string> &list, Args a) {
        return list[number(a[0], 1, static_cast<int>(list.size())) - 1];
    };
    const std::array<ScriptValue, 2> args{std::int64_t(model.route.size()), std::int64_t(model.links.size())};
    ScriptLimits limits;
    limits.hostCalls = 1024;
    auto view = content.activateView("hacker-elite:expanded-map-location-order", {
        {"route", {Integer}, String, [&](Args a) { return source(model.route, a); }},
        {"link", {Integer}, String, [&](Args a) {
            auto address = source(model.links, a);
            return model.findHost(address) ? address : std::string{};
        }},
        {"include", {String}, Nil, [&](Args a) -> ScriptValue {
            auto entry = remaining.extract(string(a[0]));
            if (entry.empty())
                throw std::runtime_error("Invalid or duplicate map location");
            order.push_back(entry.mapped());
            return {};
        }},
    }, limits);
    const auto result = view->invoke("select", args);
    const auto *status = std::get_if<std::string>(&result);
    if (!status || *status != "ordered" || !remaining.empty() || order.empty() || !values[order.front()].local)
        throw std::runtime_error("Incomplete map location order or missing initial localhost");
    return order;
}

std::vector<std::string> planRouteEdit(const ContentSet &content, const std::string &action,
                                       const std::vector<std::string> &source, const std::string &clicked) {
    using enum ScriptKind;
    using namespace ViewArguments;
    using Args = std::span<const ScriptValue>;
    std::vector<std::string> proposed;
    proposed.reserve(source.size());
    const auto address = [&](Args a) -> const std::string & {
        return source[number(a[0], 1, static_cast<int>(source.size())) - 1];
    };
    const auto add = [&](const std::string &hop) -> ScriptValue {
        if (proposed.size() == 256)
            throw std::runtime_error("Expanded map route exceeds 256 hops");
        proposed.push_back(hop);
        return {};
    };
    ScriptLimits limits;
    limits.hostCalls = 768;
    auto view = content.activateView("hacker-elite:expanded-map-route-edit", {
        {"address", {Integer}, String, [&](Args a) { return address(a); }},
        {"keep", {Integer}, Nil, [&](Args a) { return add(address(a)); }},
        {"insert_clicked", {}, Nil, [&](Args) {
            if (action != "append" || clicked.empty())
                throw std::runtime_error("Only an append can insert the clicked location");
            return add(clicked);
        }},
    }, limits);
    const std::array<ScriptValue, 3> args{action, std::int64_t(source.size()), clicked};
    const auto result = view->invoke("plan", args);
    const auto *status = std::get_if<std::string>(&result);
    if (!status || *status != "route")
        throw std::runtime_error("Expanded map route planner did not return a route");
    return proposed;
}

void collectAccountLevels(const SessionState &model, std::string_view address, std::vector<int> &levels) {
    levels.clear();
    const SessionComputer *computer = nullptr;
    for (const auto &stored : model.codes) {
        if (stored.address != address || stored.lanNode)
            continue;
        const auto code = parseAccessCode(stored.value);
        if (!code)
            continue;
        if (!computer) {
            computer = model.computerAt(address);
            if (!computer)
                return;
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
            level <= std::numeric_limits<std::int32_t>::max())
            levels.push_back(static_cast<int>(level));
    }
}
struct HoverPanel {
    std::string topKey, topField, bottomKey, bottomField;
    Rgb start, end, border, ink;
    int x, y;
};
struct MarkerGeometry {
    SDL_Rect hit;
    SDL_Point hoverMargin;
    std::vector<SDL_Rect> fills;
};
enum class Outline { None, Solid, Dashed };
enum class MapFailure { Action, Hover, RouteDrawing, Update, Request, Count };
constexpr std::array<std::string_view, static_cast<std::size_t>(MapFailure::Count)> mapFailureNames{
    "action", "hover", "route-drawing", "update", "request",
};
struct OutlinePath {
    std::vector<SDL_Point> samples;
    SDL_Rect bounds;
    Rgb color;
    bool animated;
};
struct HoverPlacement {
    SDL_Rect marker;
    SDL_Point origin;
};
struct Node {
    Input input;
    RemoteText name;
    Rgb color;
    bool temporary;
    std::string caption, tooltip, controlId, action;
    int popupWidth, popupHeight;
    std::vector<ViewCanvas::PanelElement> panel;
    Outline outline;
    std::shared_ptr<Button> button;
    std::optional<HoverPlacement> placement;
};
std::vector<Node *> orderNewMarkers(const ContentSet &content, std::vector<Node> &nodes,
                                    const std::vector<std::string> &links) {
    std::vector<Node *> unregistered;
    for (auto &node : nodes)
        if (!node.button)
            unregistered.push_back(&node);
    if (unregistered.empty())
        return {};

    using enum ScriptKind;
    using namespace ViewArguments;
    using Args = std::span<const ScriptValue>;
    std::map<std::string_view, std::int64_t> linkRanks;
    for (std::size_t i = 0; i < links.size(); ++i)
        linkRanks.emplace(links[i], i + 1);
    const int count = static_cast<int>(unregistered.size());
    const auto index = [&](Args a) { return number(a[0], 1, count) - 1; };
    std::vector<bool> included(count);
    std::vector<Node *> order;
    order.reserve(count);
    ScriptLimits limits;
    limits.hostCalls = 1536;
    auto view = content.activateView("hacker-elite:expanded-map-marker-order", {
        {"temporary", {Integer}, Boolean, [&](Args a) { return unregistered[index(a)]->temporary; }},
        {"link_rank", {Integer}, Integer, [&](Args a) -> std::int64_t {
            const auto rank = linkRanks.find(unregistered[index(a)]->input.address);
            return rank == linkRanks.end() ? 0 : rank->second;
        }},
        {"include", {Integer}, Nil, [&](Args a) -> ScriptValue {
            const int i = index(a);
            if (included[i])
                throw std::runtime_error("Duplicate expanded map marker registration");
            included[i] = true;
            order.push_back(unregistered[i]);
            return {};
        }},
    }, limits);
    const std::array<ScriptValue, 1> args{std::int64_t(count)};
    const auto result = view->invoke("select", args);
    const auto *status = std::get_if<std::string>(&result);
    if (!status || *status != "ordered" || order.size() != unregistered.size())
        throw std::runtime_error("Incomplete expanded map marker registration order");
    return order;
}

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
enum MapMotion {
    Layout = 1,
    Pan = 2,
    Route = 4,
};
using MapMotionTable = std::array<std::array<int, 2>, 2>;

MapMotionTable selectMotion(const ContentSet &content) {
    auto policy = content.activateView("hacker-elite:expanded-map-motion");
    MapMotionTable table{};
    for (bool running : {false, true}) {
        for (bool hasPointer : {false, true}) {
            const std::array<ScriptValue, 2> facts{running, hasPointer};
            const int motion = ViewArguments::number(policy->invoke("select", facts), 0, Layout | Pan | Route);
            if (!hasPointer && (motion & Pan))
                throw std::runtime_error("Expanded map motion requires a pointer for panning");
            table[running][hasPointer] = motion;
        }
    }
    return table;
}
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
    std::uint32_t seed, now = 0, lastPan = 0;
    std::optional<std::uint32_t> lastAccess;
    std::uint64_t revision = 0;
    bool force, started = false, failed = false, cancelled = false, connected = false;
    ScriptCancellation cancellation;
    std::optional<WorldMapViewport> camera;
    std::optional<ScaledImage> surfaceImage;
    std::vector<ViewCanvas::SurfaceElement> surfaceDrawing;
    std::optional<SDL_FPoint> panDelta;
    std::unique_ptr<ScriptProgram> panPolicy;
    std::unique_ptr<WorldMapLayout> layout;
    int screenWidth = 0;
    HoverPanel hover{};
    MarkerGeometry markerGeometry{};
    std::array<OutlinePath, 2> outlinePaths;
    std::vector<SDL_Rect> labelClearance;
    std::unique_ptr<ScriptProgram> hoverPolicy;
    std::optional<SDL_Point> hoverOutput;
    std::uint32_t accessInterval = 0;
    std::optional<ViewPollPolicy> accessPoll;
    std::vector<int> matchedAccountLevels;
    std::unique_ptr<ScriptProgram> accountLevelPolicy;
    std::vector<int> observedAccess;
    std::vector<Input> observed;
    std::vector<std::string> observedLinks;
    std::vector<std::size_t> locationOrder;
    std::vector<Node> nodes;
    using DrawLayer = void (State::*)(RenderState &);
    std::vector<DrawLayer> drawLayers;
    MapMotionTable motion;
    MapRouteView routeView;
    MapRouteAnimation routeAnimation;
    std::vector<WorldPoint> route;
    std::vector<std::string> routeAddresses;
    std::shared_ptr<Button> surface, statusField, slider, connection;
    std::vector<std::shared_ptr<Button>> controls;
    std::unique_ptr<ViewCanvas> toolbar;
    std::optional<std::array<ViewCanvas::Caption, 2>> connectionCaptions;
    std::string defaultLocationAction, connectTip, disconnectTip;
    std::uint32_t interval = 0, revealRate = 0;
    std::unique_ptr<ScriptProgram> zoomPolicy;
    float zoomStep = 0;
    std::vector<ViewCanvas::Fill> sliderDrawing;
    std::optional<PlaySound> transition, editSound;
    std::shared_ptr<Button> localhost;
    std::vector<std::shared_ptr<Button>> registrationOrder;
    std::size_t statusIndex = 0;
    CaptionReveal reveal;
    std::optional<CatalogSelection> statusSelection;
    std::array<std::pair<CatalogSelection, CatalogSelection>, mapFailureNames.size()> failureFeedback;
    std::optional<std::string> error;
    std::optional<Request> pending;
    SoundCommandQueue sounds;

    State(SDL_Renderer &output, const IcuData &runtime, const ContentSet &packs, std::string language,
          const FontSet &faces, ButtonManager &manager, MessageBox &dialogs, GameSession &owner,
          const SessionState &initial, std::uint32_t uiSeed, bool localized,
          ScriptCancellation token, std::string_view route)
        : renderer(&output), data(runtime), form(packs, route, GameEntry::Form::Direct::Desktop, snapshot),
          fonts(&faces), buttons(&manager), messages(&dialogs),
          session(&owner), locale(std::move(language)), agent(initial.profile.registration.name),
          gateway(initial.profile.gateway), seed(uiSeed), force(localized), cancellation(std::move(token)),
          motion(selectMotion(packs)), routeAnimation(packs), reveal(runtime) {}
    ~State() { retire(); }
    int activeMotion(const SessionState &model, bool hasPointer) const {
        return motion[model.speed != 0][hasPointer];
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        const auto *model = session->state();
        return !stopped() && started && buttons->contains(surface) && model && session->revision() == revision &&
                       model->profile.registration.name == agent && model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    void retire() {
        cancelled = true;
        sounds.clear();
        pending.reset();
        if (toolbar)
            toolbar->cancelControls();
    }
    void fail(MapFailure phase, const std::exception &why) {
        if (failed)
            return;
        sounds.clear();
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        const auto &[title, body] = failureFeedback[static_cast<std::size_t>(phase)];
        toolbar->showError(title, body, now);
    }
    RemoteText text(CatalogSelection value, bool payload = false) const {
        if (value.message.text.size() > 65536)
            throw std::runtime_error("Map text exceeds 65536 bytes");
        const bool referenceEnglish = !force && locale == "en";
        if (referenceEnglish && payload && referenceText(value))
            value.message.text.resize(std::min<std::size_t>(63, value.message.text.size()));
        return prepareMeasuredLine(data, *fonts, value, FontRole::Small, 13, 7, referenceEnglish);
    }

    RemoteText sessionText(const SessionText &value) const {
        return text(form.content.format(value.behavior, locale, value.key, value.arguments), true);
    }
    void prepareFailureFeedback() {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        constexpr std::string_view target = "hacker-elite:expanded-map-failure";
        std::array<bool, mapFailureNames.size()> declared{};
        const auto view = form.content.activateView(target, {
            {"feedback", {String, String, String}, Nil, [&](Args args) -> ScriptValue {
                using ViewArguments::string;
                const auto phase = std::ranges::find(mapFailureNames, string(args[0]));
                if (phase == mapFailureNames.end())
                    throw std::runtime_error("Unknown expanded map failure phase");
                const auto index = std::size_t(phase - mapFailureNames.begin());
                if (declared[index])
                    throw std::runtime_error("Repeated expanded map failure feedback");
                failureFeedback[index] = {form.content.viewText(target, locale, string(args[1])),
                                          form.content.viewText(target, locale, string(args[2]))};
                declared[index] = true;
                return {};
            }},
        });
        if (!std::holds_alternative<std::monostate>(view->invoke("compose")) ||
            !std::ranges::all_of(declared, std::identity{}))
            throw std::runtime_error("Incomplete expanded map failure feedback");
    }
    void compose(const Resources &resources, const Theme &theme, int width, const SessionState &initial) {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        screenWidth = width;
        markerGeometry = selectMarkerGeometry();
        std::size_t bytes = 0, images = 0;
        const auto catalogText = [&](const ScriptValue &key) {
            return form.content.viewText(form.target, locale, string(key));
        };
        const auto tip = [&](const ScriptValue &key) {
            auto value = catalogText(key).message.text;
            buttons->validateTooltip(value);
            return value;
        };
        const ViewSource source(data, form.content, {*fonts, theme}, resources, locale, force);
        toolbar = std::make_unique<ViewCanvas>(*renderer, source, *buttons, *messages, form.target, now,
            [weak = weak_from_this()](const auto &control, std::string action) {
                const std::weak_ptr<Button> button = control;
                for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                    control->on(event, [weak, event, button, action](Button &) {
                        if (auto owner = weak.lock()) owner->fixedPointer(action, event, button.lock());
                    });
            });
        const auto canvas = toolbar->bindings();
        const auto invoke = [&](std::string_view name, Args a) {
            return std::ranges::find(canvas, name, &ScriptHostFunction::name)->call(a);
        };
        const auto checkControl = [&](Args a, std::size_t geometry, std::size_t action) {
            const auto &id = string(a[0]);
            const auto box = region(a.subspan(geometry));
            if (!surface || controls.size() >= 32 || id.starts_with("worldmap ") ||
                id.starts_with("worldmaptempcon ") || box.x + box.w > width ||
                string(a[action]).empty() || string(a[action + 1]).empty())
                throw std::runtime_error("Invalid expanded map toolbar control");
        };
        const auto addSurface = [&](Args a, std::string_view localId) -> ScriptValue {
            const auto box = region(a.subspan(2));
            defaultLocationAction = string(a[6]);
            const auto &id = string(a[0]);
            if (surface || box.w < 32 || box.h < 32 || box.x + box.w > width ||
                id.starts_with("worldmap ") || id.starts_with("worldmaptempcon ") ||
                defaultLocationAction.empty() || defaultLocationAction.size() > 128 || !validControlId(localId))
                throw std::runtime_error("Invalid expanded map surface");
            interval = number(a[7], 0, 60000);
            camera.emplace(box, selectCameraSettings(box));
            surfaceDrawing = selectSurfaceDrawing(box);
            surfaceImage.emplace(*renderer, loadViewImage(resources, string(a[1]), 100, images++, bytes),
                                 camera->scaledSize());
            surface = toolbar->registerControl(id, box);
            surface->on(PointerAction::Move, [weak = weak_from_this()](Button &) {
                if (auto owner = weak.lock())
                    owner->fixedPointer({}, PointerAction::Move, owner->surface);
            });
            surface->on(PointerAction::Down, {});
            surface->on(PointerAction::Up, {});
            localhost = toolbar->registerControl(std::string(localId),
                                                   markerBounds(initial.findHost("127.0.0.1")->location));
            bindLocation(localhost, "127.0.0.1");
            return {};
        };
        const auto statusFieldBinding = [&](Args a) -> ScriptValue {
            const auto box = region(a.subspan(2));
            const auto &id = string(a[0]);
            if (!surface || controls.size() >= 32 || statusField || box.w <= 20 || box.h <= 4 ||
                box.x + box.w > width || id.starts_with("worldmap ") || id.starts_with("worldmaptempcon "))
                throw std::runtime_error("Invalid expanded map status field");
            revealRate = number(a[6], 1, 60000);
            const std::array<ScriptValue, 8> fillArgs{a[0], a[1], a[2], a[3], a[4], a[5], std::string{}, std::string{}};
            invoke("fill", fillArgs);
            statusField = toolbar->registrations().back();
            controls.push_back(statusField);
            statusIndex = toolbar->bindFillCaption();
            return {};
        };
        const auto field = [&](Args a) -> ScriptValue {
            const std::array<ScriptValue, 7> args{a[0], std::string("Background"), a[1], a[2], a[3], a[4], a[5]};
            return statusFieldBinding(args);
        };
        const auto label = [&](Args a) -> ScriptValue {
            checkControl(a, 3, 7);
            if (string(a[2]) != "centered-clipped-button")
                throw std::runtime_error("Unsupported expanded map toolbar text style");
            invoke("text", a);
            controls.push_back(toolbar->registrations().back());
            return {};
        };
        const auto button = [&](Args a) -> ScriptValue {
            const std::array<ScriptValue, 9> textArgs{
                a[0], a[6], std::string("centered-clipped-button"), a[1], a[2], a[3], a[4], a[5], a[7]};
            return label(textArgs);
        };
        const auto addSlider = [&](Args a) -> ScriptValue {
            checkControl(a, 1, 5);
            if (slider || number(a[3], 1, 1024) < 5 || string(a[7]).empty())
                throw std::runtime_error("Invalid map zoom slider");
            const std::array<ScriptValue, 8> fillArgs{a[0], std::string("Background"), a[1], a[2], a[3], a[4], a[5], a[7]};
            invoke("fill", fillArgs);
            slider = toolbar->registrations().back();
            controls.push_back(slider);
            slider->caption = text(catalogText(a[6])).text;
            zoomStep = number(a[8], 1, 300) / 100.f;
            return {};
        };
        const auto alternate = [&](Args a) -> ScriptValue {
            if (controls.empty() || connection || controls.back() == slider || controls.back() == statusField)
                throw std::runtime_error("Connection labels require a button");
            connection = controls.back();
            connectionCaptions = toolbar->alternateCaptions(connection, catalogText(a[0]));
            connectTip = connection->tooltip;
            disconnectTip = tip(a[1]);
            return {};
        };
        const auto image = [&](Args a) -> ScriptValue {
            checkControl(a, 4, 9);
            number(a[8], 0, 100);
            if (images + 3 > 16)
                throw std::runtime_error("Expanded map image budget exceeded");
            images += 3;
            invoke("image", a);
            if (bytes + toolbar->imageBytes() > viewImageByteBudget)
                throw std::runtime_error("Expanded map image budget exceeded");
            invoke("fit_image", {});
            invoke("blend_image", {});
            controls.push_back(toolbar->registrations().back());
            return {};
        };
        const auto panel = [&](Args a) -> ScriptValue {
            if (!hover.topKey.empty() || string(a[0]).empty() || string(a[2]).empty())
                throw std::runtime_error("Invalid map hover panel");
            hover = {string(a[0]), string(a[1]), string(a[2]), string(a[3]),
                     packedColor(a[4]), packedColor(a[5]), packedColor(a[6]), packedColor(a[7]),
                     number(a[8], -1024, 1024), number(a[9], -768, 768)};
            return {};
        };
        const auto poll = [&](Args a) -> ScriptValue {
            if (accessInterval) throw std::runtime_error("Duplicate map account interval");
            accessInterval = number(a[0], 1, 60000);
            return {};
        };
        const std::array<ScriptValue, 3> args{form.page, std::int64_t(width), gateway.defcon};
        const auto result = form.content.invokeView(form.target, "compose", args, {
            {"surface", {String, String, Integer, Integer, Integer, Integer, String, Integer}, Nil, [&](Args a) {
                return addSurface(a, "worldmap 127.0.0.1");
            }},
            {"surface_with_localhost", {String, String, Integer, Integer, Integer, Integer, String, Integer, String},
             Nil, [&](Args a) { return addSurface(a, string(a[8])); }},
            {"status", {String, Integer, Integer, Integer, Integer, Integer}, Nil, field},
            {"status_field", {String, String, Integer, Integer, Integer, Integer, Integer}, Nil, statusFieldBinding},
            {"button", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil, button},
            {"text", {String, String, String, Integer, Integer, Integer, Integer, String, String}, Nil, label},
            {"slider", {String, Integer, Integer, Integer, Integer, String, String, String, Integer}, Nil, addSlider},
            {"connected", {String, String}, Nil, alternate},
            {"image", {String, String, String, String, Integer, Integer, Integer, Integer, Integer, String, String}, Nil, image},
            {"hover", {String, String, String, String, Integer, Integer, Integer, Integer, Integer, Integer}, Nil, panel},
            {"account_poll", {Integer}, Nil, poll},
            ViewAudio::cue("transition_sound", transition), ViewAudio::cue("edit_sound", editSound)});
        if (result != "form" || !surface || !statusField || !connection ||
            hover.topKey.empty() || !accessInterval || stopped())
            throw std::runtime_error("Incomplete expanded map");
        prepareFailureFeedback();
        preparePanPolicy();
        selectDrawLayers();
        selectOutlinePaths();
        prepareAccountLevelPolicy();
        labelClearance = selectLabelClearance();
        hoverPolicy = form.content.activateView("hacker-elite:expanded-map-hover", {
            {"place", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                if (hoverOutput)
                    throw std::runtime_error("Expanded map hover panel has more than one origin");
                hoverOutput = SDL_Point{number(a[0], INT_MIN, INT_MAX), number(a[1], INT_MIN, INT_MAX)};
                return {};
            }},
        });
        const std::array<std::string, 1> hoverExports{"place"};
        hoverPolicy->requireExports(hoverExports);
        if (slider) {
            zoomPolicy = form.content.activateView("hacker-elite:expanded-map-zoom");
            const std::array<std::string, 1> exports{"select"};
            zoomPolicy->requireExports(exports);
        }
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
        (void)toolbar->prepareCaption(statusIndex, selected, RemoteTextStyle::ClippedStatus);
        const auto count = TextBuffer(data, selected.message.text).graphemes();
        if (!count || count * std::uint64_t(revealRate) >= 0x80000000ULL)
            throw std::runtime_error("Map status reveal timing is invalid");
        return {std::move(selected), static_cast<std::uint32_t>(count * revealRate)};
    }
    void showStatus(const std::string &caption) {
        auto selected = *statusSelection;
        selected.message.text = caption;
        toolbar->publishCaption(toolbar->prepareCaption(statusIndex, selected, RemoteTextStyle::ClippedStatus));
    }
    SDL_Rect markerBounds(SDL_Point point) const {
        const auto hit = markerGeometry.hit;
        return {point.x + hit.x, point.y + hit.y, hit.w, hit.h};
    }
    SDL_Rect markerBounds(WorldPoint location) const {
        return markerBounds(camera->project(location));
    }
    void position() {
        for (const auto &node : nodes)
            if (!node.input.local && buttons->contains(node.button))
                node.button->bounds = markerBounds(node.input.point);
    }
    std::unique_ptr<ScriptProgram> activatePanPolicy() {
        using enum ScriptKind;
        return form.content.activateView("hacker-elite:expanded-map-edge-pan", {
            {"scroll", {Number, Number}, Nil, [this](std::span<const ScriptValue> args) -> ScriptValue {
                if (panDelta)
                    throw std::runtime_error("Expanded map edge pan requires at most one scroll request");
                const auto delta = [](const auto &arg) {
                    const auto value = std::get<double>(arg);
                    if (!std::isfinite(value) || std::abs(value) > 1.0)
                        throw std::runtime_error("Expanded map scroll delta is outside the supported range");
                    return static_cast<float>(value);
                };
                panDelta = SDL_FPoint{delta(args[0]), delta(args[1])};
                return {};
            }},
        });
    }

    std::optional<SDL_FPoint> selectPan(ScriptProgram &policy, SDL_Point pointer, std::uint32_t elapsed) {
        const auto bounds = camera->bounds();
        const std::array<ScriptValue, 5> facts{
            std::int64_t(pointer.x) - bounds.x, std::int64_t(pointer.y) - bounds.y,
            std::int64_t(bounds.w), std::int64_t(bounds.h), std::int64_t(elapsed)};
        panDelta.reset();
        if (!std::holds_alternative<std::monostate>(policy.invoke("select", facts)))
            throw std::runtime_error("Expanded map edge pan must return nil");
        return std::exchange(panDelta, std::nullopt);
    }

    void preparePanPolicy() {
        const auto bounds = camera->bounds();
        const auto probe = activatePanPolicy();
        selectPan(*probe, {bounds.x + bounds.w, bounds.y + bounds.h}, std::numeric_limits<std::uint32_t>::max());
        panPolicy = activatePanPolicy();
    }

    void pan(SDL_Point pointer) {
        const auto delta = selectPan(*panPolicy, pointer, now - lastPan);
        if (!delta)
            return;
        if (camera->scrollBy(delta->x, delta->y))
            position();
        lastPan = now;
    }

    std::vector<ViewCanvas::Fill> prepareSlider(const WorldMapViewport &candidate) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        const auto bounds = slider->bounds;
        std::vector<ViewCanvas::Fill> drawing;
        const auto view = form.content.activateView("hacker-elite:expanded-map-slider", {
            {"rect", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                const int x = number(a[0], 0, bounds.w - 1);
                const int y = number(a[1], 0, bounds.h - 1);
                const int w = number(a[2], 1, bounds.w - x);
                const int h = number(a[3], 1, bounds.h - y);
                drawing.emplace_back(SDL_Rect{x, y, w, h}, packedColor(a[4]));
                return {};
            }},
        }, ScriptLimits{.hostCalls = 64});
        const auto &range = candidate.settings();
        const std::array<ScriptValue, 6> args{std::int64_t(bounds.x), std::int64_t(bounds.w),
                                              std::int64_t(bounds.h), double(candidate.zoom()),
                                              double(range.minZoom), double(range.maxZoom)};
        if (!std::holds_alternative<std::monostate>(view->invoke("paint", args)))
            throw std::runtime_error("Expanded map slider paint must return nil");
        return drawing;
    }

    void prepareCamera(const WorldMapViewport &candidate) {
        auto drawing = slider ? prepareSlider(candidate) : std::vector<ViewCanvas::Fill>{};
        surfaceImage->prepare(candidate.scaledSize());
        *camera = candidate;
        sliderDrawing = std::move(drawing);
    }

    void zoom(const std::string &action) {
        if (!slider) throw std::runtime_error("Zoom requires a slider");
        ScriptValue offset;
        if (const auto pointer = buttons->pointerPosition())
            offset = std::int64_t(pointer->x) - slider->bounds.x;
        const auto &range = camera->settings();
        const std::array<ScriptValue, 7> args{
            action, double(camera->zoom()), offset, std::int64_t(slider->bounds.w), double(zoomStep),
            double(range.minZoom), double(range.maxZoom)};
        const auto result = zoomPolicy->invoke("select", args);
        if (std::holds_alternative<std::monostate>(result))
            return;
        double target;
        if (const auto *integer = std::get_if<std::int64_t>(&result))
            target = double(*integer);
        else if (const auto *number = std::get_if<double>(&result))
            target = *number;
        else
            throw std::runtime_error("Expanded map zoom must return a number or nil");
        if (!std::isfinite(target) || std::abs(target) > std::numeric_limits<float>::max())
            throw std::runtime_error("Expanded map zoom is outside the camera's numeric range");

        auto candidate = *camera;
        candidate.setZoom(static_cast<float>(target));
        prepareCamera(candidate);
        position();
    }
    void changeRoute(const ViewCommand &command, const Request &clicked, const SessionState &model) {
        const auto &name = command.name;
        if (name == "save") {
            auto message = status(command.argument);
            CaptionReveal caption(data, reveal.text());
            caption.start(message.selected.message.text, now, message.duration);
            SessionRouteEdit edit(*session, form.content, SessionRouteEdit::Target::SavedRoute, clicked.route);
            edit.commit(*session);
            static_assert(std::is_nothrow_move_assignable_v<CaptionReveal>);
            static_assert(std::is_nothrow_move_assignable_v<std::optional<CatalogSelection>>);
            reveal = std::move(caption);
            statusSelection = std::move(message.selected);
            return;
        }
        const bool locationEdit = name == "append" || name == "remove";
        if (locationEdit ? (!clicked.location || clicked.location->local) : (name != "load" && name != "reset"))
            throw std::runtime_error("Invalid expanded map command");
        if (model.connected)
            throw std::logic_error("Route edit requires an active session and a writable route");

        auto route = planRouteEdit(form.content, name, name == "load" ? model.savedRoute : clicked.route,
                                   locationEdit ? clicked.location->address : std::string{});
        SessionRouteEdit edit(*session, form.content, SessionRouteEdit::Target::Route, std::move(route));
        if (locationEdit && editSound)
            sounds.stage(*editSound);
        auto nextView = routeView;
        const auto &preview = edit.state();
        nextView.prepare(form, preview.gateway.upgrades, preview.connected, preview.route.size());
        sounds.preparePublication();
        refresh(preview, [&] { edit.commit(*session); });
        routeView = std::move(nextView);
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
                if (found == values.end()) return;
                clicked.location = *found;
            }
            const std::array<ScriptValue, 6> args{form.page, action, clicked.connected, clicked.route.size() > 1,
                                                  !model->savedRoute.empty(), clicked.location && clicked.location->routed};
            const auto result = form.submit(args);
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
            fail(MapFailure::Action, why);
        }
    }
    void fixedPointer(const std::string &action, PointerAction event, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control)) return;
        if (event == PointerAction::Move) buttons->hover(control, now);
        else if (event == PointerAction::Down) buttons->press(control);
        else activate(action);
    }
    void bindLocation(const std::shared_ptr<Button> &control, const std::string &address) {
        const std::weak_ptr<Button> button = control;
        for (const auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(event, [weak = weak_from_this(), button, address, event](Button &) {
                if (auto owner = weak.lock())
                    owner->locationPointer(address, event, button.lock());
            });
    }
    void locationPointer(const std::string &address, PointerAction action, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        const auto found = std::ranges::find(nodes, control, &Node::button);
        if (found == nodes.end() || found->input.address != address)
            return;
        const auto pointer = buttons->pointerPosition();
        if (pointer && !SDL_PointInRect(&*pointer, &surface->bounds))
            return;
        if (action == PointerAction::Move) {
            buttons->hover(control, now);
        } else if (!found->action.empty()) {
            if (action == PointerAction::Down)
                buttons->press(control);
            else
                activate(found->action, address);
        }
    }
    CatalogSelection detail(const Input &input, const std::string &key, const std::string &field) const {
        MessageArguments args;
        if (field == "address")
            args.emplace(field, input.address);
        else if (field == "owner")
            args.emplace(field, sessionText(input.owner).text);
        else if (field == "name")
            args.emplace(field, sessionText(input.name).text);
        else if (!field.empty())
            throw std::runtime_error("Unknown map text field");
        return form.content.viewText(form.target, locale, key, args);
    }
    void prepareHoverPanels(std::vector<Node> &locations, const std::vector<std::array<RemoteText, 2>> &rows) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        const auto rgb = [](Rgb color) { return std::int64_t((color.r << 16) | (color.g << 8) | color.b); };
        constexpr int batch = 96;
        const int count = static_cast<int>(locations.size());
        for (int first = 1; first <= count; first += batch) {
            const int last = std::min(first + batch - 1, count);
            const auto index = [&](Args a) { return number(a[0], first, last) - 1; };
            const auto row = [&](Args a) -> const RemoteText & { return rows[index(a)][number(a[1], 1, 2) - 1]; };
            const auto add = [](Node &node, ViewCanvas::PanelElement element) -> ScriptValue {
                if (node.panel.size() == 16)
                    throw std::runtime_error("Expanded map hover panel has too many elements");
                node.panel.push_back(std::move(element));
                return {};
            };
            auto view = form.content.activateView("hacker-elite:expanded-map-hover-paint", {
                {"width", {Integer}, Integer, [&](Args a) { return std::int64_t(locations[index(a)].popupWidth); }},
                {"height", {Integer}, Integer, [&](Args a) { return std::int64_t(locations[index(a)].popupHeight); }},
                {"row_height", {Integer, Integer}, Integer, [&](Args a) { return std::int64_t(row(a).bounds.h); }},
                {"baseline", {Integer, Integer}, Integer, [&](Args a) { return std::int64_t(*row(a).baseline); }},
                {"legacy", {Integer, Integer}, Boolean, [&](Args a) { return row(a).legacy; }},
                {"gradient", {Integer, Integer, Integer}, Nil, [&](Args a) {
                    auto &node = locations[index(a)];
                    if (std::ranges::any_of(node.panel, [](const auto &element) {
                            return std::holds_alternative<std::shared_ptr<const ImageTexture>>(element);
                        }))
                        throw std::runtime_error("Expanded map hover panel has more than one gradient");
                    return add(node, toolbar->panelBackground({node.popupWidth, node.popupHeight},
                                                             packedColor(a[1]), packedColor(a[2])));
                }},
                {"border", {Integer, Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args a) {
                    auto &node = locations[index(a)];
                    const int x = number(a[1], 0, node.popupWidth);
                    const int y = number(a[2], 0, node.popupHeight);
                    const int w = number(a[3], 1, node.popupWidth + 1 - x);
                    const int h = number(a[4], 1, node.popupHeight + 1 - y);
                    return add(node, ViewCanvas::PanelBorder{{x, y, w, h}, packedColor(a[5])});
                }},
                {"text", {Integer, Integer, Integer, Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args a) {
                    auto &node = locations[index(a)];
                    const auto &part = row(a);
                    const int x = number(a[2], 0, node.popupWidth - 1);
                    const int y = number(a[3], 0, node.popupHeight - 1);
                    const int w = number(a[4], 1, node.popupWidth - x);
                    const int h = number(a[5], 1, node.popupHeight - y);
                    const int baseline = number(a[6], 0, node.popupHeight);
                    auto line = part;
                    positionMeasuredLine(line, {x, y, w, h}, baseline, packedColor(a[7]));
                    return add(node, std::move(line));
                }},
            }, ScriptLimits{.hostCalls = 1536});
            const std::array<ScriptValue, 6> args{std::int64_t(first), std::int64_t(last), rgb(hover.start),
                                                  rgb(hover.end), rgb(hover.border), rgb(hover.ink)};
            if (!std::holds_alternative<std::monostate>(view->invoke("paint", args)))
                throw std::runtime_error("Expanded map hover paint must return nil");
        }
    }

    std::vector<Node> prepareLocations(const std::vector<Input> &values, const std::vector<int> &levels,
                                       const std::vector<std::size_t> &order) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        std::vector<Node> next;
        std::vector<std::array<RemoteText, 2>> hoverRows;
        std::set<std::string> markerIds;
        unsigned temporary = 0;
        int previous = 0;
        const int count = static_cast<int>(order.size());
        constexpr int batch = 96;
        for (int first = 1; first <= count; first += batch) {
            const int last = std::min(first + batch - 1, count);
            const auto index = [&](Args a) { return order[number(a[0], first, last) - 1]; };
            const auto flag = [&](std::string name, bool Input::*field) {
                return ScriptHostFunction{std::move(name), {Integer}, Boolean, [&, field](Args a) {
                    return values[index(a)].*field;
                }};
            };
            const auto marker = [&](Args a, std::optional<std::string_view> action,
                                    std::optional<std::string_view> controlId) -> ScriptValue {
                const int row = number(a[0], first, last);
                const auto &input = values[order[row - 1]];
                const bool temp = std::get<bool>(a[1]);
                if (row <= previous || (input.local && temp))
                    throw std::runtime_error("Invalid map marker order or lifetime");
                previous = row;
                if (action && (action->size() > 128 || action->find('\0') != std::string_view::npos))
                    throw std::runtime_error("Invalid expanded map marker action");
                std::string selectedAction(
                    action.value_or(input.local ? std::string_view{} : std::string_view(defaultLocationAction)));
                const auto color = packedColor(a[2]);
                const auto &style = string(a[3]);
                Outline outline = Outline::None;
                if (style == "solid") outline = Outline::Solid;
                else if (style == "dashed") outline = Outline::Dashed;
                else if (!style.empty()) throw std::runtime_error("Unknown map outline");

                auto caption = string(a[4]).empty() ? input.address : detail(input, string(a[4]), "").message.text;
                auto tip = detail(input, string(a[5]), string(a[6])).message.text;
                buttons->validateTooltip(tip);
                auto top = text(detail(input, hover.topKey, hover.topField));
                auto bottom = text(detail(input, hover.bottomKey, hover.bottomField));
                const int width = std::min(camera->bounds().w - 2, std::max(top.bounds.w, bottom.bounds.w) + 10);
                const int height = top.legacy && bottom.legacy ? 26 : top.bounds.h + bottom.bounds.h + 6;
                hoverRows.push_back({std::move(top), std::move(bottom)});
                std::string id;
                if (controlId)
                    id = *controlId;
                else if (input.local)
                    id = localhost->id();
                else if (temp)
                    id = "worldmaptempcon " + std::to_string(temporary);
                else
                    id = "worldmap " + input.address;
                if (!validControlId(id) || (input.local && id != localhost->id()) || !markerIds.insert(id).second)
                    throw std::runtime_error("Invalid or duplicate expanded map marker ID");
                if (temp)
                    ++temporary;
                next.push_back({input, sessionText(input.name), color, temp, std::move(caption),
                                std::move(tip), std::move(id), std::move(selectedAction), width, height,
                                {}, outline, {}, {}});
                return {};
            };
            const std::array<ScriptValue, 6> args{form.page, std::int64_t(screenWidth), gateway.defcon,
                                                  std::int64_t(first), std::int64_t(last), std::int64_t(temporary)};
            const auto result = form.content.invokeView(form.target, "compose", args, {
                flag("localhost", &Input::local), flag("saved", &Input::saved),
                flag("routed", &Input::routed), flag("mail_link", &Input::mailLinked),
                flag("mission_link", &Input::missionLinked),
                {"referenced", {Integer}, Boolean, [&](Args a) {
                    const auto &input = values[index(a)];
                    return input.mailLinked || input.missionLinked;
                }},
                {"address", {Integer}, String, [&](Args a) { return values[index(a)].address; }},
                {"display", {Integer}, Integer, [&](Args a) { return std::int64_t(values[index(a)].display); }},
                {"access", {Integer}, Integer, [&](Args a) { return std::int64_t(levels[index(a)]); }},
                {"marker", {Integer, Boolean, Integer, String, String, String, String}, Nil, [&](Args a) {
                    return marker(a, std::nullopt, std::nullopt);
                }},
                {"marker_with_action", {Integer, Boolean, Integer, String, String, String, String, String}, Nil,
                 [&](Args a) { return marker(a, std::string_view(string(a[7])), std::nullopt); }},
                {"marker_control", {Integer, Boolean, Integer, String, String, String, String, String, String}, Nil,
                 [&](Args a) { return marker(a, std::string_view(string(a[7])), std::string_view(string(a[8]))); }}});
            if (result != "form" || next.empty() || !next.front().input.local || stopped())
                throw std::runtime_error("Incomplete map markers");
        }
        prepareHoverPanels(next, hoverRows);
        return next;
    }
    void prepareAccountLevelPolicy() {
        using enum ScriptKind;
        accountLevelPolicy = form.content.activateView("hacker-elite:expanded-map-account-level", {
            {"level", {Integer}, Integer, [this](std::span<const ScriptValue> args) -> ScriptValue {
                const auto index = ViewArguments::number(args[0], 1, static_cast<int>(matchedAccountLevels.size()));
                return std::int64_t(matchedAccountLevels[index - 1]);
            }},
        });
        const std::array<std::string, 1> exports{"select"};
        accountLevelPolicy->requireExports(exports);
    }

    int selectAccountLevel(const SessionState &model, const Input &input) {
        if (input.local)
            return -1;
        collectAccountLevels(model, input.address, matchedAccountLevels);
        if (matchedAccountLevels.empty())
            return -1;
        const std::array<ScriptValue, 1> facts{std::int64_t(matchedAccountLevels.size())};
        const auto value = accountLevelPolicy->invoke("select", facts);
        const auto *selected = std::get_if<std::int64_t>(&value);
        if (!selected || *selected < 0 || *selected > static_cast<std::int64_t>(matchedAccountLevels.size()))
            throw std::runtime_error("Expanded map account level must select a matched level or zero");
        return *selected == 0 ? -1 : matchedAccountLevels[*selected - 1];
    }

    void selectAccessPoll(const SessionState &model) {
        const std::array<ScriptValue, 3> facts{std::int64_t(model.speed),
            std::int64_t(now - lastAccess.value_or(now)), std::int64_t(accessInterval)};
        accessPoll.emplace(form.content, "hacker-elite:expanded-map-account-poll", facts);
    }

    std::vector<ViewCanvas::SurfaceElement> selectSurfaceDrawing(SDL_Rect bounds) const {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        std::vector<ViewCanvas::SurfaceElement> elements;
        bool hasImage = false;
        const auto rect = [&](Args args) -> SDL_Rect {
            const auto x = number(args[0], 0, bounds.w - 1);
            const auto y = number(args[1], 0, bounds.h - 1);
            return {x, y, number(args[2], 1, bounds.w - x), number(args[3], 1, bounds.h - y)};
        };
        auto view = form.content.activateView("hacker-elite:expanded-map-surface", {
            {"image_clip", {Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                if (hasImage)
                    throw std::runtime_error("Expanded map surface requires one image clip");
                elements.emplace_back(rect(args));
                hasImage = true;
                return {};
            }},
            {"border", {Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                elements.emplace_back(ViewCanvas::PanelBorder{rect(args), packedColor(args[4])});
                return {};
            }},
        }, ScriptLimits{.hostCalls = 9});
        const std::array<ScriptValue, 2> facts{std::int64_t(bounds.w), std::int64_t(bounds.h)};
        if (!std::holds_alternative<std::monostate>(view->invoke("compose", facts)) || !hasImage)
            throw std::runtime_error("Incomplete expanded map surface drawing");
        return elements;
    }

    WorldMapViewport::Settings selectCameraSettings(SDL_Rect bounds) const {
        using enum ScriptKind;
        using ViewArguments::number;
        std::optional<WorldMapViewport::Settings> settings;
        auto view = form.content.activateView("hacker-elite:expanded-map-camera", {
            {"camera", {Integer, Integer, Number, Number}, Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 if (settings)
                     throw std::runtime_error("Expanded map requires one camera configuration");
                 const auto low = std::get<double>(args[2]);
                 const auto high = std::get<double>(args[3]);
                 if (!std::isfinite(low) || !std::isfinite(high) || low < 1.0 || high <= low ||
                     high > std::numeric_limits<float>::max())
                     throw std::runtime_error("Invalid expanded map zoom range");
                 settings = WorldMapViewport::Settings{
                     {number(args[0], 1, INT_MAX), number(args[1], 1, INT_MAX)},
                     static_cast<float>(low), static_cast<float>(high)};
                 return {};
             }},
        });
        const std::array<ScriptValue, 2> facts{std::int64_t(bounds.w), std::int64_t(bounds.h)};
        if (!std::holds_alternative<std::monostate>(view->invoke("compose", facts)) || !settings)
            throw std::runtime_error("Incomplete expanded map camera configuration");
        return *settings;
    }

    MarkerGeometry selectMarkerGeometry() const {
        using enum ScriptKind;
        using ViewArguments::number;
        using Args = std::span<const ScriptValue>;
        std::optional<SDL_Rect> hit;
        std::optional<SDL_Point> margin;
        std::vector<SDL_Rect> fills;
        const auto rect = [](Args args, int maxSize) -> SDL_Rect {
            return {number(args[0], -32, 32), number(args[1], -32, 32),
                    number(args[2], 1, maxSize), number(args[3], 1, maxSize)};
        };
        auto view = form.content.activateView("hacker-elite:expanded-map-marker-geometry", {
            {"hit_bounds", {Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                if (hit)
                    throw std::runtime_error("Expanded map marker requires one hit rectangle");
                hit = rect(args, 32);
                return {};
            }},
            {"fill", {Integer, Integer, Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                if (fills.size() == 8)
                    throw std::runtime_error("Expanded map marker has too many fills");
                fills.push_back(rect(args, 64));
                return {};
            }},
            {"hover_margin", {Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                if (margin)
                    throw std::runtime_error("Expanded map marker requires one hover margin");
                margin = SDL_Point{number(args[0], 0, 32), number(args[1], 0, 32)};
                return {};
            }},
        });
        if (!std::holds_alternative<std::monostate>(view->invoke("compose")) || !hit || !margin)
            throw std::runtime_error("Incomplete expanded map marker geometry");
        return {*hit, *margin, std::move(fills)};
    }

    std::vector<SDL_Rect> selectLabelClearance() const {
        using enum ScriptKind;
        using ViewArguments::number;
        std::vector<SDL_Rect> clearance;
        auto view = form.content.activateView("hacker-elite:expanded-map-label-clearance", {
            {"reserve", {Integer, Integer, Integer, Integer}, Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 if (clearance.size() == 8)
                     throw std::runtime_error("Expanded map has too many label clearance rectangles");
                 clearance.push_back({number(args[0], -1024, 1024), number(args[1], -1024, 1024),
                                      number(args[2], 1, 128), number(args[3], 1, 128)});
                 return {};
             }},
        });
        const std::array<ScriptValue, 2> size{std::int64_t(markerGeometry.hit.w), std::int64_t(markerGeometry.hit.h)};
        if (!std::holds_alternative<std::monostate>(view->invoke("compose", size)))
            throw std::runtime_error("Expanded map label clearance must return nil");
        return clearance;
    }

    void placeLabels(WorldMapLayout &layout, const std::vector<Node> &next, bool full) {
        using enum ScriptKind;
        using ViewArguments::number;
        std::vector<SDL_Point> offsets;
        auto view = form.content.activateView("hacker-elite:expanded-map-label-candidates", {
            {"candidate", {Integer, Integer}, Nil, [&](std::span<const ScriptValue> args) -> ScriptValue {
                if (offsets.size() == 32)
                    throw std::runtime_error("Expanded map has too many label candidates");
                constexpr auto low = std::numeric_limits<int>::min();
                constexpr auto high = std::numeric_limits<int>::max();
                offsets.push_back({number(args[0], low, high), number(args[1], low, high)});
                return {};
            }},
        });
        const auto bounds = camera->bounds();
        for (const auto &node : next) {
            if (!full && !node.temporary)
                continue;
            const auto marker = markerBounds(camera->projectUnzoomed(node.input.point));
            const SDL_Point base{marker.x, marker.y};
            const WorldMapLayout::LabelSize size{node.name.bounds.w, node.name.bounds.h};
            const std::array<ScriptValue, 10> facts{
                std::int64_t(marker.x), std::int64_t(marker.y), std::int64_t(marker.w), std::int64_t(marker.h),
                std::int64_t(size.width), std::int64_t(size.height), std::int64_t(bounds.x), std::int64_t(bounds.y),
                std::int64_t(bounds.w), std::int64_t(bounds.h)};
            offsets.clear();
            if (!std::holds_alternative<std::monostate>(view->invoke("candidates", facts)))
                throw std::runtime_error("Expanded map label candidates must return nil");
            layout.addLocation(node.input.address, base, size, offsets, labelClearance, node.temporary);
        }
    }

    void refresh(const SessionState &model, const std::function<void()> &publish = {}, bool resume = false) {
        auto values = inputs(model);
        auto nextAddresses = model.route;
        std::vector<WorldPoint> nextRoute;
        for (const auto &address : model.route)
            nextRoute.push_back(model.findHost(address)->location);
        std::optional<ViewCanvas::Caption> nextCaption;
        std::string nextTip;
        if (connected != model.connected) {
            nextCaption = (*connectionCaptions)[model.connected];
            nextTip = model.connected ? disconnectTip : connectTip;
        }
        const bool changed = values != observed || model.route != routeAddresses || model.links != observedLinks;
        std::vector<int> levels;
        if (changed || resume || (lastAccess && accessPoll->ready(model.speed, now - *lastAccess, accessInterval))) {
            levels.reserve(values.size());
            for (const auto &input : values)
                levels.push_back(selectAccountLevel(model, input));
        }
        const bool sampledAccess = !levels.empty();
        if (changed || (sampledAccess && levels != observedAccess)) {
            auto nextLinks = model.links;
            auto order = changed ? selectLocationOrder(form.content, model, values) : locationOrder;
            auto next = prepareLocations(values, levels, order);
            const auto matching = [](const Node &a, const Node &b) {
                return a.input.address == b.input.address && a.input.point == b.input.point &&
                       a.name.bounds.w == b.name.bounds.w && a.name.bounds.h == b.name.bounds.h;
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
            if (!sameTemporary)
                placeLabels(*candidate, next, full);
            if (full)
                candidate->finish([] { return static_cast<std::uint32_t>(SDL_GetTicks()); });
            std::vector<std::shared_ptr<Button>> removed;
            next.front().button = localhost;
            for (const auto &old : nodes) {
                const auto retained = std::ranges::find_if(next, [&](const Node &node) {
                    return node.input.address == old.input.address && node.controlId == old.controlId;
                });
                if (retained == next.end()) {
                    removed.push_back(old.button);
                } else {
                    retained->button = old.button;
                    if (retained->popupWidth == old.popupWidth && retained->popupHeight == old.popupHeight)
                        retained->placement = old.placement;
                }
            }
            const auto registration = orderNewMarkers(form.content, next, model.links);
            auto replacement = toolbar->replaceControls(removed);
            for (auto *node : registration) {
                node->button = replacement.add(node->controlId, markerBounds(node->input.point));
                bindLocation(node->button, node->input.address);
            }
            if (stopped())
                throw std::runtime_error("Map preparation cancelled");
            if (publish) publish();
            for (auto &node : next) {
                node.button->caption = std::move(node.caption);
                node.button->tooltip = std::move(node.tooltip);
            }
            replacement.commit();
            layout = std::move(candidate);
            nodes = std::move(next);
            position();
            observed = std::move(values);
            observedLinks = std::move(nextLinks);
            locationOrder = std::move(order);
            observedAccess = std::move(levels);
        } else if (publish) {
            publish();
        }
        if (sampledAccess && lastAccess) lastAccess = now;
        connected = model.connected;
        route = std::move(nextRoute);
        routeAddresses = std::move(nextAddresses);
        if (nextCaption) {
            toolbar->publishCaption(std::move(*nextCaption));
            connection->tooltip = std::move(nextTip);
        }
    }
    void selectOutlinePaths() {
        using enum ScriptKind;
        using namespace ViewArguments;
        using Args = std::span<const ScriptValue>;
        std::vector<SDL_Point> vertices;
        std::optional<std::pair<Rgb, bool>> stroke;
        auto view = form.content.activateView("hacker-elite:expanded-map-outline", {
            {"point", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (vertices.size() == 16)
                    throw std::runtime_error("Expanded map outline has too many points");
                vertices.push_back({number(a[0], -32, markerGeometry.hit.w + 32),
                                    number(a[1], -32, markerGeometry.hit.h + 32)});
                return {};
            }},
            {"stroke", {Integer, Boolean}, Nil, [&](Args a) -> ScriptValue {
                if (stroke)
                    throw std::runtime_error("Expanded map outline requires one stroke");
                stroke.emplace(packedColor(a[0]), std::get<bool>(a[1]));
                return {};
            }},
        });
        constexpr std::array styles{"solid", "dashed"};
        for (std::size_t i = 0; i < styles.size(); ++i) {
            vertices.clear();
            stroke.reset();
            const std::array<ScriptValue, 3> facts{std::string(styles[i]), std::int64_t(markerGeometry.hit.w),
                                                   std::int64_t(markerGeometry.hit.h)};
            const auto result = view->invoke("compose", facts);
            if (!std::holds_alternative<std::monostate>(result) || !stroke || vertices.size() < 2)
                throw std::runtime_error("Incomplete expanded map outline path");
            const auto [left, right] = std::ranges::minmax(vertices, {}, &SDL_Point::x);
            const auto [top, bottom] = std::ranges::minmax(vertices, {}, &SDL_Point::y);
            outlinePaths[i] = {rasterizePath(vertices), {left.x, top.y, right.x - left.x + 1, bottom.y - top.y + 1},
                               stroke->first, stroke->second};
        }
    }

    void drawAccessOutline(const SDL_Rect &bounds, const SDL_Rect &marker, Outline style) {
        const auto &path = outlinePaths[style == Outline::Solid ? 0 : 1];
        const SDL_Rect extent{marker.x + path.bounds.x, marker.y + path.bounds.y, path.bounds.w, path.bounds.h};
        SDL_Rect intersection;
        if (!SDL_GetRectIntersection(&bounds, &extent, &intersection) || !SDL_RectsEqual(&extent, &intersection))
            return;

        drawStippledPoints(*renderer, path.samples, {marker.x, marker.y},
                           path.animated ? routeAnimation.pattern() : 0xffffU, path.color);
    }

    void selectDrawLayers() {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        using Layer = std::pair<std::string_view, DrawLayer>;
        static constexpr Layer layers[]{
            {"surface", &State::drawSurface},
            {"labels", &State::drawLabels},
            {"markers", &State::drawMarkers},
            {"route", &State::drawRoute},
            {"details", &State::drawLocationDetails},
            {"controls", &State::drawControls},
        };
        const auto view = form.content.activateView("hacker-elite:expanded-map-layers", {
            {"layer", {String}, Nil, [&](Args args) -> ScriptValue {
                const auto &name = ViewArguments::string(args[0]);
                const auto found = std::ranges::find(layers, name, &Layer::first);
                if (found == std::end(layers) || std::ranges::find(drawLayers, found->second) != drawLayers.end())
                    throw std::runtime_error("Unknown or repeated expanded map draw layer");
                drawLayers.push_back(found->second);
                return {};
            }},
        });
        if (!std::holds_alternative<std::monostate>(view->invoke("order")) || drawLayers.size() != std::size(layers))
            throw std::runtime_error("Incomplete expanded map draw order");
    }

    auto layoutProjection() const {
        const auto bounds = camera->bounds();
        const auto scroll = camera->scroll();
        const int dx = static_cast<int>(static_cast<long double>(bounds.w) * scroll.x),
                  dy = static_cast<int>(static_cast<long double>(bounds.h) * scroll.y);
        return [bounds, dx, dy, zoom = camera->zoom()](SDL_Point base) {
            return SDL_Point{
                static_cast<int>(static_cast<long double>(base.x - bounds.x - dx) * zoom + bounds.x),
                static_cast<int>(static_cast<long double>(base.y - bounds.y - dy) * zoom + bounds.y)};
        };
    }

    const Node &layoutNode(std::string_view address) const {
        const auto node = std::ranges::find_if(nodes, [&](const auto &n) { return n.input.address == address; });
        if (node == nodes.end())
            throw std::logic_error("Map layout lost its location");
        return *node;
    }

    void drawSurface(RenderState &) {
        ViewCanvas::drawSurface(*renderer, surfaceImage->texture(camera->scaledSize()), camera->bounds(),
                                camera->imageOrigin(), surfaceDrawing);
    }

    void drawLabels(RenderState &restore) {
        if (!restore.within(camera->bounds()))
            return;
        SDL_Rect clip{};
        check(SDL_GetRenderClipRect(renderer, &clip));
        const auto project = layoutProjection();
        for (const auto &location : layout->locations()) {
            if (!location.label)
                continue;
            const auto &name = layoutNode(location.address).name;
            const auto p = project(location.base);
            const auto r = *location.label;
            const SDL_Point origin{p.x + r.x - location.base.x, p.y + r.y - location.base.y};
            if (origin.x >= 0 && origin.y >= 0)
                toolbar->drawText(name, origin, clip);
        }
    }

    void drawMarkers(RenderState &restore) {
        if (!restore.within(camera->bounds()))
            return;
        const auto project = layoutProjection();
        for (const auto &location : layout->locations()) {
            const auto p = project(location.base);
            if (p.x < 0 || p.y < 0)
                continue;
            const auto color = layoutNode(location.address).color;
            for (const auto &rect : markerGeometry.fills)
                toolbar->drawFill({p.x + rect.x, p.y + rect.y, rect.w, rect.h}, color);
        }
    }

    void drawRoute(RenderState &restore) {
        if (!routeView.style() || !restore.within(camera->bounds()))
            return;
        std::vector<SDL_Point> points;
        points.reserve(route.size());
        for (const auto p : route)
            points.push_back(camera->project(p));
        drawMapRoute(*renderer, points, routeAnimation.pattern(), *routeView.style());
    }

    bool canHover(const Node &node) const {
        const auto b = node.button->bounds;
        const auto bounds = camera->bounds();
        const auto margin = markerGeometry.hoverMargin;
        const SDL_Rect extent{b.x - margin.x, b.y - margin.y, b.w + 2 * margin.x, b.h + 2 * margin.y};
        SDL_Rect intersection;
        return SDL_GetRectIntersection(&bounds, &extent, &intersection) && SDL_RectsEqual(&extent, &intersection);
    }

    SDL_Point hoverOrigin(Node &node) {
        const auto marker = node.button->bounds;
        if (node.placement && SDL_RectsEqual(&node.placement->marker, &marker))
            return node.placement->origin;
        const auto bounds = camera->bounds();
        const std::array<ScriptValue, 12> facts{
            std::int64_t(marker.x), std::int64_t(marker.y), std::int64_t(marker.w), std::int64_t(marker.h),
            std::int64_t(node.popupWidth), std::int64_t(node.popupHeight),
            std::int64_t(bounds.x), std::int64_t(bounds.y), std::int64_t(bounds.w), std::int64_t(bounds.h),
            std::int64_t(hover.x), std::int64_t(hover.y)};
        hoverOutput.reset();
        const auto result = hoverPolicy->invoke("place", facts);
        if (!std::holds_alternative<std::monostate>(result) || !hoverOutput)
            throw std::runtime_error("Expanded map hover panel requires one origin");
        const auto origin = *hoverOutput;
        if (origin.x < -node.popupWidth || origin.x > 1024 || origin.y < -node.popupHeight || origin.y > 768)
            throw std::runtime_error("Expanded map hover panel origin is outside the supported range");
        node.placement = HoverPlacement{marker, origin};
        return origin;
    }

    void drawLocationDetails(RenderState &restore) {
        const auto bounds = camera->bounds();
        if (!restore.within(bounds))
            return;
        for (auto &node : nodes) {
            const auto &control = node.button;
            if (!buttons->contains(control))
                continue;
            const auto b = control->bounds;
            if (node.outline != Outline::None && restore.within(bounds))
                drawAccessOutline(bounds, b, node.outline);
            if (failed || buttons->state(control) == ButtonState::Normal || !canHover(node))
                continue;
            SDL_Point origin;
            try {
                origin = hoverOrigin(node);
            } catch (const std::exception &why) {
                fail(MapFailure::Hover, why);
                continue;
            }
            if (!restore.within(bounds))
                continue;
            SDL_Rect clip{};
            check(SDL_GetRenderClipRect(renderer, &clip));
            toolbar->drawPanel(node.panel, origin, clip);
        }
    }

    void drawControls(RenderState &restore) {
        for (const auto &control : controls) {
            if (!buttons->contains(control) || !restore.within(control->bounds))
                continue;
            SDL_Rect clip{};
            check(SDL_GetRenderClipRect(renderer, &clip));
            const auto decorations = control == slider ? std::span<const ViewCanvas::Fill>(sliderDrawing)
                                                       : std::span<const ViewCanvas::Fill>{};
            toolbar->drawClippedControl(control, clip, decorations);
        }
    }

    void draw() {
        const auto *model = live();
        if (stopped() || !buttons->contains(surface) || (started && !model))
            return;
        if (model && !failed) {
            const auto cursor = model->route == routeAddresses ? session->displayedTraceCursor() : std::nullopt;
            try {
                routeView.prepare(form, model->gateway.upgrades, connected, route.size(), cursor.value_or(-1));
            } catch (const std::exception &why) {
                fail(MapFailure::RouteDrawing, why);
            }
        }
        for (const auto layer : drawLayers) {
            RenderState restore(*renderer);
            check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));
            (this->*layer)(restore);
        }
    }
};

ExpandedMap::ExpandedMap(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                         const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                         GameSession &session, const SessionState &initial, const Resources &resources, int width,
                         std::uint32_t seed, std::string_view route, bool force, ScriptCancellation cancellation) {
    initial.validate(content);
    _state = std::make_shared<State>(renderer, data, content, std::move(locale), fonts, buttons, messages,
                                     session, initial, seed, force, std::move(cancellation), route);
    _state->compose(resources, theme, width, initial);
    _state->prepareCamera(*_state->camera);
    _state->selectAccessPoll(initial);
    _state->routeView.prepare(_state->form, initial.gateway.upgrades, initial.connected, initial.route.size());
    _state->refresh(initial);
}
std::string_view ExpandedMap::routeName() const { return _state->form.operation; }
std::vector<std::shared_ptr<Button>> ExpandedMap::registrations() const {
    if (_state->buttons->contains(_state->surface)) {
        std::vector<std::shared_ptr<Button>> result;
        const auto &owned = _state->toolbar->registrations();
        for (const auto &control : _state->buttons->registrations())
            if (std::ranges::find(owned, control) != owned.end())
                result.push_back(control);
        _state->registrationOrder = std::move(result);
    }
    return _state->registrationOrder;
}
const std::optional<PlaySound> &ExpandedMap::transitionSound() const noexcept { return _state->transition; }
MapAnimation ExpandedMap::animation() const noexcept { return _state->routeAnimation.state; }
void ExpandedMap::setAnimation(MapAnimation value) noexcept {
    _state->routeAnimation.state = value;
}
void ExpandedMap::prepareResume(const SessionState &model, const std::function<void()> &publish) {
    auto &state = *_state;
    if (state.stopped() || state.failed)
        throw std::runtime_error("Expanded map is retired or failed");
    const auto bounds = state.markerBounds(model.findHost("127.0.0.1")->location);
    auto routeView = state.routeView;
    if (publish)
        routeView.prepare(state.form, model.gateway.upgrades, model.connected, model.route.size());
    state.refresh(model, publish, true);
    state.localhost->bounds = bounds;
    if (publish) state.routeView = std::move(routeView);
}
void ExpandedMap::reload(const ContentSet &content, const Theme &theme, const Resources &resources, std::uint32_t now) {
    auto &old = *_state;
    const auto *model = old.live();
    if (!model || old.pending)
        throw std::runtime_error("Expanded map cannot reload during a transition");
    const auto selected = std::ranges::find(old.nodes, old.buttons->highlighted(), &Node::button);
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(*old.buttons, registrations());

    auto next = std::make_shared<State>(*old.renderer, old.data, content, old.locale, *old.fonts,
                                        *old.buttons, *old.messages, *old.session, *model, old.seed, old.force,
                                        old.cancellation, old.form.operation);
    next->now = now;
    next->compose(resources, theme, old.screenWidth, *model);
    auto camera = *next->camera;
    camera.restoreView(*old.camera);
    next->prepareCamera(camera);
    next->lastPan = old.lastPan;
    next->localhost->bounds = next->markerBounds(model->findHost("127.0.0.1")->location);
    next->routeView.prepare(next->form, model->gateway.upgrades, model->connected, model->route.size(),
                            old.session->displayedTraceCursor().value_or(-1));
    next->refresh(*model);
    next->lastAccess = old.lastAccess;
    next->selectAccessPoll(*model);
    next->routeAnimation.state = old.routeAnimation.state;
    if (old.statusSelection) {
        next->statusSelection = old.statusSelection;
        if (!old.statusField->caption.empty())
            next->showStatus(old.statusField->caption);
    }
    std::shared_ptr<Button> focus;
    if (selected != old.nodes.end()) {
        const auto found = std::ranges::find_if(next->nodes, [&](const Node &node) {
            return node.input.address == selected->input.address;
        });
        if (found != next->nodes.end()) {
            if (next->canHover(*found))
                next->hoverOrigin(*found);
            focus = found->button;
        }
    }
    next->draw();
    next->reveal = std::move(old.reveal);
    next->sounds = std::move(old.sounds);
    _state = std::move(next);
    start();
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (focus) _state->buttons->highlight(focus);
}
void ExpandedMap::clearStatus() noexcept {
    _state->sounds.clear();
    _state->reveal.cancel();
    _state->statusSelection.reset();
    _state->toolbar->clearCaption(_state->statusIndex);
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
        s.refresh(*model);
        if (s.statusSelection) {
            s.reveal.update(now);
            if (s.statusField->caption != s.reveal.text())
                s.showStatus(s.reveal.text());
        }
        const auto pointer = s.buttons->pointerPosition();
        const int motion = s.activeMotion(*model, pointer.has_value());
        if (motion & Layout)
            s.layout->update();
        if (motion & Pan)
            s.pan(*pointer);
        if (!s.stopped())
            s.routeAnimation.update(now, s.interval, (motion & Route) != 0);
    } catch (const std::exception &why) {
        s.fail(MapFailure::Update, why);
    }
}
void ExpandedMap::draw() { _state->draw(); }
bool ExpandedMap::animating() const {
    const auto *model = _state->live();
    return model && !_state->failed &&
           (_state->activeMotion(*model, _state->buttons->pointerPosition().has_value()) || _state->reveal.active());
}
std::optional<ExpandedMapAction> ExpandedMap::takeRequest() {
    auto request = std::exchange(_state->pending, {});
    try {
        return request && _state->current(*request) ? std::optional(request->action) : std::nullopt;
    } catch (const std::exception &why) {
        _state->fail(MapFailure::Request, why);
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
