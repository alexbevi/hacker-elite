// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_source.h"
#include "app/view_tooltip.h"
#include "app/expanded_map.h"
#include "app/compact_map.h"
#include "ui/map_route.h"
#include "scripts/program.h"
#include "app/catalog_login_options.h"
#include "game/access_codes.h"
#include "game/session_command.h"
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
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> values{"test",       "--login",      "macos",      utf8(root),
                                        utf8(icu),    utf8(base),     "--profiles", utf8(root / "active"),
                                        "--fallback", utf8(fallback), "--locale",   locale};
        std::vector<char *> args;
        for (auto &value : values)
            args.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(args.size()), args.data(), 1);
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
            messages, session, *session.state(), *shared.resources, 1024, 7, "hacker-elite:expanded-map",
            shared.localized, std::move(cancellation));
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
        require(value && *value == expected && !map.takeRequest(), "Default map request was lost or repeated");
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
            using Target = SessionRouteEdit::Target;
            const auto originalRoute = model.route;
            const auto originalSaved = model.savedRoute;
            const std::vector<std::string> proposed{"127.0.0.1", h1};
            SessionRouteEdit edit(session, *shared->content, Target::Route, proposed);
            require(edit.state().route == proposed && model.route == originalRoute,
                    "Preparing a route edit changed the live route");

            model.savedRoute = {"127.0.0.1", h2};
            const auto changedSaved = model.savedRoute;
            rejects([&] { edit.commit(session); });
            require(model.route == originalRoute && model.savedRoute == changedSaved,
                    "Stale route edit changed either live route");
            model.savedRoute = originalSaved;

            SessionRouteEdit save(session, *shared->content, Target::SavedRoute, proposed);
            model.route = {"127.0.0.1", h3};
            const auto changedRoute = model.route;
            rejects([&] { save.commit(session); });
            require(model.route == changedRoute && model.savedRoute == originalSaved,
                    "Stale save edited either live route");
            model.route = originalRoute;

            ButtonManager buttons;
            buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                                  selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024,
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
                            .lookup("en", "hacker-elite:map.expanded.cannot-modify")
                            .message.text,
                    "Connected mutation lost default rejection text");
            request(*map, buttons, "worldmap_cancel", ExpandedMapAction::Close);
            require(model.connected && model.route == model.savedRoute && model.randomSeed == seed &&
                        snapshot(root / "active") == files && !map->takeError(),
                    "Route actions changed connection/RNG/storage or failed");
            frame(*map);
        }
        {
            auto shared = sharedData("bad-route-text");
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            model.savedRoute = {"127.0.0.1", model.hosts[3].address};
            const auto record = encodeSessionRecord(model, *shared->content);
            const auto files = snapshot(root / "active");
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            const auto known = buttons.get("worldmap " + model.hosts[1].address);
            const auto before = frame(*map);
            buttons.activate("worldmap_loadconnection");
            require(map->takeError() && !map->takeError() && messages.visible() && !map->takeRequest() &&
                        map->takeSoundCommands().empty() && encodeSessionRecord(model, *shared->content) == record &&
                        buttons.get(known->id()) == known && !buttons.get("worldmaptempcon 1"),
                    "Failed route text preparation published state, cues or controls");
            const auto after = frame(*map);
            for (int y = 50; y < 569; y += 13)
                for (int x = 23; x < 1001; x += 13)
                    require(same(pixel(before, x, y), pixel(after, x, y)), "Failed route preflight changed map pixels");
            messages.close();
            buttons.activate("worldmap_loadconnection");
            map->update(500);
            require(!map->takeError() && !messages.visible() && encodeSessionRecord(model, *shared->content) == record &&
                        snapshot(root / "active") == files,
                    "Failed route owner retried or wrote storage");
        }
        {
            auto shared = sharedData();
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            const auto id = "worldmap " + model.hosts[1].address;
            for (std::size_t i = 0; i < maxPendingSoundCommands; ++i)
                buttons.activate(id);
            require(!map->takeError(), "Fixed route cues exceeded their pending bound early");
            const auto record = encodeSessionRecord(model, *shared->content);
            const auto files = snapshot(root / "active");
            buttons.activate(id);
            require(map->takeError() && messages.visible() && map->takeSoundCommands().empty() &&
                        encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files,
                    "Pending cue overflow published a partial route edit");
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
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024,
                                768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            const auto sibling = buttons.add("worldmaptempcon 0", {1, 700, 5, 5});
            buttons.activate("worldmap_loadconnection");
            require(model.route == std::vector<std::string>{"127.0.0.1"} && buttons.contains(sibling) &&
                        map->takeError() && map->takeSoundCommands().empty(),
                    "Conflicting prepared control changed route or sibling");
        }
        check(SDL_RenderPresent(renderer.get()));
        return;
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, false);
        auto &model = *session.state();
        const auto route = std::vector<std::string>{"127.0.0.1", "128.185.0.8", "128.185.0.4"};
        const std::array points{WorldPoint{100, 100}, WorldPoint{200, 100}, WorldPoint{200, 200}};
        for (std::size_t i = 0; i < route.size(); ++i) {
            const auto host = std::ranges::find(model.hosts, route[i], &SessionHost::address);
            require(host != model.hosts.end(), "Missing host for trace render fixture");
            host->location = points[i];
        }
        const auto connect = [&](std::vector<std::string> path, bool connected = true) {
            auto candidate = session.prepareConnection(std::move(path), connected, *shared->content);
            session.commitConnection(candidate);
        };
        const auto script = Detail::readFile(root / "map_trace.lua", maxScriptSourceBytes);
        const auto profile = model.profile;
        for (const auto name : {"run", "restored"}) {
            if (std::string_view(name) == "restored") {
                auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
                session.publish(restored, *shared->content);
            }
            auto &state = *session.state();
            const auto &fonts = shared->assets->fonts;
            ButtonManager largeButtons, smallButtons;
            MessageBox largeMessages(shared->data, largeButtons, fonts, *shared->content, "en", 1024, 768);
            MessageBox smallMessages(shared->data, smallButtons, fonts, *shared->content, "en", 1024, 768);
            auto large = make(*shared, session, largeButtons, largeMessages);
            large->start();
            CompactMap small(*renderer, ViewSource(*shared, *shared->content), smallButtons, smallMessages,
                             session, state, 1024, "hacker-elite:compact-map");
            CompactMapView smallView(*renderer, fonts, shared->assets->theme, small);
            small.start();
            std::vector<Frame> frames;
            using enum ScriptKind;
            using Args = std::span<const ScriptValue>;
            const auto number = [](const ScriptValue &v) { return std::get<std::int64_t>(v); };
            ScriptProgram scenario(std::string(script.begin(), script.end()), "map_trace.lua", {
                {"connect", {Boolean}, Nil, [&](Args a) -> ScriptValue {
                    if (std::get<bool>(a[0])) connect(route);
                    else connect({route.front()}, false);
                    large->update(0);
                    return {};
                }},
                {"request_trace", {}, Nil, [&](Args) -> ScriptValue {
                    auto candidate = session.prepareSecurity(SecurityEvent::TraceRequest);
                    session.commitSecurity(candidate);
                    return {};
                }},
                {"cursor", {}, Integer, [&](Args) { return std::int64_t(session.displayedTraceCursor().value_or(-1)); }},
                {"advance", {}, Nil, [&](Args) -> ScriptValue {
                    const auto &progress = session.security()->progress;
                    state.date = std::max(progress.deadline, progress.nextUpdate) + 1;
                    auto candidate = session.prepareWorldUpdate();
                    session.commitSecurity(candidate);
                    return {};
                }},
                {"purchase", {String}, Nil, [&](Args a) -> ScriptValue {
                    state.account.balance = 6000;
                    connect({route.front(), route[1]});
                    auto login = session.prepareAuthentication(profile.registration.name, profile.registration.password);
                    require(login.has_value(), "Map upgrade purchase login failed");
                    session.commitAuthentication(*login);
                    auto purchase = session.prepareSoftwarePurchase(std::get<std::string>(a[0]), 1, *shared->content);
                    require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Upgrade purchase failed");
                    session.commitSoftwarePurchase(purchase, *shared->content);
                    connect({route.front()}, false);
                    return {};
                }},
                {"save", {}, Nil, [&](Args) -> ScriptValue {
                    session.save(*shared->sessions, *shared->content);
                    return {};
                }},
                {"capture", {Boolean}, Integer, [&](Args a) -> std::int64_t {
                    const auto seed = state.randomSeed;
                    if (std::get<bool>(a[0])) {
                        frames.push_back(frame(*large));
                    } else {
                        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
                        check(SDL_SetRenderDrawColor(renderer.get(), 3, 5, 7, 255));
                        check(SDL_RenderClear(renderer.get()));
                        smallView.draw(small);
                        frames.emplace_back(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
                        check(bool(frames.back()));
                    }
                    require(seed == state.randomSeed && !large->takeError() && !small.takeError(),
                            "Drawing a route failed or consumed gameplay RNG");
                    return frames.size();
                }},
                {"pixel", {Integer, Integer, Integer}, Integer, [&](Args a) -> std::int64_t {
                    const auto c = pixel(frames.at(number(a[0]) - 1), number(a[1]), number(a[2]));
                    return (c.r << 16) | (c.g << 8) | c.b;
                }},
            }, ScriptLimits{.hostCalls = 512});
            std::get<std::monostate>(scenario.invoke(name));
        }
    }
    for (const bool replaceDialog : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.savedRoute = {"127.0.0.1", model.hosts[2].address, model.hosts[3].address};
        model.route.resize(2);

        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto map = make(*shared, session, buttons, messages);
        map->start();
        const auto unrelated = buttons.add("worldmaptempcon 1", {1, 1, 1, 1});
        const auto registrations = buttons.registrations();
        const std::vector<std::shared_ptr<Button>> before(registrations.begin(), registrations.end());
        const auto route = model.route;

        buttons.activate("worldmap_loadconnection");
        const auto failure = map->takeError();
        require(failure && failure->find("Invalid or duplicate view control") != std::string::npos &&
                    messages.visible() && model.route == route && !buttons.get("worldmaptempcon 0") &&
                    map->takeSoundCommands().empty(),
                "Late marker collision published a route, control or cue");
        std::shared_ptr<Button> foreignDialog;
        if (replaceDialog) {
            messages.close();
            require(std::ranges::equal(before, buttons.registrations()),
                    "Failed marker registration changed control order");
            const auto &catalogs = shared->content->catalogs();
            require(messages.show(catalogs.lookup("en", "hacker-elite:ui.action.failed.title"),
                                  catalogs.lookup("en", "hacker-elite:ui.action.failed.body"), 0),
                    "Could not open the unrelated dialog");
            foreignDialog = buttons.get("msgbox_title");
        }
        map->cancel();
        require(messages.visible() == replaceDialog && (!foreignDialog || buttons.contains(foreignDialog)),
                "Expanded map teardown did not retire only its own dialog");
        messages.close();
        require(buttons.registrations().size() == 1 && buttons.contains(unrelated),
                "Expanded map teardown removed a control owned by another view");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        auto &savedHost = model.hosts[1], &temporaryHost = model.hosts[2];
        const auto saved = savedHost.address, temporary = temporaryHost.address;
        savedHost.targetable = true;
        temporaryHost.targetable = true;
        model.route = {"127.0.0.1", temporary};
        model.links = {saved};
        model.companyWorld = SessionCompanyWorld{{{"Outline", "", "", 0, 0, 0, 0, false}},
                                                 {{saved, "Saved server", "Outline", {}, 0, true, true, {}},
                                                  {temporary, "Route server", "Outline", {}, 0, true, true, {}}}};
        model.companyWorld->computers.front().layout = ComputerLayout::FileServer;
        const auto addRecord = [&](std::string_view address, std::string name, std::string password, std::string level) {
            auto &computers = model.companyWorld->computers;
            const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
            require(computer != computers.end(), "Map account fixture needs a canonical computer");
            return computer->records.append({{"Name", std::move(name)}, {"Password", std::move(password)},
                                             {"Security", std::move(level)}});
        };
        addRecord(saved, "outline.privileged", "outline.wrong", "0");
        const auto privileged = addRecord(saved, "outline.privileged", "outline.correct", "1");
        const auto duplicate = addRecord(saved, "outline.privileged", "outline.correct", "0");
        addRecord(saved, "outline.standard", "outline.other", "2");
        addRecord(temporary, "outline.same", "outline.same", "3");
        model.rememberCode({saved, userIdAccessCode("outline;privileged", "outline;correct")});
        model.rememberCode({saved, userIdAccessCode("outline.standard", "outline.other")});
        model.rememberCode({temporary, passwordAccessCode("outline.same")});

        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto map = make(*shared, session, buttons, messages);
        const auto a = buttons.get("worldmap " + saved)->bounds;
        const auto b = buttons.get("worldmaptempcon 0")->bounds;
        const auto white = [&](const Frame &image, int x, int y) {
            return same(pixel(image, x, y), {255, 255, 255});
        };
        auto image = frame(*map);
        require(white(image, a.x - 2, a.y - 2) && white(image, a.x - 1, a.y - 2) &&
                    white(image, a.x + a.w, a.y + a.h - 1) && !white(image, a.x + 1, a.y + a.h - 1),
                "Saved account outline did not use the first credential match and lowest security");
        const auto topPixels = [&](const Frame &rendered, SDL_Rect rect) {
            int count = 0;
            for (int x = rect.x - 3; x < rect.x + rect.w + 2; ++x)
                count += white(rendered, x, rect.y - 3);
            return count;
        };
        const auto dashed = topPixels(image, b);
        require(dashed > 0 && dashed < b.w + 5, "Password-only route credential lost its dashed outline");

        map->start();
        map->update(0);
        auto &computers = model.companyWorld->computers;
        const auto computer = std::ranges::find(computers, saved, &SessionComputer::address);
        const auto speed = model.speed;
        const auto script = Detail::readFile(root / "map_trace.lua", maxScriptSourceBytes);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto time = [](Args args) { return static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])); };
        ScriptProgram scenario(std::string(script.begin(), script.end()), "map_trace.lua", {
            {"set_access", {Boolean}, Nil, [&](Args args) -> ScriptValue {
                const bool accessible = std::get<bool>(args[0]);
                const char *password = accessible ? "outline.correct" : "outline.rotated";
                require(computer->records.setField(privileged, "Password", password) &&
                            computer->records.setField(duplicate, "Password", password),
                        "Cannot change the fixture credentials");
                model.rememberCode({saved, userIdAccessCode("outline.standard",
                                                           accessible ? "outline.other" : "outline.stale")});
                return {};
            }},
            {"pause", {Boolean}, Nil, [&](Args args) -> ScriptValue {
                model.speed = std::get<bool>(args[0]) ? 0 : speed;
                return {};
            }},
            {"tick", {Integer}, Nil, [&](Args args) -> ScriptValue {
                map->update(time(args));
                require(!map->takeError(), "Map update failed");
                return {};
            }},
            {"access_outline", {Boolean}, Boolean, [&](Args args) {
                const auto rendered = frame(*map);
                if (std::get<bool>(args[0])) {
                    const auto bounds = buttons.get("worldmap " + saved)->bounds;
                    return white(rendered, bounds.x - 2, bounds.y - 2);
                }
                return topPixels(rendered, buttons.get("worldmaptempcon 0")->bounds) > 0;
            }},
        });
        std::get<std::monostate>(scenario.invoke("account_poll"));
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        while (model.links.size() < 256) {
            auto host = model.hosts[1];
            host.address = "fixture-" + std::to_string(model.links.size());
            host.location = {int(model.links.size()) * 2, 140};
            host.display = 0;
            model.links.push_back(host.address);
            model.hosts.push_back(std::move(host));
        }
        auto &last = model.hosts.back();
        last.display = 1;
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto map = make(*shared, session, buttons, messages);
        map->start();
        const auto id = "worldmap " + last.address;
        require(buttons.get(id) && buttons.get("worldmaptempcon 0"), "Map did not compose the full link bank");
        last.display = 0;
        map->update(1);
        require(!buttons.get(id) && !map->takeError(), "A later marker batch retained a hidden link");
    }
    for (const bool defcon : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session, defcon);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto sibling = buttons.add("sibling", {1, 700, 5, 5});
        const std::string expired = "123.45.67.89";
        session.state()->links.push_back(expired);
        auto map = make(*shared, session, buttons, messages);
        require(!buttons.get("worldmap " + expired), "Expired bookmark published a map control");
        require(same(buttons.get("worldmap_largemap")->bounds, {23, 50, 978, 519}) &&
                    same(buttons.get("worldmap_close")->bounds, {605, 575, 13, 13}),
                "Map/control geometry changed");
        const auto h1 = session.state()->hosts[1].address, h2 = session.state()->hosts[2].address,
                   h3 = session.state()->hosts[3].address;
        require(!buttons.get("worldmap " + h3), "Unsaved host outside the route acquired a marker");
        buttons.activate("worldmap_close");
        require(!map->takeRequest(), "Prepared map acted before publication");
        auto image = frame(*map);
        const auto cancel = buttons.get("worldmap_cancel");
        require(cancel->caption == "Cancel" && buttons.get("worldmap_close")->caption.empty(),
                "Cancel and icon-only Close captions changed");
        const auto &font = shared->assets->fonts.get(FontRole::Small);
        const auto caption = font.layoutLegacy(cancel->caption);
        const auto last = caption.glyphs.back();
        const auto &glyph = font.glyph(last.codepoint);
        const auto b = cancel->bounds;
        const int x = b.x + b.w / 2 - caption.width / 2;
        const int rightmost = last.x + static_cast<int>(glyph.width) - 1;
        require(rightmost >= caption.width, "Fixture caption must extend past its measured width");
        require(same(pixel(image, x + rightmost, b.y + b.h / 2 + 2 + last.y + 1),
                     shared->assets->theme.color("DefaultText").rgb()),
                "The last glyph in Cancel was clipped");
        require(same(pixel(image, 800, 400), defcon ? Rgb{70, 90, 110} : Rgb{20, 40, 60}),
                "Selected large bitmap changed");
        require(same(pixel(image, 349, 211), {0, 255, 0}) && same(pixel(image, 349, 376), {255, 255, 255}),
                "Reference/route marker priority changed");
        require(same(pixel(image, 22, 150), {3, 5, 7}) && same(pixel(image, 200, 50), {81, 138, 215}),
                "Map clipping/border changed");
        const int captionX = x + rightmost, captionY = b.y + b.h / 2 + 2 + last.y + 1;
        image = frame(*map, SDL_Rect{captionX, captionY, 1, 1});
        require(same(pixel(image, captionX, captionY), shared->assets->theme.color("DefaultText").rgb()) &&
                    same(pixel(image, b.x + 1, b.y + 1), {3, 5, 7}),
                "Toolbar drawing escaped the caller's clip");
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
        require(mouseClose && *mouseClose == ExpandedMapAction::Close, "Mouse close did not request return");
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
        const auto statusBounds = buttons.get("worldmap_texthelp")->bounds;
        const auto statusBackground = shared->assets->theme.color("Background").rgb();
        const auto statusForeground = shared->assets->theme.color("DefaultText").rgb();
        const auto statusFrame = frame(*map);
        bool drawn = false;
        for (int y = statusBounds.y; y < statusBounds.y + statusBounds.h; ++y)
            for (int x = statusBounds.x; x < statusBounds.x + 30; ++x)
                drawn |= same(pixel(statusFrame, x, y), statusForeground);
        require(drawn, "Status caption text did not reach the canvas");
        const auto statusClip = frame(*map, SDL_Rect{statusBounds.x, statusBounds.y, 1, 1});
        require(same(pixel(statusClip, statusBounds.x, statusBounds.y), statusBackground) &&
                    same(pixel(statusClip, statusBounds.x + 1, statusBounds.y), {3, 5, 7}),
                "Status field background escaped its clip");
        map->update(6000);
        require(!map->animating(), "Finished paused status retained animation");
        session.state()->speed = speed;
        require(buttons.get("worldmap_texthelp")->caption ==
                    shared->content->catalogs()
                        .lookup("en", "hacker-elite:map.expanded.cannot-modify")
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
        WorldMapViewport camera({23, 50, 978, 519}, {{594, 315}, 1.f, 4.f});
        camera.setZoom(2.92f);
        auto p = camera.project(session.state()->hosts[1].location);
        require(same(buttons.get("worldmap " + h1)->bounds, {p.x - 3, p.y - 3, 7, 7}) &&
                    same(buttons.get("worldmap 127.0.0.1")->bounds, local),
                "Slider float stages or localhost target changed");
        buttons.pointer(PointerAction::Move, 1001, 309);
        map->update(7001);
        camera.scrollBy(79.f / 3500.f, 0);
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
    for (const auto variant : {"retired-feature", "retired-snapshot", "retired-edit", "retired-target"})
        rejects([&] { auto ignored = sharedData(variant); });
    for (const auto variant : {"bad-label", "bad-tip"}) {
        ButtonManager buttons;
        const auto sibling = buttons.add("sibling", {1, 700, 5, 5});
        rejects([&] {
            auto shared = sharedData(variant);
            GameSession session;
            prepare(*shared, session);
            buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                                  selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
            auto map = make(*shared, session, buttons, messages);
        });
        require(buttons.drawing().size() == 1 && buttons.contains(sibling), "Bad map text leaked controls");
    }
    {
        using Ink = std::vector<std::pair<int, int>>;
        Ink english;
        for (const auto locale : {"en", "fr"}) {
            const bool french = std::string_view(locale) == "fr";
            auto shared = sharedData(french ? "french" : "", locale);
            GameSession session;
            prepare(*shared, session);
            auto &model = *session.state();
            model.speed = 0;
            model.route.resize(1);
            auto &host = model.hosts[1];
            model.links = {host.address};
            host.location = {310, 180};
            host.name.key = "hacker-elite:session.host.internal";
            host.name.arguments.clear();
            host.name.references.clear();

            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, locale, 1024, 768);
            auto map = make(*shared, session, buttons, messages);
            map->start();
            const SDL_Rect bounds{23, 50, 978, 519};
            WorldMapViewport camera(bounds, {{594, 315}, 1.f, 4.f});
            const auto unzoomed = camera.project(host.location);
            const SDL_Point base{unzoomed.x - 3, unzoomed.y - 3};
            const auto labelInk = [&](const Frame &image, SDL_Point marker) {
                Ink ink;
                for (int y = -20; y < 28; ++y)
                    for (int x = -165; x < 165; ++x) {
                        const auto pixelColor = pixel(image, marker.x + x, marker.y + y);
                        if (pixelColor.r > 190 && pixelColor.g > 190 && pixelColor.b > 190)
                            ink.emplace_back(x, y);
                    }
                return ink;
            };

            const auto initial = labelInk(frame(*map), base);
            require(initial.size() > 1, "Map location label did not draw");
            if (french)
                require(initial != english, "Localized map label matched the English label");
            else
                english = initial;

            buttons.activate("worldmap_zoomin");
            camera.setZoom(1.1f);
            const auto scroll = camera.scroll();
            const int dx = int(static_cast<long double>(bounds.w) * scroll.x);
            const int dy = int(static_cast<long double>(bounds.h) * scroll.y);
            const SDL_Point zoomed{
                int(static_cast<long double>(base.x - bounds.x - dx) * camera.zoom() + bounds.x),
                int(static_cast<long double>(base.y - bounds.y - dy) * camera.zoom() + bounds.y)};
            require(labelInk(frame(*map), zoomed) == initial, "Zoom scaled the label or changed its marker offset");

            const auto [firstX, firstY] = initial.front();
            const auto [lastX, lastY] = initial.back();
            const SDL_Rect clip{zoomed.x + firstX, zoomed.y + firstY, 1, 1};
            const auto clipped = frame(*map, clip);
            require(labelInk(clipped, zoomed) == Ink{initial.front()} &&
                        same(pixel(clipped, zoomed.x + lastX, zoomed.y + lastY), {3, 5, 7}),
                    "Zoomed label ignored the caller clip");
        }
    }
    for (const auto locale : {"fr", "de"}) {
        const bool french = std::string_view(locale) == "fr";
        auto shared = sharedData(french ? "french" : "", locale);
        require(shared->content->sha256() == ContentSet::load({base}, &shared->data).sha256(),
                "Expanded map catalogs changed gameplay identity");
        if (french)
            fs::remove_all(root / "expanded-french");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 0;
        const auto route = model.route;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, locale,
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, locale, 1024, 768);
        auto map = make(*shared, session, buttons, messages);
        map->start();
        require(buttons.get("worldmap_saveconnection")->caption == (french ? "Garder" : "Save"),
                "Expanded map ignored its frozen label catalog");
        map->setEventTime(100);
        buttons.activate("worldmap_saveconnection");
        require(model.savedRoute == route && model.route == route && !map->takeRequest(),
                "Translated Save changed snapshot semantics");
        if (french) {
            map->update(150);
            require(buttons.get("worldmap_texthelp")->caption.empty(), "French reveal started at equality");
            map->update(151);
            require(buttons.get("worldmap_texthelp")->caption == "C", "French status did not start");
            map->update(299);
            require(buttons.get("worldmap_texthelp")->caption == "Caf", "French status split UTF-8");
            map->update(301);
            require(buttons.get("worldmap_texthelp")->caption == "Café", "French status was not completed");
            const auto marker = buttons.get("worldmap " + route[1])->bounds;
            buttons.pointer(PointerAction::Move, marker.x + 1, marker.y + 1);
            const auto panel = frame(*map);
            const int panelX = marker.x - 15, panelY = marker.y + 20;
            require(same(pixel(panel, panelX, panelY), {81, 138, 215}), "Localized hover panel was not drawn");
            bool ink = false;
            for (int y = panelY + 17; y < panelY + 29; ++y)
                for (int x = panelX + 5; x < panelX + 50; ++x) {
                    const auto color = pixel(panel, x, y);
                    ink |= color.r > 170 && color.g > 170 && color.b > 170;
                }
            require(ink, "Localized hover row did not draw below the first row");
        } else {
            map->update(20000);
            require(buttons.get("worldmap_texthelp")->caption ==
                        shared->content->catalogs().lookup(locale, "hacker-elite:map.expanded.connection-saved").message.text,
                    "Fallback status ignored its catalog");
        }
        frame(*map);
        request(*map, buttons, "worldmap_close", ExpandedMapAction::Close);
        require(snapshot(root / "active") == files && !map->takeError(), "Translated map failed or wrote storage");
    }
    for (const auto variant : {"bad-status", "bad-status-layout", "invalid-state"}) {
        auto shared = sharedData(std::string_view(variant) == "invalid-state" ? "" : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto route = model.route, saved = model.savedRoute;
        const auto seed = model.randomSeed;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto map = make(*shared, session, buttons, messages);
        buttons.activate("worldmap_saveconnection");
        require(model.savedRoute == saved, "Prepared Save acted before publication");
        map->start();
        if (std::string_view(variant) == "invalid-state")
            model.speed = 5;
        buttons.activate("worldmap_saveconnection");
        require(model.savedRoute == saved && model.route == route && model.randomSeed == seed &&
                    !map->takeRequest() && map->takeSoundCommands().empty() && map->takeError() &&
                    !map->takeError() && messages.visible() && buttons.get("worldmap_texthelp")->caption.empty(),
                "Rejected Save published snapshot, caption or cues");
        messages.close();
        buttons.activate("worldmap_saveconnection");
        map->update(1000);
        require(model.savedRoute == saved && !map->takeError() && !messages.visible() &&
                    snapshot(root / "active") == files,
                "Failed Save owner retried or wrote storage");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        auto map = make(*shared, session, buttons, messages, token);
        map->start();
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 0);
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
