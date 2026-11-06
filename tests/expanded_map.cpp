// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/expanded_map.h"
#include "app/catalog_login_options.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "ui/world_map_viewport.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>

using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F call) {
    try {
        call();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected expanded-map rejection");
}
std::string utf8(const fs::path &path) {
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &path) {
    Files result;
    for (const auto &entry : fs::recursive_directory_iterator(path))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(path)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                             entry.last_write_time()};
    return result;
}
using Frame = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Rgb pixel(const Frame &frame, int x, int y) {
    Uint8 r, g, b, a;
    check(SDL_ReadSurfacePixel(frame.get(), x, y, &r, &g, &b, &a));
    return {r, g, b};
}
bool same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
bool same(SDL_Rect a, SDL_Rect b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &fallback, bool routeEdits) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Expanded map contract", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> values{"test",       "--login",      "macos",      utf8(root),
                                        utf8(icu),    utf8(base),     "--profiles", utf8(root / "active"),
                                        "--fallback", utf8(fallback), "--locale",   locale};
        std::vector<char *> args;
        for (auto &value : values)
            args.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(args.size()), args.data(), 1, true);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("expanded-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned next = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool defcon = true) {
        OnboardingProfile profile{{"Expanded" + std::to_string(++next), "map-private-key"},
                                  {3, defcon},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot prepare expanded map profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation cancellation) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(cancellation));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.hosts[0].location = {100, 100};
        model.hosts[1].location = {200, 100};
        model.hosts[2].location = {200, 200};
        model.hosts[3].location = {300, 150};
        model.hosts[1].display = 2;
        model.hosts[2].display = 0;
        model.links = {model.hosts[1].address, model.hosts[2].address};
        model.route = {"127.0.0.1", model.hosts[1].address, model.hosts[2].address};
        model.connected = false;
        model.messages[0].links = {model.hosts[1].address};
        model.missions[0].links = {model.hosts[1].address};
        model.validate(*shared.content);
    };
    const auto make = [&](const CatalogLoginData &shared, GameSession &session, ButtonManager &buttons,
                          MessageBox &messages, ScriptCancellation cancellation = {}) {
        return std::make_unique<ExpandedMap>(
            *renderer, shared.data, *shared.content, shared.locale, shared.assets->fonts, shared.assets->theme, buttons,
            messages, session, *session.state(), *shared.resources, 1024, 7, shared.localized, std::move(cancellation));
    };
    const auto frame = [&](ExpandedMap &map, std::optional<SDL_Rect> clip = {}) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 3, 5, 7, 255));
        check(SDL_RenderClear(renderer.get()));
        check(SDL_SetRenderClipRect(renderer.get(), clip ? &*clip : nullptr));
        check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
        check(SDL_SetRenderDrawColorFloat(renderer.get(), .1f, .2f, .3f, .4f));
        map.draw();
        SDL_BlendMode blend;
        SDL_Rect actual;
        float r, g, b, a;
        check(SDL_GetRenderDrawBlendMode(renderer.get(), &blend));
        check(SDL_GetRenderClipRect(renderer.get(), &actual));
        check(SDL_GetRenderDrawColorFloat(renderer.get(), &r, &g, &b, &a));
        require(blend == SDL_BLENDMODE_ADD && r == .1f && g == .2f && b == .3f && a == .4f &&
                    SDL_RenderClipEnabled(renderer.get()) == bool(clip) && (!clip || same(actual, *clip)),
                "Expanded drawing changed caller state");
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        Frame image(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(image));
        return image;
    };
    const auto request = [&](ExpandedMap &map, ButtonManager &buttons, std::string_view id,
                             ExpandedMapAction expected) {
        buttons.activate(id);
        const auto value = map.takeRequest();
        require(value && value->action == expected && !map.takeRequest(), "Default map request was lost or repeated");
    };
    if (routeEdits) {
        const auto cue = [](ExpandedMap &map, std::string_view key = "sounds/addlink.wav", float gain = .25f) {
            auto commands = map.takeSoundCommands();
            require(commands.size() == 1 && std::holds_alternative<PlaySound>(commands[0]),
                    "Route cue missing or repeated");
            const auto &play = std::get<PlaySound>(commands[0]);
            require(play.resource == key && play.gain == gain && map.takeSoundCommands().empty(), "Route cue changed");
        };
        {
            auto shared = sharedData();
            GameSession session;
            prepare(*shared, session, false);
            auto &model = *session.state();
            model.speed = 0;
            const auto seed = model.randomSeed;
            const auto files = snapshot(root / "active");
            const auto h1 = model.hosts[1].address, h2 = model.hosts[2].address, h3 = model.hosts[3].address;
            ButtonManager buttons;
            buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                                768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            map->setEventTime(100);
            const auto known = buttons.get("worldmap " + h1);
            const auto bounds = known->bounds;
            const auto localhost = buttons.get("worldmap 127.0.0.1");
            buttons.pointer(PointerAction::Move, bounds.x + 1, bounds.y + 1);
            require(buttons.getCurrentButton() == known, "Location hover lost current identity");
            const auto tooltip = buttons.tooltip();
            known->caption = "Translated display text";
            buttons.pointer(PointerAction::Down, bounds.x + 1, bounds.y + 1);
            buttons.pointer(PointerAction::Up, bounds.x + 1, bounds.y + 1);
            require(model.route == std::vector<std::string>{"127.0.0.1", h2} && !map->takeRequest(),
                    "Location did not remove only its captured address");
            require(buttons.get("worldmap " + h1) == known && buttons.highlighted() == known &&
                        buttons.pointerPosition() && buttons.pointerPosition()->x == bounds.x + 1 &&
                        buttons.tooltip() == tooltip && buttons.get("worldmap 127.0.0.1") == localhost,
                    "Route publication reset surviving controls or pointer/tooltip state");
            cue(*map);
            buttons.activate(known->id());
            require(model.route == std::vector<std::string>{"127.0.0.1", h2, h1},
                    "Location did not append after existing hops");
            cue(*map);
            buttons.activate("worldmaptempcon 0");
            require(model.route == std::vector<std::string>{"127.0.0.1", h1} && !buttons.get("worldmaptempcon 0"),
                    "Removing the hidden route hop retained its temporary control");
            cue(*map);
            buttons.activate("worldmap_saveconnection");
            const auto saved = model.savedRoute;
            map->update(1000);
            const auto caption = buttons.get("worldmap_texthelp")->caption;
            buttons.activate(known->id());
            cue(*map);
            require(model.savedRoute == saved, "Editing changed the saved snapshot");
            buttons.activate("worldmap_loadconnection");
            require(model.route == saved && buttons.get("worldmap_texthelp")->caption == caption &&
                        map->takeSoundCommands().empty() && !map->takeRequest(),
                    "Load changed hop order or invented success feedback");
            buttons.activate("worldmap_cancel");
            require(model.route == std::vector<std::string>{"127.0.0.1"} && buttons.get("worldmap_largemap") &&
                        !map->takeRequest() && map->takeSoundCommands().empty(),
                    "Planned Cancel closed instead of resetting");
            request(*map, buttons, "worldmap_cancel", ExpandedMapAction::Close);
            model.savedRoute.clear();
            buttons.activate("worldmap_loadconnection");
            require(model.route == std::vector<std::string>{"127.0.0.1"}, "Empty snapshot did not retain localhost");
            model.hosts[3].display = 0;
            model.savedRoute = {"127.0.0.1", h2, h3};
            buttons.activate("worldmap_loadconnection");
            require(model.route == model.savedRoute && buttons.get("worldmaptempcon 0")->caption == h2 &&
                        buttons.get("worldmaptempcon 1")->caption == h3,
                    "Load lost hidden hops or temporary order");
            const auto removed = buttons.get("worldmaptempcon 0");
            buttons.activate(removed->id());
            cue(*map);
            require(model.route == std::vector<std::string>{"127.0.0.1", h3} &&
                        buttons.get("worldmaptempcon 0") != removed &&
                        buttons.get("worldmaptempcon 0")->caption == h3 && !buttons.get("worldmaptempcon 1"),
                    "Temporary reindex retained a stale address/control");
            buttons.activate("worldmaptempcon 0");
            cue(*map);
            require(model.route == std::vector<std::string>{"127.0.0.1"}, "Reindexed control acted on its old hop");
            model.route = model.savedRoute;
            model.connected = true;
            map->update(1001);
            buttons.activate("worldmap_loadconnection");
            buttons.activate(known->id());
            require(model.route == model.savedRoute && model.connected && map->takeSoundCommands().empty(),
                    "Connected Load/location modified the route or added a cue");
            map->update(5000);
            require(buttons.get("worldmap_texthelp")->caption ==
                        shared->content->catalogs()
                            .lookup("en", "org.hackerelite.base:map.expanded.cannot-modify")
                            .message.text,
                    "Connected mutation lost default rejection text");
            request(*map, buttons, "worldmap_cancel", ExpandedMapAction::Close);
            require(model.connected && model.route == model.savedRoute && model.randomSeed == seed &&
                        snapshot(root / "active") == files && !map->takeError(),
                    "Route actions changed connection/RNG/storage or failed");
            frame(*map);
        }
        for (const auto variant :
             {"route-reset", "route-load", "route-after", "route-wrong", "route-duplicate", "route-budget",
              "route-query-scope", "route-address", "route-connected", "route-feature", "route-sound-scope",
              "route-gain", "route-resource", "route-overflow", "route-pending", "route-present-error",
              "route-present-host", "route-operation"}) {
            const auto name = std::string_view(variant);
            auto shared = sharedData(variant, "en-xa");
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            model.savedRoute = {"127.0.0.1", model.hosts[3].address};
            if (name == "route-connected")
                model.connected = true;
            const auto route = model.route, saved = model.savedRoute;
            const auto seed = model.randomSeed;
            const auto files = snapshot(root / "active");
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa",
                                1024, 768);
            auto map = make(*shared, session, buttons, messages);
            const auto known = buttons.get("worldmap " + model.hosts[1].address);
            const auto temporary = buttons.get("worldmaptempcon 0");
            const auto beforeBounds = known->bounds;
            Frame before(nullptr, SDL_DestroySurface);
            if (name.starts_with("route-present"))
                before = frame(*map);
            map->start();
            buttons.activate("worldmap_saveconnection");
            if (name == "route-reset") {
                require(model.route == std::vector<std::string>{"127.0.0.1"} && !map->takeError() &&
                            !map->takeRequest() && map->takeSoundCommands().empty(),
                        "Custom reset did not replace Save policy");
            } else if (name == "route-load") {
                require(model.route == saved && !map->takeError() && !map->takeRequest(), "Custom Load failed");
                cue(*map, "sounds/custom.wav", .5f);
                map->update(201);
                require(buttons.get("worldmap_texthelp")->caption == "Café",
                        "Custom route feedback fell back or split Unicode");
            } else {
                if (name == "route-pending") {
                    for (unsigned i = 0; i < 3; ++i)
                        buttons.activate("worldmap_saveconnection");
                    require(!map->takeError() && model.route.size() == 1,
                            "Pending queue rejected commands below its bound");
                    model.route = route;
                    buttons.activate("worldmap_saveconnection");
                }
                require(model.route == route && !map->takeRequest() && map->takeError() && !map->takeError() &&
                            map->takeSoundCommands().empty() && messages.visible(),
                        "Rejected route invocation published state/cues or lost feedback");
                messages.close();
                if (name != "route-pending")
                    require(buttons.get(known->id()) == known && same(known->bounds, beforeBounds) &&
                                buttons.get("worldmaptempcon 0") == temporary,
                            "Failed route preparation replaced live controls");
                if (before) {
                    const auto after = frame(*map);
                    for (int y = 50; y < 569; y += 13)
                        for (int x = 23; x < 1001; x += 13)
                            require(same(pixel(before, x, y), pixel(after, x, y)),
                                    "Failed route preflight changed map pixels");
                }
                buttons.activate("worldmap_saveconnection");
                map->update(500);
                require(model.route == route && !map->takeError() && !messages.visible(),
                        "Failed route provider retried or fell back");
            }
            require(model.savedRoute == saved && model.randomSeed == seed && snapshot(root / "active") == files,
                    "Route operation changed snapshot/RNG/storage");
        }
        {
            auto shared = sharedData();
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.route.resize(1);
            model.savedRoute = {"127.0.0.1", model.hosts[3].address};
            model.hosts[3].display = 0;
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                                768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            const auto sibling = buttons.add("worldmaptempcon 0", {1, 700, 5, 5});
            buttons.activate("worldmap_loadconnection");
            require(model.route == std::vector<std::string>{"127.0.0.1"} && buttons.contains(sibling) &&
                        map->takeError() && map->takeSoundCommands().empty(),
                    "Conflicting prepared control changed route or sibling");
        }
        rejects([&] { auto shared = sharedData("route-requires"); });
        check(SDL_RenderPresent(renderer.get()));
        return;
    }
    for (const bool defcon : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, defcon);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto sibling = buttons.add("sibling", {1, 700, 5, 5});
        auto map = make(*shared, session, buttons, messages);
        require(same(buttons.get("worldmap_largemap")->bounds, {23, 50, 978, 519}) &&
                    same(buttons.get("worldmap_close")->bounds, {605, 575, 13, 13}),
                "Map/control geometry changed");
        const auto h1 = session.state()->hosts[1].address, h2 = session.state()->hosts[2].address,
                   h3 = session.state()->hosts[3].address;
        require(buttons.get("worldmaptempcon 0") && buttons.get("worldmaptempcon 0")->caption == h2 &&
                    !buttons.get("worldmap " + h3),
                "Default visibility/temporary controls changed");
        buttons.activate("worldmap_close");
        require(!map->takeRequest(), "Prepared map acted before publication");
        auto image = frame(*map);
        require(same(pixel(image, 800, 400), defcon ? Rgb{70, 90, 110} : Rgb{20, 40, 60}),
                "Selected large bitmap changed");
        require(same(pixel(image, 349, 211), {0, 255, 0}) && same(pixel(image, 349, 376), {255, 255, 255}),
                "Reference/route marker priority changed");
        require(same(pixel(image, 22, 150), {3, 5, 7}) && same(pixel(image, 200, 50), {81, 138, 215}),
                "Map clipping/border changed");
        image = frame(*map, SDL_Rect{100, 100, 50, 50});
        require(same(pixel(image, 800, 400), {3, 5, 7}) &&
                    same(pixel(image, 125, 125), defcon ? Rgb{70, 90, 110} : Rgb{20, 40, 60}),
                "Caller clip was ignored");
        map->start();
        map->update(200);
        require(!same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Stipple advanced at exactly 200ms");
        map->update(201);
        map->update(401);
        require(!same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Stipple lost its accepted boundary");
        map->update(402);
        require(same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Stipple did not advance once after 200ms");
        map->update(1000);
        require(same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Stipple caught up after a late frame");
        const auto speed = session.state()->speed;
        session.state()->speed = 0;
        map->update(2000);
        require(!map->animating(), "Paused idle map requested animation");
        require(same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Paused stipple advanced");
        session.state()->speed = speed;
        map->update(2001);
        require(!same(pixel(frame(*map), 352, 300), {255, 255, 255}), "Resumed stipple lost retained time");
        unsigned presses = 0;
        buttons.setPressFeedback([&] { ++presses; });
        const auto localhost = buttons.get("worldmap 127.0.0.1")->bounds;
        buttons.pointer(PointerAction::Down, localhost.x + 1, localhost.y + 1);
        buttons.pointer(PointerAction::Up, localhost.x + 1, localhost.y + 1);
        require(!presses && !map->takeRequest(), "Localhost accepted a click or sound press");
        buttons.pointer(PointerAction::Down, 606, 576);
        image = frame(*map);
        require(presses == 1 && pixel(image, 606, 576).g > 150 && !map->takeRequest(),
                "Close pressed artwork or feedback changed");
        buttons.pointer(PointerAction::Up, 606, 576);
        const auto mouseClose = map->takeRequest();
        require(mouseClose && mouseClose->action == ExpandedMapAction::Close, "Mouse close did not request return");
        buttons.pointer(PointerAction::Move, 350, 212);
        image = frame(*map);
        const auto panel = pixel(image, 335, 232);
        require(buttons.tooltip().find(h1) != std::string::npos && panel.r == 8 && panel.g == 20 && panel.b <= 124,
                "Location hover panel or protocol tooltip changed");
        const auto files = snapshot(root / "active");
        const auto random = session.state()->randomSeed;
        const auto route = session.state()->route, saved = session.state()->savedRoute;
        buttons.activate("worldmap_saveconnection");
        require(!map->takeRequest() && session.state()->savedRoute == route && session.state()->route == route,
                "Disconnected Save did not copy the ordered route");
        buttons.activate("worldmap_loadconnection");
        require(!map->takeRequest() && session.state()->route == route, "Load did not restore the snapshot");
        buttons.activate("worldmap_cancel");
        require(!map->takeRequest() && session.state()->route == std::vector<std::string>{"127.0.0.1"},
                "Cancel did not reset the planned route");
        request(*map, buttons, "worldmap_connect", ExpandedMapAction::Connect);
        buttons.activate("worldmap " + h1);
        require(!map->takeRequest() && session.state()->route == std::vector<std::string>{"127.0.0.1", h1},
                "Location identity was translated or lost");
        buttons.activate("worldmap " + h1);
        session.state()->hosts[1].display = 1;
        require(!map->takeRequest(), "Changed clicked location retained a request");
        session.state()->hosts[1].display = 2;
        session.state()->route = route;
        session.state()->connected = true;
        map->update(2002);
        request(*map, buttons, "worldmap_connect", ExpandedMapAction::Disconnect);
        request(*map, buttons, "worldmap_cancel", ExpandedMapAction::Close);
        session.state()->savedRoute = {"127.0.0.1", h2};
        buttons.activate("worldmap_saveconnection");
        require(!map->takeRequest() && session.state()->savedRoute == route && session.state()->connected,
                "Connected Save was blocked or retained the old snapshot");
        map->setEventTime(2010);
        buttons.activate("worldmap_loadconnection");
        session.state()->speed = 0;
        require(map->animating(), "Paused status reveal did not request frames");
        map->update(2060);
        require(buttons.get("worldmap_texthelp")->caption.empty(), "Status bypassed retained float-rate rounding");
        map->update(2061);
        require(!map->takeRequest() && buttons.get("worldmap_texthelp")->caption == "Y",
                "Connected Load did not reveal selected status");
        map->update(6000);
        require(!map->animating(), "Finished paused status retained animation");
        session.state()->speed = speed;
        require(buttons.get("worldmap_texthelp")->caption ==
                    shared->content->catalogs()
                        .lookup("en", "org.hackerelite.base:map.expanded.cannot-modify")
                        .message.text,
                "Status reveal did not complete");
        session.state()->connected = false;
        session.state()->messages[0].links.clear();
        session.state()->missions[0].links.clear();
        map->update(6001);
        image = frame(*map);
        require(same(pixel(image, 349, 211), {255, 127, 0}), "Display-two marker did not follow reference removal");
        const auto local = buttons.get("worldmap 127.0.0.1")->bounds;
        shared->resources.reset();
        map->setEventTime(7000);
        buttons.pointer(PointerAction::Up, 202, 580);
        WorldMapViewport camera(1024);
        camera.setZoom(2.92f);
        auto p = camera.project(session.state()->hosts[1].location);
        require(same(buttons.get("worldmap " + h1)->bounds, {p.x - 3, p.y - 3, 7, 7}) &&
                    same(buttons.get("worldmap 127.0.0.1")->bounds, local),
                "Slider float stages or localhost target changed");
        buttons.pointer(PointerAction::Move, 1001, 309);
        map->update(7001);
        camera.pan({1001, 309}, 7001);
        p = camera.project(session.state()->hosts[1].location);
        require(same(buttons.get("worldmap " + h1)->bounds, {p.x - 3, p.y - 3, 7, 7}),
                "Expanded edge pan did not reposition controls");
        const auto after = buttons.get("worldmap " + h1)->bounds;
        map->update(7021);
        require(same(after, buttons.get("worldmap " + h1)->bounds), "Pan advanced at exactly 20ms");
        SDL_Event leave{};
        leave.type = SDL_EVENT_WINDOW_MOUSE_LEAVE;
        leave.window.windowID = SDL_GetWindowID(window.get());
        map->event(leave, 7022);
        map->update(10000);
        require(same(after, buttons.get("worldmap " + h1)->bounds), "Window leave retained edge panning");
        session.state()->route.resize(1);
        map->update(10001);
        require(!buttons.get("worldmaptempcon 0") && same(buttons.get("worldmap 127.0.0.1")->bounds, local),
                "Temporary refresh reset localhost or retained hidden hop");
        request(*map, buttons, "worldmap_cancel", ExpandedMapAction::Close);
        map->setEventTime(11000);
        buttons.activate("worldmap_saveconnection");
        require(session.state()->savedRoute == std::vector<std::string>{"127.0.0.1"},
                "Localhost-only Save did not replace the snapshot");
        session.state()->speed = 0;
        map->update(11050);
        require(buttons.get("worldmap_texthelp")->caption.empty(), "Save bypassed retained float-rate rounding");
        map->update(11051);
        require(buttons.get("worldmap_texthelp")->caption == "C" && map->animating(),
                "Save did not reveal its selected success caption while paused");
        map->update(11800);
        require(buttons.get("worldmap_texthelp")->caption == "Connection saved" && !map->animating(),
                "Save caption duration or text changed");
        session.state()->speed = speed;
        session.state()->route = route;
        map->update(11801);
        require(session.state()->savedRoute == std::vector<std::string>{"127.0.0.1"},
                "Route edit changed the independent saved snapshot");
        buttons.activate("worldmap_close");
        session.state()->route.resize(1);
        require(!map->takeRequest(), "Route change retained a stale request");
        session.state()->route = route;
        buttons.activate("worldmap_loadconnection");
        session.state()->savedRoute = {"127.0.0.1", h1};
        require(!map->takeRequest(), "Saved route change retained a stale load request");
        session.state()->savedRoute = saved;
        require(session.state()->savedRoute == saved && session.state()->randomSeed == random &&
                    snapshot(root / "active") == files,
                "Map changed RNG or wrote profile/session files");
        map->cancel();
        map->cancel();
        require(buttons.contains(sibling) && !buttons.get("worldmap_largemap") && !buttons.get("worldmap " + h1),
                "Cancellation removed sibling or leaked controls");
        map->draw();
    }
    for (const auto variant : {"module", "feature", "signature", "schema", "present-scope", "style",
                               "snapshot-present-scope", "snapshot-requires"}) {
        ButtonManager buttons;
        auto sibling = buttons.add("sibling", {1, 700, 5, 5});
        rejects([&] {
            auto shared = sharedData(variant);
            GameSession session;
            prepare(*shared, session);
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024,
                                768);
            auto invalid = make(*shared, session, buttons, messages);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(sibling), "Rejected map preparation leaked controls");
    }
    for (const auto variant :
         {"snapshot", "snapshot-only", "snapshot-invalid", "snapshot-after", "snapshot-wrong", "snapshot-budget",
          "snapshot-duplicate", "snapshot-effect", "snapshot-order", "snapshot-status-twice", "snapshot-missing",
          "snapshot-rate", "snapshot-layout", "snapshot-feature"}) {
        auto shared = sharedData(variant, "en-xa");
        GameSession session;
        prepare(*shared, session);
        session.state()->savedRoute = {"127.0.0.1", session.state()->hosts[3].address};
        const auto saved = session.state()->savedRoute, route = session.state()->route;
        const auto seed = session.state()->randomSeed;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa", 1024,
                            768);
        auto map = make(*shared, session, buttons, messages);
        buttons.activate("worldmap_saveconnection");
        require(session.state()->savedRoute == saved, "Prepared Save acted before publication");
        if (std::string_view(variant) == "snapshot-invalid")
            session.state()->speed = 5;
        map->start();
        buttons.activate("worldmap_saveconnection");
        const auto name = std::string_view(variant);
        const bool accepted = name == "snapshot" || name == "snapshot-only";
        require(session.state()->savedRoute == (accepted ? route : saved) && session.state()->route == route &&
                    session.state()->randomSeed == seed && snapshot(root / "active") == files && !map->takeRequest(),
                "Snapshot provider published an invalid or partial mutation");
        if (accepted) {
            require(!map->takeError() && !messages.visible(), "Valid snapshot provider failed");
            map->update(51);
            require(buttons.get("worldmap_texthelp")->caption == (name == "snapshot" ? "C" : ""),
                    "Custom snapshot caption was replaced by default feedback");
            map->update(201);
            require(buttons.get("worldmap_texthelp")->caption == (name == "snapshot" ? "Café" : ""),
                    "Custom snapshot split or lost Unicode text");
            frame(*map);
            map->cancel();
            session.state()->savedRoute = saved;
            buttons.activate("worldmap_saveconnection");
            require(session.state()->savedRoute == saved, "Cancelled Save acted");
        } else {
            require(map->takeError() && !map->takeError() && messages.visible() &&
                        buttons.get("worldmap_texthelp")->caption.empty(),
                    "Rejected snapshot lost feedback or published its caption");
            messages.close();
            buttons.activate("worldmap_saveconnection");
            map->update(1000);
            require(session.state()->savedRoute == saved && !map->takeError() && !messages.visible(),
                    "Failed snapshot provider retried or fell back");
        }
    }
    for (const auto variant : {"silent", "redirect", "status", "visible", "hidden", "after", "duplicate", "budget",
                               "wrong", "foreign", "connected", "advance-scope"}) {
        auto shared = sharedData(variant, "en-xa");
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en-xa", 1024,
                            768);
        auto map = make(*shared, session, buttons, messages);
        map->start();
        const auto files = snapshot(root / "active");
        const auto location = buttons.get("worldmap " + session.state()->hosts[1].address);
        const auto before = location ? location->bounds : SDL_Rect{};
        const auto name = std::string_view(variant);
        if (name == "visible") {
            auto image = frame(*map);
            require(same(pixel(image, 349, 211), {0, 255, 0}) && buttons.get("worldmaptempcon 1"),
                    "Custom presentation did not expose unlisted locations");
        } else if (name == "hidden") {
            require(!location && !buttons.get("worldmap 127.0.0.1"), "Hidden provider used default locations");
            frame(*map);
        } else if (name == "silent") {
            const auto saved = session.state()->savedRoute;
            buttons.activate("worldmap_saveconnection");
            buttons.activate("worldmap_close");
            map->update(10000);
            require(!map->takeRequest() && !map->takeError() && session.state()->savedRoute == saved,
                    "Silent map fell back");
        } else if (name == "redirect") {
            request(*map, buttons, "worldmap_saveconnection", ExpandedMapAction::Close);
        } else if (name == "status") {
            buttons.activate("worldmap_close");
            map->update(51);
            require(buttons.get("worldmap_texthelp")->caption == "C" && !map->takeRequest(),
                    "Custom status did not suppress close");
            map->update(199);
            require(buttons.get("worldmap_texthelp")->caption == "Caf", "Status revealed a partial UTF-8 character");
            map->update(201);
            require(buttons.get("worldmap_texthelp")->caption == "Café", "UTF-8 status was truncated");
            frame(*map);
            request(*map, buttons, "worldmap_close", ExpandedMapAction::Close);
        } else {
            if (name == "connected")
                session.state()->connected = true;
            if (name == "advance-scope")
                map->update(201);
            else
                buttons.activate("worldmap_zoomin");
            require(!map->takeRequest() && map->takeError() && !map->takeError() && messages.visible(),
                    "Invalid provider published an effect or lost feedback");
            require(!location || same(before, location->bounds), "Failed script published its staged zoom");
            messages.close();
            buttons.activate("worldmap_close");
            map->update(500);
            require(!map->takeRequest() && !map->takeError() && !messages.visible(),
                    "Failed provider retried or fell back");
        }
        require(snapshot(root / "active") == files, "Custom map wrote a profile/session");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        auto map = make(*shared, session, buttons, messages, token);
        map->start();
        messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 0);
        buttons.activate("worldmap_close");
        const auto saved = session.state()->savedRoute;
        buttons.activate("worldmap_saveconnection");
        require(!map->takeRequest() && session.state()->savedRoute == saved, "Modal did not block map activation");
        messages.close();
        buttons.activate("worldmap_close");
        const auto profile = session.state()->profile;
        auto restored =
            prepareSession(*shared->sessions, *shared->content, profile, [](ScriptCancellation) -> SessionState {
                throw std::runtime_error("Existing session unexpectedly called creation factory");
            });
        session.publish(restored, *shared->content);
        const auto restoredSaved = session.state()->savedRoute;
        buttons.activate("worldmap_saveconnection");
        require(session.state()->savedRoute == restoredSaved, "Retired map changed the new publication");
        require(session.state()->profile.registration.name == profile.registration.name && !map->takeRequest(),
                "Same-agent republication retained a request");
        auto image = frame(*map);
        require(same(pixel(image, 800, 400), {3, 5, 7}), "Retired publication still drew map");
        token->store(true);
        map->update(201);
        buttons.activate("worldmap_close");
        require(!map->takeRequest(), "Canceled map acted");
    }
    check(SDL_RenderPresent(renderer.get()));
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && !(argc == 6 && std::string_view(argv[5]) == "--route-edits"))
            throw std::runtime_error("Usage: expanded-map-contract FIXTURES ICU BASE FALLBACK_FONT");
        const auto path = [&](int index) {
            const std::string text(argv[index]);
            return fs::path(std::u8string(text.begin(), text.end()));
        };
        run(path(1), path(2), path(3), path(4), argc == 6);
        std::cout << "Expanded map checks passed\n";
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Expanded map: " << why.what() << '\n';
        return 1;
    }
}
