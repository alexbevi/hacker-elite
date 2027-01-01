// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "desktop_input.h"
#include "inspection_scenario.h"
#include "session_record_frame.h"
#include "game/session_creation.h"
#include "game/gateway_catalogue.h"
#include "game/gateway_exchange.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <map>

using namespace HackerElite;
namespace {
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
using Files = std::map<std::filesystem::path, std::pair<std::vector<std::uint8_t>, std::filesystem::file_time_type>>;
Files diskSnapshot(const std::filesystem::path &root) {
    Files result;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                             entry.last_write_time()};
    return result;
}

void writeLegacyExchange(const std::filesystem::path &home, const StoredSession &saved) {
    auto body = nlohmann::json::parse(saved.record.begin() + 8, saved.record.end() - 4);
    auto &events = body.at("state").at("world_schedule").at("events");
    const auto row = std::ranges::find_if(events, [](const auto &event) {
        if (event.at("kind") != "pack-stateless") return false;
        const auto &pack = event.at("pack");
        return pack.at("owner") == "hacker-elite" && pack.at("name") == "gateway-exchange";
    });
    require(row != events.end(), "Missing gateway exchange in saved fixture");
    auto order = nlohmann::json::parse(row->at("pack").at("payload").get<std::string>());
    (*row)["kind"] = "gateway-exchange";
    (*row)["exchange"] = std::move(order);
    row->erase("pack");
    Test::writeSessionWireFrame(home / ("Agent.state" + std::to_string(saved.slot)), body);
}

void runDeliveryScenario(const std::filesystem::path &root, const std::filesystem::path &base,
                         const std::filesystem::path &home, const CatalogLoginData &shared,
                         const OnboardingProfile &profile) {
    using Test::Scenario::leaf;
    using Test::Scenario::Snapshots;
    std::unique_ptr<ContentSet> content;
    std::unique_ptr<GameSession> session;
    Snapshots<Files> files;
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<std::optional<GatewayExchange>> orders;
    Snapshots<SessionGateway> gateways;
    Snapshots<std::array<std::string, 3>> notices;
    Snapshots<SessionRandomState> randomStates;
    const auto world = [&]() -> SessionState & { return *session->state(); };
    const auto bytes = Detail::readFile(root / "gateway_exchange_delivery.lua", maxScriptSourceBytes);
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "gateway_exchange_delivery.lua", {
        {"restore", {String}, Nil, [&](Args args) -> ScriptValue {
            const auto &provider = std::get<std::string>(args[0]);
            std::vector<std::filesystem::path> packs{base};
            if (!provider.empty()) packs.push_back(root / leaf(provider));
            auto selected = std::make_unique<ContentSet>(ContentSet::load(packs, &shared.data));
            auto opened = prepareSession(*shared.sessions, *selected, profile, {}, {}, nullptr, shared.resources->reader());
            auto next = std::make_unique<GameSession>();
            next->publish(opened, *selected);
            session = std::move(next);
            content = std::move(selected);
            return {};
        }},
        {"deadline", {}, Integer, [&](Args) -> std::int64_t {
            const auto &events = world().worldSchedule->events;
            const auto event = std::ranges::find_if(events, isGatewayExchangeEvent);
            return event == events.end() ? 0 : event->date;
        }},
        {"rename_exchange_event", {}, Nil, [&](Args) -> ScriptValue {
            auto &events = world().worldSchedule->events;
            const auto event = std::ranges::find_if(events, isGatewayExchangeEvent);
            require(event != events.end() && event->pack.has_value(), "Missing saved exchange event");
            event->pack->owner = "org.example.flow";
            event->pack->name = "copied-exchange";
            return {};
        }},
        {"at", {Integer}, Nil, [&](Args args) -> ScriptValue {
            world().date = static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]));
            world().worldNextUpdate = 0;
            return {};
        }},
        {"dispatch", {}, Boolean, [&](Args) -> ScriptValue {
            try {
                auto update = session->prepareWorldUpdate();
                session->commitSecurity(update);
                return true;
            } catch (const std::runtime_error &failure) {
                if (std::string_view(failure.what()) != "Scheduled world event evaluation failed") throw;
                return false;
            }
        }},
        {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(world(), *content)); }},
        {"disk", {}, Integer, [&](Args) { return files.capture(diskSnapshot(home)); }},
        {"pending", {}, Integer, [&](Args) { return orders.capture(pendingGatewayExchange(world())); }},
        {"ready", {}, Integer, [&](Args) { return orders.capture(world().gateway.readyExchange); }},
        {"installed", {}, Integer, [&](Args) {
            auto gateway = world().gateway;
            gateway.readyExchange.reset();
            return gateways.capture(std::move(gateway));
        }},
        {"balance", {}, Integer, [&](Args) -> std::int64_t { return world().account.balance; }},
        {"messages", {}, Integer, [&](Args) -> std::int64_t { return world().messages.size(); }},
        {"random", {}, Integer, [&](Args) { return randomStates.capture(world().randomSeed); }},
        {"sender", {}, String, [&](Args) { return world().messages.back().sender; }},
        {"saved_sender", {}, String, [&](Args) {
            const auto record = encodeSessionRecord(world(), *content);
            return decodeSessionRecord(record, profile, *content).messages.back().sender;
        }},
        {"subject_key", {}, String, [&](Args) { return world().messages.back().subject.key; }},
        {"notice", {}, Integer, [&](Args) {
            const auto &notice = world().messages.back();
            return notices.capture({formatSessionText(*content, "en", notice.from),
                formatSessionText(*content, "en", notice.subject), formatSessionText(*content, "en", notice.body)});
        }},
    });
    suite.invoke("run");
    suite.invoke("run_legacy");
    suite.invoke("reject_renamed_order");
}

void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, const std::filesystem::path &examples, std::string variant,
         const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Gateway catalogue", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    const bool synthetic = retail.empty();
    // Keep offset cases last: native baseOffset survives page and session replacement.
    for (const auto scenario : {"default", "custom", "fallback", "translated", "single", "empty", "bad-entry",
                                "bad-details", "bad-image", "access", "rule-error", "exchange-custom", "exchange-retry",
                                "exchange-order-authored", "exchange-order-invalid", "exchange-order-interrupted",
                                "exchange-legacy-order-interrupted", "dynamic",
                                "dynamic-custom", "missing", "scroll", "short", "offset-retained"}) {
        const std::string test = scenario;
        const bool dynamic = test == "dynamic", dynamicCustom = test == "dynamic-custom";
        const bool retryDelivery = test == "exchange-retry";
        const bool authoredPurchase = test == "exchange-order-authored";
        const bool interruptedPurchase = test == "exchange-order-interrupted" ||
                                        test == "exchange-legacy-order-interrupted";
        const bool failedPurchase = test == "exchange-order-invalid" || interruptedPurchase;
        if (!synthetic && (dynamic || dynamicCustom || test == "bad-image" || test == "missing" ||
                           test == "scroll" || test == "short" || test == "offset-retained")) continue;
        std::cout << "Checking " << test << std::endl;
        const auto home = root / (test + "-profiles");
        std::filesystem::create_directory(home);
        const auto assets = !synthetic ? retail
                          : dynamic || dynamicCustom ? root / "dynamic-resources"
                          : test == "scroll" || test == "short" || test == "missing" ? root / (test + "-resources") : root;
        std::vector<std::string> arguments{"test",       "--login",  variant,      utf8(assets),
                                           utf8(data),   utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale",   test == "fallback" ? "fr" : "en"};
        const bool reload = synthetic && test == "default";
        if (test == "short") arguments.insert(arguments.end(), {"--pack", utf8(root / "scroll")});
        if (reload) arguments.insert(arguments.end(), {"--pack", utf8(root / "exchange"), "--dev-pack", utf8(base)});
        const bool custom = test == "custom" || test == "fallback";
        if (custom) arguments.insert(arguments.end(), {"--pack", utf8(examples / "org.example.gateway-catalogue")});
        if (test == "translated" || test == "single" || test == "empty" || test == "bad-entry" ||
            test == "bad-details" || test == "scroll" || test == "rule-error" || test == "exchange-custom" ||
            retryDelivery || dynamicCustom || authoredPurchase || failedPurchase)
            arguments.insert(arguments.end(), {"--pack", utf8(root / test)});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "gateway-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create catalogue profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        shared->sessions->save(state, *shared->content);
        GameSession session;
        const auto restore = [&](GameSession &owner) {
            auto opening = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr,
                                          shared->resources->reader());
            owner.publish(opening, *shared->content);
        };
        restore(session);
        const auto disk = diskSnapshot(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto button = [&](std::string_view id) {
            auto b = desktop.buttons().get(id);
            if (!b)
                throw std::runtime_error(test + ": missing " + std::string(id) + ": " +
                                         desktop.takeError().value_or("no controller error"));
            return b;
        };
        const auto click = [&](std::string_view id) {
            const auto b = button(id);
            float x, y;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
            SDL_Event e{};
            e.type = SDL_EVENT_MOUSE_MOTION;
            e.motion.windowID = SDL_GetWindowID(window.get());
            e.motion.x = x;
            e.motion.y = y;
            desktop.event(e, ++now);
            e = {};
            e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            e.button.x = x;
            e.button.y = y;
            desktop.event(e, ++now);
            e.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop.event(e, ++now);
        };
        const auto advance = [&](std::uint32_t elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        const auto snapshot = [&] { return encodeSessionRecord(*session.state(), *shared->content); };
        const auto key = [&](SDL_Keycode value, SDL_WindowID id) {
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.windowID = id;
            e.key.key = value;
            desktop.event(e, ++now);
        };
        const auto frame = [&] {
            desktop.draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(pixels));
            return pixels;
        };
        const auto colorCount = [&](SDL_Rect bounds, Rgb color) {
            const auto pixels = frame();
            unsigned count = 0;
            for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
                for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                    Uint8 r, g, b, a;
                    check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
                    if (std::abs(int(r) - color.r) <= 3 && std::abs(int(g) - color.g) <= 3 &&
                        std::abs(int(b) - color.b) <= 3)
                        ++count;
                }
            return count;
        };
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        const auto link = std::ranges::find(session.state()->links, "128.185.0.8");
        require(link != session.state()->links.end(), "Missing Internal Services link");
        click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.remotePrincipal() && session.permitsRemote(RemoteOperation::ExchangeGateway),
                "Login did not grant catalogue permission");
        const auto menu = button("menuscreentext 4 8 128.185.0.8");
        const auto before = snapshot();
        click(menu->id());
        if (test == "bad-entry" || test == "rule-error" || test == "missing") {
            require(desktop.messages().visible() && desktop.buttons().contains(menu) &&
                        !desktop.buttons().get("changegateway_close"),
                    "Failed entry replaced the menu or leaked controls");
            require(snapshot() == before && diskSnapshot(home) == disk, "Failed entry changed world/storage");
            click("msgbox_close");
            if (test == "rule-error") {
                click(menu->id());
                require(desktop.messages().visible() && desktop.buttons().contains(menu),
                        "Failed selected quote fell back on retry");
            }
            continue;
        }
        if (desktop.buttons().contains(menu))
            throw std::runtime_error(test + ": entry failed: " + desktop.takeError().value_or("no controller error"));
        if (dynamicCustom) {
            advance(2000);
            require(button("changegateway_title 0")->caption == "Authored Gateway é  " &&
                        button("changegateway_title 1")->caption.empty(),
                    "Custom provider could not select dynamic authored labels independently of stock offers");
            click("changegateway_title 0");
            advance(5000);
            require(button("changegateway_text")->caption == "Authored gateway description." &&
                        snapshot() == before && diskSnapshot(home) == disk,
                    "Custom provider lost the dynamic description or introduced state changes");
            continue;
        }
        const bool localized = custom || dynamic || test == "translated" || test == "bad-details";
        const auto picture = button("changegateway_picture")->bounds;
        require(button("changegateway_title 0")->bounds.x == 20 && button("changegateway_title 9")->bounds.y > 300 &&
                    picture.w == 200 && picture.h == 140,
                "Catalogue row or thumbnail geometry changed");
        if (!localized)
            require(picture.x == 245 && button("changegateway_close")->bounds.y == 370 &&
                        button("changegateway_stats1")->bounds.w == 110,
                    "Reference layout differs from native");
        else
            require(picture.x == 45 + button("changegateway_title 0")->bounds.w &&
                        button("changegateway_title 0")->bounds.w >= 330,
                    "Translated text did not select the measured layout");
        require(snapshot() == before && diskSnapshot(home) == disk, "Entry changed world/storage");
        const auto initial = button("changegateway_text")->caption;
        advance(2000);
        if (test == "empty") {
            require(button("changegateway_title 0")->caption.empty() &&
                        button("changegateway_text")->caption == "accessing...",
                    "Empty catalogue fabricated details");
        } else {
            const auto row = button("changegateway_title 0")->caption;
            require(row.find(custom                      ? "TRINITY"
                             : test == "offset-retained" || test == "short" ? "MEMORY"
                                                         : "ALPHA") != std::string::npos,
                    "Visible rows ignored selected catalogue order/text");
            require(button("changegateway_text")->caption != initial, "Current gateway details did not reveal");
            if (!custom)
                require(button("changegateway_stats1")->caption == "Max CPUs : 1\nMax Memory : 32Gq",
                        "Current gateway stats differ from source capacities");
            if (custom) {
                require(button("changegateway_text")->caption.find("80 percent") != std::string::npos,
                        "Current selection lost the custom description");
                const auto alpha = button("changegateway_title 9")->bounds;
                require(colorCount({alpha.x + 5, alpha.y + 3, alpha.w - 15, alpha.h - 6},
                                   shared->assets->theme.color("DefaultText").rgb()) > 8,
                        "Custom 80-percent quote did not make the current gateway affordable");
            }
            if (synthetic)
                require(colorCount({picture.x + 2, picture.y + 2, 195, 135}, {40, 80, 120}) == 195 * 135,
                        "Current gateway image used sorted index, blending or rescaling");
            if (test == "single" || test == "short" || test == "offset-retained") {
                const auto previous = button("changegateway_text")->caption;
                click("changegateway_title 9");
                require(button("changegateway_text")->caption == previous &&
                            button("changegateway_title 9")->caption.empty(),
                        "Empty row destroyed selected details");
            } else if (test != "access" && !dynamic) {
                const int selected = custom ? 0 : 9;
                const auto old = button("changegateway_text")->caption;
                std::filesystem::path image;
                if (test == "bad-image") {
                    image = root / "graphics/gateway/gateway_t9.tif";
                    std::filesystem::rename(image, image.string() + ".hidden");
                }
                click("changegateway_title " + std::to_string(selected));
                if (test == "bad-details" || test == "bad-image") {
                    require(desktop.messages().visible() && button("changegateway_text")->caption == old,
                            "Failed selection published details or destroyed page");
                    require(snapshot() == before, "Failed selection changed world state");
                    click("msgbox_close");
                    if (synthetic)
                        require(colorCount({picture.x + 2, picture.y + 2, 195, 135}, {40, 80, 120}) == 195 * 135,
                                "Failed selection replaced thumbnail");
                    if (test == "bad-image") {
                        std::filesystem::rename(image.string() + ".hidden", image);
                        click("changegateway_title 9");
                        advance(2000);
                        require(button("changegateway_text")->caption != old, "Healthy thumbnail retry failed");
                    } else {
                        click("changegateway_title 1");
                        advance(2000);
                        require(button("changegateway_text")->caption != old, "Healthy caption retry failed");
                    }
                } else {
                    advance(1499);
                    const auto partial = button("changegateway_text")->caption;
                    advance(1);
                    require(partial != button("changegateway_text")->caption, "Description did not finish at 1500ms");
                    if (test == "default") {
                        const std::string stats = "Max Security : 3\nBandwidth : 8Gqs";
                        advance(static_cast<std::uint32_t>(stats.size() * 50 - 1500 - 1));
                        require(button("changegateway_stats2")->caption != stats,
                                "Stats finished before byte-length times 50ms");
                        advance(1);
                        require(button("changegateway_stats2")->caption == stats,
                                "Stats missed their native reveal boundary");
                    }
                    advance(5000);
                    if (synthetic && test != "scroll")
                        require(colorCount({picture.x + 2, picture.y + 2, 195, 135}, {130, 80, 120}) == 195 * 135,
                                "Selection did not use source thumbnail identity");
                    if (test == "default") {
                        const auto dim = shared->assets->theme.color("DimmedText").rgb();
                        require(colorCount({25, 140, 210, 15}, dim) > 8, "Unaffordable offer was not dimmed");
                        session.state()->account.balance = 200000;
                        advance(1);
                        require(colorCount({25, 140, 210, 15}, shared->assets->theme.color("DefaultText").rgb()) > 8,
                                "Live funds did not refresh affordability");
                        session.state()->account.balance = 3000;
                        advance(1);
                    }
                }
            }
        }
        if (test == "access") {
            auto change = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(change);
            const auto revoked = snapshot();
            desktop.buttons().activate("changegateway_title 9");
            desktop.buttons().activate("changegateway_buy");
            desktop.buttons().activate("changegateway_close");
            require(snapshot() == revoked && !desktop.messages().visible(), "Stale access retained catalogue actions");
            continue;
        }
        if (test == "scroll") {
            session.state()->account.balance = 200000;
            advance(1);
            const auto details = button("changegateway_text")->caption;
            click("scrolldown changegatewayscroll");
            click("scrolldown changegatewayscroll");
            require(button("changegateway_title 0")->caption.find("MEMORY") != std::string::npos &&
                        button("changegateway_text")->caption == details,
                    "Scroll changed details or ignored offset");
            const auto row = button("changegateway_title 0");
            const auto scrolled = snapshot();
            click("changegateway_buy");
            require(button("changegateway_close")->caption == "Cancel", "Scrolled selection did not open review");
            click("changegateway_close");
            require(desktop.buttons().contains(row) && row->caption.find("MEMORY") != std::string::npos &&
                        button("changegateway_text")->caption == details && snapshot() == scrolled,
                    "Cancel lost the scrolled catalogue, selected details or world state");
            click("changegateway_close");
            advance(1500);
            click(menu->id());
            require(button("changegateway_title 0")->caption.find("MEMORY") != std::string::npos,
                    "Reopening reset native process scroll offset or auto-scrolled to current gateway");
        }
        const auto beforeUpgrade = snapshot();
        click("changegateway_buy");
        require(!desktop.messages().visible() && snapshot() == beforeUpgrade && diskSnapshot(home) == disk,
                "Upgrade applied a charge or scheduled an order before confirmation");
        if (button("changegateway_close")->caption == "Cancel")
            click("changegateway_close");
        key(SDLK_RETURN, SDL_GetWindowID(window.get()));
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()) + 1);
        require(bool(desktop.buttons().get("changegateway_close")), "Return or foreign Escape navigated");
        session.state()->speed = 0;
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
        require(bool(desktop.buttons().get("changegateway_close")), "Paused Escape navigated");
        if (test == "default" || test == "fallback") {
            auto pixels = frame();
            check(SDL_SaveBMP(
                pixels.get(),
                utf8(root / (test == "default" ? "gateway-catalogue.bmp" : "gateway-catalogue-fallback.bmp")).c_str()));
        }
        const auto retired = button("changegateway_title 0");
        click("changegateway_close");
        require(bool(desktop.buttons().get(menu->id())) && !desktop.buttons().contains(retired),
                "Close did not restore same-host menu or retire controls while paused");
        require(diskSnapshot(home) == disk, "Catalogue wrote profile data");
        session.state()->speed = 1;
        advance(1500);
        click(menu->id());
        require(bool(desktop.buttons().get("changegateway_close")), "Reopening did not reach the catalogue");
        key(SDLK_ESCAPE, SDL_GetWindowID(window.get()));
        require(bool(desktop.buttons().get(menu->id())), "Positive-speed Escape failed to return");
        if (test != "default" && test != "exchange-custom" && !retryDelivery && !dynamic &&
            !authoredPurchase && !failedPurchase) continue;

        advance(1500);
        session.state()->account.balance = 30000;
        click(menu->id());
        const auto repriceTradeIn = [&] {
            GatewayDefinitions definitions;
            definitions.load(*shared->resources);
            auto &gateway = session.state()->gateway;
            const auto *installed = gateway.resolveDefinition(definitions);
            require(installed, "Missing installed gateway for quote check");
            gateway.snapshot = *installed;
            gateway.snapshot->cost += 1000;
            gateway.definitionValue = gateway.snapshot->cost;
        };
        if (reload) {
            const auto beforeArtwork = snapshot();
            const Test::InspectionScenario artwork(*renderer, *window, root, "gateway_catalogue_artwork.lua");
            now = artwork("run", desktop, *shared, now);
            require(snapshot() == beforeArtwork && diskSnapshot(home) == disk,
                    "Thumbnail artwork reload changed world or profile data");
            const auto replace = [&](const char *manifest) {
                std::filesystem::copy_file(root / manifest, root / "exchange/manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                key(SDLK_F5, SDL_GetWindowID(window.get()));
            };
            const auto original = button("changegateway_title 1");
            const auto installedGateway = session.state()->gateway;
            const auto queueBeforeReview = session.state()->worldSchedule;
            const auto queueWhileReviewing = [&] {
                auto &world = *session.state();
                queueGatewayExchange(*world.worldSchedule, world.date + 1440 * 60,
                                     {"Concurrent gateway", 1, 16, 0, 15000});
                return snapshot();
            };
            const auto beforeSelection = snapshot();
            replace("bad-selection.json");
            const auto badSelection = desktop.takeError().value_or("no diagnostic");
            require(badSelection.find("Initial gateway offer is outside the catalogue") != badSelection.npos &&
                        desktop.messages().visible() && desktop.buttons().contains(original) &&
                        snapshot() == beforeSelection && diskSnapshot(home) == disk,
                    "Invalid opening selection replaced the catalogue or changed the session");
            click("msgbox_close");
            replace("replacement.json");
            if (const auto error = desktop.takeError())
                throw std::runtime_error("Valid opening selection failed: " + *error);
            require(!desktop.buttons().contains(original) && button("model_0")->bounds.x == 40 &&
                        button("model_0")->caption.find("8750") != std::string::npos &&
                        snapshot() == beforeSelection,
                    "Gateway reload did not select the replacement window and price column");
            require(colorCount({292, 122, 195, 135}, {40, 80, 120}) == 195 * 135,
                    "Replacement could not show artwork for an offer other than its selection");
            repriceTradeIn();
            advance(1);
            advance(1);
            require(button("model_0")->caption.find("8750") != std::string::npos && !desktop.messages().visible(),
                    "Replacement did not defer the live trade-in refresh");
            const auto repriced = snapshot();
            click("review");
            const auto stale = desktop.takeError().value_or("no diagnostic");
            require(stale.find("Gateway quote is no longer available") != stale.npos &&
                        desktop.messages().visible() && !desktop.buttons().get("submit") &&
                        snapshot() == repriced && diskSnapshot(home) == disk,
                    "Review accepted the deferred stale quote or changed the session");
            click("msgbox_close");
            click("model_0");
            require(button("model_0")->caption.find("8000") != std::string::npos,
                    "Explicit selection did not refresh the deferred quote");
            session.state()->gateway = installedGateway;
            click("model_0");
            const auto beforeCheckout = snapshot();
            click("review");
            const auto submit = button("submit");
            click("submit");
            const auto error = desktop.takeError().value_or("no diagnostic");
            if (error.find("rejected exchange preview") == error.npos)
                throw std::runtime_error("Unexpected exchange error: " + error);
            require(desktop.messages().visible() && desktop.buttons().contains(submit) &&
                        snapshot() == beforeCheckout && diskSnapshot(home) == disk,
                    "Rejected exchange committed state or lost the confirmation");
            click("msgbox_close");
            const auto competingOrder = queueWhileReviewing();
            click("submit");
            require(!desktop.messages().visible() && !desktop.buttons().contains(submit) &&
                        desktop.buttons().get("model_0") && snapshot() == competingOrder && diskSnapshot(home) == disk,
                    "Replacement checkout did not return to the catalogue with the pending order intact");
            const auto model = button("model_0");
            click("review");
            require(!desktop.messages().visible() && !desktop.buttons().get("submit") &&
                        desktop.buttons().contains(model) && snapshot() == competingOrder && diskSnapshot(home) == disk,
                    "Replacement Upgrade did not stay on the catalogue with the pending order intact");
            session.state()->worldSchedule = queueBeforeReview;
            replace("original.json");
            require(!desktop.buttons().get("model_0") && button("changegateway_title 0")->caption.find("ALPHA") != std::string::npos,
                    "Reload did not restore the base catalogue");
            click("changegateway_title 1");
            click("changegateway_buy");
            const auto reviewed = button("changegateway_buy");
            const auto pendingOrder = queueWhileReviewing();
            click("changegateway_buy");
            require(!desktop.messages().visible() && !desktop.buttons().contains(reviewed) &&
                        !desktop.buttons().get("changegateway_buy") && button("changegateway_close")->caption == "Cancel" &&
                        snapshot() == pendingOrder && diskSnapshot(home) == disk,
                    "Default checkout did not replace Proceed with the pending confirmation");
            click("changegateway_close");
            require(snapshot() == pendingOrder && button("changegateway_buy")->caption == "Upgrade",
                    "Cancelling the pending confirmation did not restore the catalogue");
            session.state()->worldSchedule = queueBeforeReview;
        }
        click("changegateway_title 1");
        if (dynamic) {
            advance(5000);
            require(button("changegateway_title 1")->caption == "Authored Gateway é  " &&
                        button("changegateway_title 2")->caption.find("/CPU") != std::string::npos &&
                        button("changegateway_text")->caption == "Authored gateway description." &&
                        button("changegateway_stats1")->caption == "Max CPUs : 3\nMax Memory : 40Gq" &&
                        colorCount({picture.x + 2, picture.y + 2, 195, 135}, {17, 64, 134}) == 195 * 135,
                    "Dynamic offer lost its name, description, capacity, cost ordering or source thumbnail");
        }
        const auto expectedBalance = dynamic ? 22250 : 21250;
        const auto oldGateway = session.state()->gateway;
        const auto orderBase = snapshot();
        click("changegateway_buy");
        const SDL_Rect proceedBounds{130, 380, 100, 15}, cancelBounds{300, 380, 100, 15};
        const SDL_Rect confirmationBounds{40, 130, 400, 250};
        require(button("changegateway_buy")->caption == "Proceed" &&
                    button("changegateway_close")->caption == "Cancel" &&
                    SDL_RectsEqual(&button("changegateway_buy")->bounds, &proceedBounds) &&
                    SDL_RectsEqual(&button("changegateway_close")->bounds, &cancelBounds) &&
                    SDL_RectsEqual(&button("changegateway_text")->bounds, &confirmationBounds) &&
                    !desktop.buttons().get("changegateway_title 0") && snapshot() == orderBase,
                "Upgrade did not open a separate, uncharged confirmation");
        if (reload) {
            advance(7999);
            const auto partial = button("changegateway_text")->caption;
            advance(1);
            const auto full = button("changegateway_text")->caption;
            require(full.starts_with(partial) && full.size() > partial.size() && full.ends_with("hardware and files."),
                    "Confirmation did not finish at eight seconds");
        }
        click("changegateway_close");
        require(button("changegateway_buy")->caption == "Upgrade" && snapshot() == orderBase,
                "Cancel changed the order or failed to return to the catalogue");
        if (reload) {
            click("changegateway_buy");
            repriceTradeIn();
            const auto repriced = snapshot();
            click("changegateway_buy");
            require(desktop.messages().visible() && button("changegateway_buy")->caption == "Upgrade" &&
                        snapshot() == repriced && !pendingGatewayExchange(*session.state()),
                    "Proceed accepted a changed trade-in quote or changed the world");
            click("msgbox_close");
            click("changegateway_buy");
            require(!desktop.messages().visible() && button("changegateway_buy")->caption == "Proceed",
                    "The refreshed quote could not be reviewed after a trade-in price change");
            advance(8000);
            require(button("changegateway_text")->caption.find("8,000 credits") != std::string::npos,
                    "Review retained the old trade-in price");
            click("changegateway_close");
            session.state()->gateway = oldGateway;
            advance(1);
        }
        click("changegateway_buy");
        const auto oldDate = session.state()->date;
        SessionRandom expectedRandom(session.state()->randomSeed);
        const auto deadline = oldDate + (1440 + expectedRandom.draw(0,59)) * 60;
        const auto initialMessages = session.state()->messages.size();
        const auto savedBeforePurchase = diskSnapshot(home);
        click("changegateway_buy");
        if (failedPurchase) {
            if (interruptedPurchase) {
                const auto error = desktop.takeError().value_or("no diagnostic");
                const auto message = test == "exchange-order-interrupted" ? "Gateway confirmation interrupted" :
                    "Legacy gateway confirmation interrupted";
                require(error.find(message) != error.npos,
                        "Interrupted confirmation did not reach the scripted error after mailing");
            }
            require(desktop.messages().visible() && snapshot() == orderBase && !pendingGatewayExchange(*session.state()) &&
                        diskSnapshot(home) == savedBeforePurchase,
                    "Failed confirmation published the order, debit, random draw or save");
            continue;
        }
        if (test == "exchange-custom") {
            require(desktop.messages().visible() && snapshot() == orderBase &&
                        !pendingGatewayExchange(*session.state()),
                    "Selected exchange denial fell back or changed the world");
            continue;
        }
        const auto pending = pendingGatewayExchange(*session.state());
        require(pending && session.state()->gateway == oldGateway && session.state()->account.balance == expectedBalance &&
                    session.state()->randomSeed == expectedRandom.state() &&
                    session.state()->messages.size() == initialMessages + 1 &&
                    session.state()->messages.back().subject.key.ends_with("ordered.subject"),
                "Proceed did not publish the quote, RNG, order and order mail together");
        const auto &confirmation = session.state()->messages.back();
        require(confirmation.sender == "Uplink Corporation" && confirmation.subject.behavior == "hacker-elite:gateway.exchange",
                "Gateway purchase lost its checked sender or notice producer");
        const auto destination = *pending;
        require(destination.snapshot.has_value(), "Purchase did not retain the selected model");
        const auto authoredPath = assets / "data/gateways/custom.extra.txt";
        std::string authoredBytes;
        const auto writeDefinition = [&](std::string_view bytes) {
            std::ofstream file(authoredPath, std::ios::binary);
            file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            file.close();
            require(bool(file), "Cannot rewrite gateway definition fixture");
        };
        if (dynamic) {
            require(destination.definition == "Authored Gateway \xe9  " && destination.maxCpus == 3 &&
                        destination.maxMemory == 40 && destination.maxSecurity == 2 && destination.value == 19000,
                    "Dynamic exchange did not retain its exact key and actual storage, CPU and security limits");
            const auto bytes = Detail::readFile(authoredPath, 4096);
            authoredBytes.assign(bytes.begin(), bytes.end());
        }
        const auto paid = snapshot();
        click("changegateway_buy");
        const SDL_Rect pendingCancelBounds{215, 380, 100, 15};
        require(!desktop.buttons().get("changegateway_buy") && button("changegateway_close")->caption == "Cancel" &&
                    SDL_RectsEqual(&button("changegateway_close")->bounds, &pendingCancelBounds) && snapshot() == paid,
                "Pending order altered the world or failed to show only the centered Cancel");
        advance(2000);
        require(button("changegateway_text")->caption.ends_with("gateway for you.") && snapshot() == paid,
                "Pending order did not reveal its notice without another charge");
        click("changegateway_close");
        session.save(*shared->sessions, *shared->content);
        const auto &queue = *session.state()->worldSchedule;
        const auto orderEvent = std::ranges::find_if(queue.events, isGatewayExchangeEvent);
        require(orderEvent != queue.events.end() && orderEvent->kind == WorldEventKind::Pack &&
                    isStatelessPackEvent(*orderEvent, "hacker-elite", "gateway-exchange"),
                "Purchased gateway was not scheduled as a pack event");
        const auto sequence = orderEvent->sequence;
        if (dynamic) {
            const auto stored = shared->sessions->load(profile, *shared->content);
            require(stored && stored->state.worldSchedule == queue, "Saved pack order changed on disk");

            auto maximum = stored->state;
            auto large = destination;
            large.snapshot->memory.assign(1024, GatewayPoint{32767, 32767});
            large.maxMemory = 8192;
            auto &largeQueue = *maximum.worldSchedule;
            std::erase_if(largeQueue.events, isGatewayExchangeEvent);
            queueGatewayExchange(largeQueue, deadline, large);
            const auto largeRecord = encodeSessionRecord(maximum, *shared->content);
            require(pendingGatewayExchange(decodeSessionRecord(largeRecord, profile, *shared->content)) == large,
                    "Maximum supported gateway memory snapshot did not round-trip");

            writeLegacyExchange(home, *stored);
            const auto selected = shared->sessions->load(profile, *shared->content);
            require(selected && selected->state.generation == stored->state.generation &&
                        selected->state.sameWorld(stored->state),
                    "Inspecting the typed gateway order changed the saved queue or world");

            auto replacement = authoredBytes;
            replacement.replace(replacement.find("19000"), 5, "29000");
            replacement.replace(replacement.find("cpu 1 2 3 4 5 6"), 15, "cpu 1 2 3 4 7 8");
            writeDefinition(replacement);
        }
        GameSession reopened;
        restore(reopened);
        auto &world = *reopened.state();
        require(pendingGatewayExchange(world) && *pendingGatewayExchange(world) == destination &&
                    world.gateway == oldGateway && world.messages.size() == initialMessages + 1,
                "Saved pending exchange did not survive login");
        if (authoredPurchase)
            require(world.messages.back().sender == "Uplink Corporation" &&
                        formatSessionText(*shared->content, "en", world.messages.back().subject) ==
                            "Your gateway purchase is confirmed",
                    "Restoring the paid order lost the selected confirmation");
        for (auto &event : world.worldSchedule->events) {
            if (isGatewayExchangeEvent(event)) {
                require(event.pack && event.pack->stateless && event.date == deadline && event.sequence == sequence,
                        "Reopening lost the pack event, purchased deadline or insertion sequence");
                continue;
            }
            event.date = deadline + 100;
            if (isLoanInterestEvent(event)) world.loanInterestNext = event.date;
        }
        std::ranges::sort(world.worldSchedule->events, [](const auto &a, const auto &b) {
            return std::tie(a.date,a.sequence) < std::tie(b.date,b.sequence);
        });
        const auto sweep = [&](std::uint32_t date) {
            world.date = date;
            world.worldNextUpdate = 0;
            auto change = reopened.prepareWorldUpdate();
            reopened.commitSecurity(change);
        };
        sweep(deadline);
        require(pendingGatewayExchange(world) && world.gateway == oldGateway, "Exchange became ready at equality");
        if (dynamic) {
            reopened.save(*shared->sessions, *shared->content);
            const auto checkpoint = shared->sessions->load(profile, *shared->content);
            require(checkpoint && checkpoint->state.sameWorld(world), "Missing gateway delivery checkpoint");
            writeLegacyExchange(home, *checkpoint);
        }
        if (retryDelivery) {
            world.date = deadline + 1;
            world.worldNextUpdate = 0;
            const auto beforeDelivery = encodeSessionRecord(world, *shared->content);
            const auto saved = diskSnapshot(home);
            bool refused = false;
            try {
                auto change = reopened.prepareWorldUpdate();
                reopened.commitSecurity(change);
            } catch (const std::runtime_error &error) {
                if (std::string_view(error.what()) != "Scheduled world event evaluation failed") throw;
                refused = true;
            }
            require(refused && encodeSessionRecord(world, *shared->content) == beforeDelivery &&
                        diskSnapshot(home) == saved,
                    "Rejected delivery changed the paid queue, live gateway or saved profile");
        }
        if (dynamic) {
            runDeliveryScenario(root, base, home, *shared, profile);
            const auto saved = diskSnapshot(home);
            auto opened = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr,
                                         shared->resources->reader());
            GameSession replay;
            replay.publish(opened, *shared->content);
            auto &full = *replay.state();
            auto filler = full.messages.back();
            while (full.messages.size() < 256) {
                filler.id = full.mail->nextMessageId++;
                full.messages.push_back(filler);
            }
            full.date = deadline + 1;
            full.worldNextUpdate = 0;
            const auto before = encodeSessionRecord(full, *shared->content);
            bool rejected = false;
            try {
                (void)replay.prepareWorldUpdate();
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            require(rejected && encodeSessionRecord(full, *shared->content) == before && diskSnapshot(home) == saved,
                    "A full inbox changed the queued exchange or its saved profile");
            auto deletion = prepareSessionCommand(replay,
                DeleteInboxMessage{replay.revision(), full.messages.size() - 1, full.messages.back().id});
            deletion.commit(replay);
            auto retry = replay.prepareWorldUpdate();
            replay.commitSecurity(retry);
            require(full.messages.size() == 256 && !pendingGatewayExchange(full) &&
                        full.gateway.readyExchange == destination &&
                        full.messages.back().subject.behavior == "hacker-elite:events.gateway-exchange",
                    "Ready retry did not commit the exchange and one notice");
        }
        sweep(deadline + (retryDelivery ? 2 : 1));
        require(!pendingGatewayExchange(world) && world.gateway.readyExchange == destination &&
                    world.gateway.definition == oldGateway.definition && world.messages.size() == initialMessages + 2 &&
                    world.messages.back().subject.key.ends_with("ready.subject") &&
                    world.messages.back().subject.behavior == "hacker-elite:events.gateway-exchange",
                "Due order did not publish Ready mail while preserving the current gateway");
        if (dynamic) {
            const auto saved = diskSnapshot(home);
            for (const std::string_view handler : {"exchange-handler-legacy", "exchange-handler-observe",
                                                  "exchange-handler-mismatch", "exchange-handler-error",
                                                  "exchange-handler-authored", "exchange-handler-foreign",
                                                  "exchange-handler-recur", "exchange-handler-incomplete",
                                                  "exchange-handler-missing-ready-notice"}) {
                const auto selected = ContentSet::load({base, root / handler}, &shared->data);
                auto opened = prepareSession(*shared->sessions, selected, profile, {}, {}, nullptr, shared->resources->reader());
                GameSession replay;
                replay.publish(opened, selected);
                auto &candidate = *replay.state();
                candidate.date = deadline + 1;
                candidate.worldNextUpdate = 0;
                const bool authored = handler == "exchange-handler-authored";
                if (authored || handler == "exchange-handler-legacy" || handler == "exchange-handler-observe") {
                    auto pending = replay.prepareWorldUpdate();
                    replay.commitSecurity(pending);
                    require(candidate.messages.size() == world.messages.size(),
                            "Replacement handler changed the number of notices");
                    auto &ready = candidate.messages.back();
                    const auto &defaultNotice = world.messages.back();
                    const auto subject = authored ? "Your gateway is ready to exchange" :
                        formatSessionText(*shared->content, "en", defaultNotice.subject);
                    require(formatSessionText(selected, "en", ready.subject) == subject &&
                                formatSessionText(selected, "en", ready.body) ==
                                    formatSessionText(*shared->content, "en", defaultNotice.body) &&
                                formatSessionText(selected, "en", ready.from) ==
                                    formatSessionText(*shared->content, "en", defaultNotice.from),
                            "Replacement handler used the wrong Ready notice");
                    ready.from = defaultNotice.from;
                    ready.subject = defaultNotice.subject;
                    ready.body = defaultNotice.body;
                    require(candidate.sameWorld(world), "Replacement handler changed the captured gateway exchange");
                } else {
                    const auto before = encodeSessionRecord(candidate, selected);
                    bool rejected = false;
                    try {
                        (void)replay.prepareWorldUpdate();
                    } catch (const std::runtime_error &error) {
                        rejected = true;
                        if (handler == "exchange-handler-missing-ready-notice")
                            require(dynamic_cast<const ScriptError *>(&error) == nullptr,
                                    "The incomplete Ready handler must return before its missing notice is rejected");
                    }
                    require(rejected && encodeSessionRecord(candidate, selected) == before,
                            "Invalid Ready handler changed a paid order or its active gateway");
                }
                require(diskSnapshot(home) == saved, "Replacement gateway handler wrote the checkpoint");
            }
        }
        reopened.save(*shared->sessions, *shared->content);
        if (dynamic) {
            std::filesystem::remove(authoredPath);
            const auto saved = diskSnapshot(home);
            const auto broken = ContentSet::load({base, root / "exchange-install-error"}, &shared->data);
            bool rejected = false;
            try {
                (void)prepareSession(*shared->sessions, broken, profile, {}, {}, nullptr, shared->resources->reader());
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            require(rejected && diskSnapshot(home) == saved, "Failed installation discarded the saved Ready exchange");
        }
        GameSession installed;
        auto upgrade = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr,
                                      shared->resources->reader());
        require(upgrade.gatewayExchanged(), "Restore did not identify the completed gateway exchange");
        Desktop complete(*renderer, *shared, installed, *upgrade.state(), now, Desktop::Entry::GatewayExchanged);
        installed.publish(upgrade, *shared->content);
        complete.start(now);
        require(complete.buttons().get("messagescreen_subtitle") &&
                    complete.buttons().get("messagescreen_subtitle")->caption == "Upgrade complete",
                "Exchange restore did not present the completion screen");
        require(installed.state()->gateway.definition == destination.definition &&
                    !installed.state()->gateway.readyExchange &&
                    installed.state()->gateway.files == oldGateway.files &&
                    installed.state()->gateway.cpus == oldGateway.cpus &&
                    installed.state()->gateway.definitionValue == destination.value &&
                    installed.state()->gateway.snapshot == destination.snapshot &&
                    installed.state()->account.balance == expectedBalance,
                "Restoring a ready order did not install its paid gateway and preserve fitting hardware");
        if (dynamic) {
            installed.save(*shared->sessions, *shared->content);
            GameSession fresh;
            restore(fresh);
            require(fresh.state()->gateway.definition == destination.definition &&
                        fresh.state()->gateway.definitionValue == destination.value,
                    "Fresh restore lost the installed dynamic gateway");
            GatewayDefinitions definitions;
            definitions.load(shared->resources->reader());
            const auto *definition = fresh.state()->gateway.resolveDefinition(definitions);
            require(!definitions.find(destination.definition) && definition &&
                        fresh.state()->gateway.snapshot == destination.snapshot &&
                        definition->artworkStem == "custom" && definition->bandwidth == 12,
                    "Installed gateway did not resolve retained capacities and artwork after removing its definition");
            GatewayCatalogue missing(*shared->content, definitions);
            require(!missing.find(destination.definition) &&
                        missing.quote(0, destination.definition, definition) == 750,
                    "Trade-in of an orphaned model did not use its retained cost without adding an offer");
            auto replacement = authoredBytes;
            replacement.replace(replacement.find("19000"), 5, "29000");
            replacement.replace(replacement.find("cpu 1 2 3 4 5 6"), 15, "cpu 1 2 3 4 7 8");
            writeDefinition(replacement);
            definitions.load(shared->resources->reader());
            GatewayCatalogue changed(*shared->content, definitions);
            const auto index = changed.find(destination.definition);
            require(index && changed.definition(*index).cost == 29000 &&
                        changed.quote(0, destination.definition, definition) == 750 &&
                        changed.quote(0, destination.definition) == -6750,
                    "Purchased trade-in and legacy trade-in did not resolve the retained and mounted models respectively");
            const auto customContent = ContentSet::load({base, root / "dynamic-custom"}, &shared->data);
            GatewayCatalogue customTradeIn(customContent, definitions);
            require(customTradeIn.offers().size() == 1 && customTradeIn.offers().front().definitionIndex == *index &&
                        customTradeIn.quote(0, destination.definition, definition) == 12 &&
                        customTradeIn.quote(0, destination.definition) == 17,
                    "Selected catalogue failed to isolate the purchased quote source from mounted offers");
            writeDefinition(authoredBytes);
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
            {
                LocalFormPane hardware(*renderer, *shared, *shared->content, buttons, messages,
                    LocalFormPane::Hardware{fresh.state()->gateway, *definition}, [] { return true; }, now, "hacker-elite:hardware-pane");
                require(bool(buttons.get("hw_showgateway")), "Restored legacy name did not resolve in Hardware");
            }
            LocalFormPane layout(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Hardware{fresh.state()->gateway, *definition, LocalFormPane::Display::Layout},
                [] { return true; }, now, "hacker-elite:gateway-layout");
            layout.draw();
            const auto picture = buttons.get("gateway_picture");
            const auto cpu = buttons.get("gateway_cpu 2");
            require(picture && picture->bounds.w == 200 && picture->bounds.h == 140 &&
                        cpu && cpu->bounds.x == picture->bounds.x + 5 && cpu->bounds.y == picture->bounds.y + 6,
                    "Installed gateway layout lost its source dimensions or CPU slot placement");
        }
        auto downgrade = *installed.state();
        downgrade.gateway.readyExchange = GatewayExchange{oldGateway.definition, 1, 16, 0, 15000};
        downgrade.gateway.cpus = {100, 20, 80};
        downgrade.gateway.security = {"first", "second", "third"};
        downgrade.gateway.selfDestructed = true;
        downgrade.gateway.proximity = 2;
        downgrade.gateway.files = FileBank(32);
        downgrade.gateway.memory = 32;
        const auto kept = downgrade.gateway.files.insert({"Kept", 1, 2, 0, 0, 1.0f, 0}, 2);
        const auto lost = downgrade.gateway.files.insert({"Crosses boundary", 1, 2, 0, 0, 1.0f, 0}, 15);
        require(kept && lost, "Cannot seed downgrade files");
        constexpr std::string_view defaultItems = "CPU (20 GHz)\nCPU (80 GHz)\n16 Gq of memory\nfirst\nthird\nsecond";
        const auto checkDowngrade = [&](const SessionState &result, std::string_view expectedItems) {
            require(result.gateway.cpus == std::vector<std::uint32_t>{100} && result.gateway.security.empty() &&
                        !result.gateway.selfDestructed && result.gateway.proximity == 0 &&
                        result.gateway.memory == 16 && !result.gateway.readyExchange &&
                        result.gateway.files.find(*kept) && !result.gateway.files.find(*lost) &&
                        result.messages.back().subject.key.ends_with("removed.subject") &&
                        std::get<std::string>(result.messages.back().body.arguments.at("items")) == expectedItems,
                    "Downgrade did not preserve fitting hardware or report the expected removals");
        };
        if (dynamic) {
            downgrade.gateway.snapshot.reset();
            shared->sessions->save(downgrade, *shared->content);
            const auto ready = diskSnapshot(home);
            const auto stock = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr,
                                              shared->resources->reader());
            require(stock.gatewayExchanged() && stock.state()->messages.size() == downgrade.messages.size() + 1,
                    "Stock restore did not stage its removal notice");
            checkDowngrade(*stock.state(), defaultItems);

            const auto bytes = Detail::readFile(root / "gateway_exchange_delivery.lua", maxScriptSourceBytes);
            std::optional<SessionState> restoredInstall;
            using enum ScriptKind;
            ScriptProgram installState(std::string(bytes.begin(), bytes.end()), "gateway_exchange_delivery.lua", {
                {"restore_install", {String}, Boolean, [&](auto args) -> ScriptValue {
                    const auto &provider = std::get<std::string>(args[0]);
                    const auto selection = ContentSet::load({base, root / provider}, &shared->data);
                    restoredInstall.reset();
                    try {
                        auto restored = prepareSession(*shared->sessions, selection, profile, {}, {}, nullptr,
                                                       shared->resources->reader());
                        restoredInstall.emplace(*restored.state());
                    } catch (const std::runtime_error &error) {
                        const std::string_view message(error.what());
                        if (message.find("Gateway proximity must fit signed int32") == message.npos &&
                            message.find("Unavailable gateway removal notice provider") == message.npos) throw;
                    }
                    return restoredInstall.has_value();
                }},
                {"proximity", {}, Integer, [&](auto) {
                    return std::int64_t(restoredInstall.value().gateway.proximity.value());
                }},
                {"same_installation", {}, Boolean, [&](auto) {
                    auto comparable = restoredInstall.value();
                    comparable.gateway.proximity = stock.state()->gateway.proximity;
                    return comparable.sameWorld(*stock.state());
                }},
                {"same_hardware_and_rng", {}, Boolean, [&](auto) {
                    const auto &state = restoredInstall.value();
                    return state.gateway == stock.state()->gateway && state.randomSeed == stock.state()->randomSeed;
                }},
                {"removal_producer", {}, String, [&](auto) {
                    return restoredInstall.value().messages.back().body.behavior;
                }},
                {"removal_items", {}, String, [&](auto) {
                    const auto &body = restoredInstall.value().messages.back().body;
                    return std::get<std::string>(body.arguments.at("items"));
                }},
                {"install_save_unchanged", {}, Boolean, [&](auto) { return diskSnapshot(home) == ready; }},
            });
            installState.invoke("install_proximity");
            installState.invoke("install_removal_rule");

            const auto noticeError = ContentSet::load({base, root / "exchange-install-notice-error"}, &shared->data);
            bool noticeRejected = false;
            try {
                (void)prepareSession(*shared->sessions, noticeError, profile, {}, {}, nullptr,
                                     shared->resources->reader());
            } catch (const std::runtime_error &error) {
                noticeRejected = std::string_view(error.what()).find("Removal notice interrupted") != std::string_view::npos;
            }
            require(noticeRejected && diskSnapshot(home) == ready,
                    "Install failure after mailing changed the saved gateway and Ready order");

            const auto legacy = ContentSet::load({base, root / "exchange-install-notice-legacy"}, &shared->data);
            const auto legacyRestore = prepareSession(*shared->sessions, legacy, profile, {}, {}, nullptr,
                                                      shared->resources->reader());
            require(legacyRestore.gatewayExchanged() && legacyRestore.state()->messages == stock.state()->messages,
                    "Legacy install did not send the default removal notice");

            const auto fitOnly = ContentSet::load({base, root / "exchange-retry"}, &shared->data);
            const auto fitOnlyRestore = prepareSession(*shared->sessions, fitOnly, profile, {}, {}, nullptr,
                                                       shared->resources->reader());
            require(fitOnlyRestore.gatewayExchanged() && fitOnlyRestore.state()->gateway == stock.state()->gateway &&
                        fitOnlyRestore.state()->messages == stock.state()->messages && diskSnapshot(home) == ready,
                    "Legacy fit-only install did not publish the captured hardware and notice");
            for (const auto &[name, diagnostic] : {
                    std::pair{"exchange-legacy-install-incomplete", "Gateway legacy install flow omitted required steps"},
                    std::pair{"exchange-legacy-install-late-error", "Legacy install interrupted"},
                }) {
                const auto rejected = ContentSet::load({base, root / name}, &shared->data);
                bool failed = false;
                try {
                    (void)prepareSession(*shared->sessions, rejected, profile, {}, {}, nullptr, shared->resources->reader());
                } catch (const std::runtime_error &error) {
                    failed = std::string_view(error.what()).find(diagnostic) != std::string_view::npos;
                }
                require(failed && diskSnapshot(home) == ready, "A failed legacy completion changed the saved Ready exchange");
            }

            const auto silentInstall = ContentSet::load({base, root / "exchange-install-notice-silent"}, &shared->data);
            const auto silentInstallRestore = prepareSession(*shared->sessions, silentInstall, profile, {}, {}, nullptr,
                                                             shared->resources->reader());
            require(silentInstallRestore.gatewayExchanged() && silentInstallRestore.state()->gateway == stock.state()->gateway &&
                        silentInstallRestore.state()->messages == downgrade.messages && diskSnapshot(home) == ready,
                    "Install rule could not omit the prepared notice");

            const auto incomplete = ContentSet::load({base, root / "exchange-install-incomplete"}, &shared->data);
            bool incompleteRejected = false;
            try {
                (void)prepareSession(*shared->sessions, incomplete, profile, {}, {}, nullptr,
                                     shared->resources->reader());
            } catch (const std::runtime_error &error) {
                incompleteRejected = std::string_view(error.what()).find("Gateway install returned without completing the exchange") !=
                                     std::string_view::npos;
            }
            require(incompleteRejected && diskSnapshot(home) == ready, "Incomplete install changed the saved Ready exchange");

            const auto invalid = ContentSet::load({base, root / "exchange-removals-invalid"}, &shared->data);
            bool rejected = false;
            try {
                (void)prepareSession(*shared->sessions, invalid, profile, {}, {}, nullptr, shared->resources->reader());
            } catch (const std::runtime_error &error) {
                rejected = std::string_view(error.what()).find("Gateway exchange device ordinal is out of range") !=
                           std::string_view::npos;
            }
            require(rejected && diskSnapshot(home) == ready, "Invalid removal notice changed the saved Ready exchange");

            const auto foreign = ContentSet::load({base, root / "exchange-removals-foreign"}, &shared->data);
            bool refusedCatalog = false;
            try {
                (void)prepareSession(*shared->sessions, foreign, profile, {}, {}, nullptr, shared->resources->reader());
            } catch (const std::runtime_error &) {
                refusedCatalog = true;
            }
            require(refusedCatalog && diskSnapshot(home) == ready, "Invalid catalog recipe changed the saved Ready exchange");

            const auto authored = ContentSet::load({base, root / "exchange-removals-authored"}, &shared->data);
            const auto authoredRestore = prepareSession(*shared->sessions, authored, profile, {}, {}, nullptr,
                                                        shared->resources->reader());
            const auto &authoredState = *authoredRestore.state();
            const auto &authoredNotice = authoredState.messages.back();
            require(authoredRestore.gatewayExchanged() && authoredState.messages.size() == downgrade.messages.size() + 1 &&
                        authoredNotice.sender == "Uplink Corporation" &&
                        authoredNotice.subject.behavior == "hacker-elite:gateway.exchange-removals" &&
                        formatSessionText(authored, "en", authoredNotice.subject) == "Hardware removed from your previous gateway" &&
                        decodeSessionRecord(encodeSessionRecord(authoredState, authored), profile, authored).messages.back() == authoredNotice,
                    "Selected removal recipe lost its producer, sender or saved text");
            checkDowngrade(authoredState, "CPU (20 GHz)");

            const auto silent = ContentSet::load({base, root / "exchange-removals-silent"}, &shared->data);
            const auto silentRestore = prepareSession(*shared->sessions, silent, profile, {}, {}, nullptr,
                                                      shared->resources->reader());
            require(silentRestore.gatewayExchanged() && silentRestore.state()->gateway == authoredState.gateway &&
                        silentRestore.state()->messages == downgrade.messages && diskSnapshot(home) == ready,
                    "A silent removal provider changed anything beyond the exchange");

            const auto emptyLegacy = ContentSet::load({base, root / "exchange-removals-empty"}, &shared->data);
            const auto silentLegacy = ContentSet::load(
                {base, root / "exchange-removals-reverse", root / "removal-admission-silent"}, &shared->data);
            for (const auto *content : {&emptyLegacy, &silentLegacy}) {
                const auto restored = prepareSession(*shared->sessions, *content, profile, {}, {}, nullptr,
                                                     shared->resources->reader());
                require(restored.gatewayExchanged() && restored.state()->gateway == authoredState.gateway &&
                            restored.state()->messages == downgrade.messages && diskSnapshot(home) == ready,
                        "A declined legacy removal notice changed the transfer or published mail");
            }
            const auto failedAdmission = ContentSet::load(
                {base, root / "exchange-removals-reverse", root / "removal-admission-error"}, &shared->data);
            bool rejectedAdmission = false;
            try {
                (void)prepareSession(*shared->sessions, failedAdmission, profile, {}, {}, nullptr,
                                     shared->resources->reader());
            } catch (const std::runtime_error &error) {
                rejectedAdmission = std::string_view(error.what()).find("Removal admission failed") != std::string_view::npos;
            }
            require(rejectedAdmission && diskSnapshot(home) == ready, "Failed removal admission changed the saved Ready transfer");

            const auto selected = ContentSet::load({base, root / "exchange-removals-reverse"}, &shared->data);
            auto prepared = prepareSession(*shared->sessions, selected, profile, {}, {}, nullptr, shared->resources->reader());
            require(prepared.gatewayExchanged() && prepared.state()->messages.size() == downgrade.messages.size() + 1 &&
                        diskSnapshot(home) == ready,
                    "Selected removal notice was not staged on restore");
            checkDowngrade(*prepared.state(), "second / third / first / 16 Gq of memory / CPU (80 GHz) / CPU (20 GHz)");
            GameSession customExchange;
            customExchange.publish(prepared, selected);
            const auto &notice = customExchange.state()->messages.back();
            customExchange.save(*shared->sessions, selected);
            const auto saved = shared->sessions->load(profile, selected);
            require(saved && !saved->state.gateway.readyExchange && saved->state.messages.back() == notice,
                    "Completed exchange notice did not survive save and reload");

            const auto installedFiles = diskSnapshot(home);
            const auto invalidRestore = ContentSet::load({base, root / "gateway-restore-invalid"}, &shared->data);
            bool invalidChoice = false;
            try {
                (void)prepareSession(*shared->sessions, invalidRestore, profile, {}, {}, nullptr,
                                     shared->resources->reader());
            } catch (const std::runtime_error &error) {
                invalidChoice = std::string_view(error.what()).find("Gateway restore selected an unavailable transition")
                                != std::string_view::npos;
            }
            require(invalidChoice && diskSnapshot(home) == installedFiles,
                    "An unavailable restore action changed the installed save");

            auto recoverable = saved->state;
            recoverable.gateway = downgrade.gateway;
            shared->sessions->save(recoverable, *shared->content);
            const auto beforeRecovery = diskSnapshot(home);
            const auto recovery = ContentSet::load({base, root / "gateway-restore-recover"}, &shared->data);
            auto recovered = prepareSession(*shared->sessions, recovery, profile, {}, {}, nullptr,
                                            shared->resources->reader());
            auto expectedGateway = downgrade.gateway;
            expectedGateway.selfDestructed = false;
            require(recovered.gatewayRecovered() && !recovered.gatewayExchanged() &&
                        recovered.state()->gateway == expectedGateway && diskSnapshot(home) == beforeRecovery,
                    "Selected recovery lost the ready order or changed the save during preparation");
            GameSession recoveredSession;
            recoveredSession.publish(recovered, recovery);
            recoveredSession.save(*shared->sessions, recovery);
            const auto resumed = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, nullptr,
                                                shared->resources->reader());
            require(resumed.gatewayExchanged() && !resumed.gatewayRecovered(),
                    "Deferred exchange was not selected on the next opening");
            checkDowngrade(*resumed.state(), defaultItems);
        } else {
            installGatewayExchange(*shared->content, downgrade, {});
            checkDowngrade(downgrade, defaultItems);
        }
    }
    std::cout
        << "Gateway catalogue route, selected data, reveals, rendering, localization, rollback and lifetime passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 6 && argc != 8)
            throw std::invalid_argument("Expected root ICU base font examples [variant retail]");
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 8 ? argv[6] : "macos", argc == 8 ? argv[7] : "");
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
