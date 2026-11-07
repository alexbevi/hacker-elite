// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files result;
    for (const auto &e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file())
            result[e.path().lexically_relative(root)] = {Detail::readFile(e.path(), 4 * 1024 * 1024),
                                                         e.last_write_time()};
    return result;
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Gateway layout", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",       "--login",  "macos",      utf8(root),
                                      utf8(icu),    utf8(base), "--profiles", utf8(root / "active"),
                                      "--fallback", utf8(font)};
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("layout-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Layout" + std::to_string(++serial), "layout-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create layout checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
            return createSession(*shared.content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.speed = 1;
        model.route = {"127.0.0.1"};
        model.connected = false;
        model.links = {model.account.bank, "234.773.0.666"};
        model.validate(*shared.content);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing layout control: " + std::string(id));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        desktop.event(e, now);
    };
    const auto open = [&](Desktop &desktop) {
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_hardware", 1001);
    };
    const auto capture = [&] {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                      SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        return capture();
    };
    const auto color = [&](SDL_Surface *p, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(p, x, y, &r, &g, &b, &a));
        return std::array{r, g, b};
    };
    const auto openLayout = [&](Desktop &desktop) {
        open(desktop);
        click(desktop, "hw_showgateway", 1002);
    };
    const auto move = [&](Desktop &desktop, const std::shared_ptr<Button> &b, PointerAction action, std::uint32_t now) {
        SDL_Event e{};
        e.type = action == PointerAction::Move   ? SDL_EVENT_MOUSE_MOTION
                 : action == PointerAction::Down ? SDL_EVENT_MOUSE_BUTTON_DOWN
                                                 : SDL_EVENT_MOUSE_BUTTON_UP;
        if (action == PointerAction::Move) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.motion.x,
                                                &e.motion.y));
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                                &e.button.y));
        }
        desktop.event(e, now);
    };
    const auto pixel = [&](SDL_Surface *p, int x, int y) { return color(p, x * p->w / 1024, y * p->h / 768); };
    const auto geometry = gatewayLayoutBounds(1024, 768), odd = gatewayLayoutBounds(1030, 770);
    require(geometry.x == 20 && geometry.y == 50 && geometry.w == 960 && geometry.h == 560 && odd.w == 965 &&
                odd.h == 561,
            "Gateway scaling did not truncate stored float products");
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.cpus = {10, 20};
        model.gateway.memory = 25;
        model.gateway.modem = 50;
        model.gateway.security = {"Guard"};
        model.validate(*shared->content);
        const auto encoded = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto remote = desktop.buttons().get("linksscreen_link 0"), header = desktop.buttons().get("hud_date");
        click(desktop, "hw_showgateway", 1002);
        const auto picture = desktop.buttons().get("gateway_picture"), filled = desktop.buttons().get("gateway_cpu 0"),
                   empty = desktop.buttons().get("gateway_cpu 2");
        require(picture && picture->bounds.x == 400 && picture->bounds.y == 230 && picture->bounds.w == 201 &&
                    picture->bounds.h == 201,
                "Diagram order or separate-half centering changed");
        require(!desktop.buttons().get("hw_title") && !desktop.buttons().get("worldmap_smallmap") &&
                    desktop.buttons().contains(remote) && desktop.buttons().contains(header),
                "Layout entry retired siblings or retained local/map controls");
        require(filled && filled->bounds.x == 405 && filled->bounds.y == 235 && filled->bounds.w == 32 &&
                    filled->tooltip == "CPU ( 10 Ghz )" && empty->tooltip == "Empty CPU slot" &&
                    desktop.buttons().get("gateway_memory 2")->tooltip == "Memory (8 Gqs)" &&
                    desktop.buttons().get("gateway_memory 3")->tooltip == "Empty memory slot" &&
                    desktop.buttons().get("gateway_security 0")->tooltip == "Guard" &&
                    desktop.buttons().get("gateway_security 1")->tooltip == "Empty security slot" &&
                    desktop.buttons().get("gateway_modem")->tooltip == "Modem (7Gqs)" &&
                    desktop.buttons().get("gateway_power")->tooltip == "Power Supply Unit",
                "Slot sizes, occupancy, labels or modem cap changed");
        auto first = frame(desktop);
        require(pixel(first.get(), 410, 240) == std::array<Uint8, 3>{200, 10, 20} &&
                    pixel(first.get(), 490, 240) == std::array<Uint8, 3>{10, 20, 30},
                "Occupied/empty images changed");
        const auto background = shared->assets->theme.color("Background").rgb();
        require(pixel(first.get(), 1000, 40) == std::array{background.r, background.g, background.b},
                "Hidden map still drew outside the overview");
        move(desktop, filled, PointerAction::Move, 1003);
        move(desktop, filled, PointerAction::Down, 1004);
        auto pressed = frame(desktop);
        require(pixel(pressed.get(), 405, 235) == std::array<Uint8, 3>{255, 255, 255} &&
                    desktop.buttons().state(filled) == ButtonState::Pressed,
                "Populated slot lost its white press border");
        move(desktop, filled, PointerAction::Up, 1005);
        move(desktop, empty, PointerAction::Move, 1006);
        move(desktop, empty, PointerAction::Down, 1007);
        auto blank = frame(desktop);
        require(pixel(blank.get(), empty->bounds.x, empty->bounds.y) == std::array<Uint8, 3>{10, 20, 30} &&
                    desktop.buttons().state(empty) == ButtonState::Pressed,
                "Empty slot drew a border or lost pointer feedback");
        move(desktop, empty, PointerAction::Up, 1008);
        require(desktop.takeSoundCommands().size() == 1 && encodeSessionRecord(model, *shared->content) == encoded &&
                    snapshot(root / "active") == files,
                "Slot release mutated state or published actions");
        click(desktop, "linksscreen_link 0", 1009);
        require(desktop.buttons().get("gateway_picture") == picture && !desktop.buttons().get("worldmap_smallmap") &&
                    !desktop.messages().visible(),
                "Covered remote input leaked through the overview");
        click(desktop, "gateway_close", 1010);
        const auto cues = desktop.takeSoundCommands();
        require(!desktop.buttons().get("gateway_picture") && desktop.buttons().get("worldmap_smallmap") &&
                    desktop.buttons().contains(remote) && cues.size() == 1 &&
                    std::holds_alternative<PlaySound>(cues[0]) && std::get<PlaySound>(cues[0]).gain == .25f,
                "Layout close lost compact map, siblings or its close cue");
        require(encodeSessionRecord(model, *shared->content) == encoded && snapshot(root / "active") == files,
                "Overview changed persistence");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "worldmap_smallmap", 1002);
        click(desktop, "hud_hardware", 1003);
        click(desktop, "hw_showgateway", 1004);
        const auto layout = desktop.buttons().get("gateway_background");
        require(layout && !desktop.buttons().get("worldmap_largemap") && !desktop.buttons().get("worldmap_smallmap"),
                "Layout did not hide the expanded map");
        desktop.takeSoundCommands();
        click(desktop, "hud_hardware", 1005);
        const auto hardware = desktop.buttons().get("hw_title");
        click(desktop, "hw_showgateway", 1006);
        require(hardware && desktop.buttons().get("hw_title") == hardware &&
                    desktop.buttons().get("gateway_background") == layout && desktop.takeSoundCommands().empty(),
                "Repeated View Gateway rebuilt the layout, retired its local "
                "sibling or played sound");
        click(desktop, "gateway_close", 1007);
        require(desktop.buttons().get("hw_title") == hardware && desktop.buttons().get("worldmap_smallmap") &&
                    !desktop.buttons().get("worldmap_largemap"),
                "Layout close did not preserve a newer local pane or restore "
                "compact mode");
    }
    for (const auto name :
         {"bad-title", "bad-tooltip", "open-after", "nav-feature"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto old = desktop.buttons().get("hw_title"), map = desktop.buttons().get("worldmap_smallmap");
        const auto encoded = encodeSessionRecord(model, *shared->content);
        click(desktop, "hw_showgateway", 1002);
        require(desktop.buttons().get("hw_title") == old && desktop.buttons().get("worldmap_smallmap") == map &&
                    !desktop.buttons().get("gateway_background") && desktop.messages().visible() &&
                    desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Bad layout start published controls, audio or retired owners");
        desktop.update(10000);
        require(!desktop.takeError() && encodeSessionRecord(model, *shared->content) == encoded,
                "Bad layout start retried or mutated state");
    }
    for (const auto name : {"close-after", "remote", "translation", "map-resume", "ownership", "pseudo"}) {
        const auto variant = std::string_view(name);
        const bool plain = variant == "map-resume" || variant == "ownership" || variant == "pseudo";
        auto shared = sharedData(plain ? "" : name, variant == "pseudo" ? "en-xa" : "en");
        if (variant == "translation")
            fs::remove_all(root / "layout-translation");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        if (std::string_view(name) == "map-resume") {
            model.hosts[0].location = {100, 100};
            model.hosts[1].location = {200, 100};
            model.route.push_back(model.hosts[1].address);
            model.connected = true;
        }
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        const auto retainedMap = desktop.buttons().get("worldmap_smallmap");
        openLayout(desktop);
        const auto overlay = desktop.buttons().get("gateway_background");
        require(bool(overlay), "Layout did not open");
        desktop.takeSoundCommands();
        if (name == std::string_view("map-resume")) {
            desktop.update(2000);
            desktop.update(5000);
            require(!desktop.takeError(), "Hidden map advanced");
            click(desktop, "gateway_close", 5001);
            auto retained = frame(desktop);
            require(pixel(retained.get(), 782, 52) == std::array<Uint8, 3>{255, 255, 255} &&
                        pixel(retained.get(), 783, 52) != std::array<Uint8, 3>{255, 255, 255},
                    "Hidden map changed its retained stipple phase");
            desktop.update(5002);
            require(!desktop.takeError() && desktop.buttons().get("worldmap_smallmap") == retainedMap,
                    "Layout close did not restore the retained C++ map");
            auto resumed = frame(desktop);
            require(pixel(resumed.get(), 783, 52) == std::array<Uint8, 3>{255, 255, 255} &&
                        pixel(resumed.get(), 782, 52) != std::array<Uint8, 3>{255, 255, 255},
                    "C++ map did not resume one phase after layout close");
        } else if (name == std::string_view("remote")) {
            click(desktop, "hud_status", 1003);
            desktop.update(1003);
            require(desktop.buttons().get("dialogscreen_maintitle") &&
                        desktop.buttons().get("gateway_background") == overlay &&
                        !desktop.buttons().get("worldmap_smallmap"),
                    "Remote replacement changed hidden-map/overlay ownership");
            frame(desktop);
            click(desktop, "gateway_close", 1004);
            require(desktop.buttons().get("dialogscreen_maintitle") && desktop.buttons().get("worldmap_smallmap"),
                    "Overlay close retired the new remote");
        } else if (variant == "translation" || variant == "pseudo") {
            auto plain = ContentSet::load({base}, &shared->data);
            require(plain.sha256() == shared->content->sha256(), "Layout translation changed gameplay identity");
            require(desktop.buttons().get("gateway_title")->caption ==
                        shared->content->catalogs().lookup(shared->locale, "org.hackerelite.base:gateway.layout.title").message.text,
                    "Translated layout title missing");
            if (variant == "translation")
                require(desktop.buttons().get("gateway_cpu 0")->tooltip == "Processeur (60)" &&
                            desktop.buttons().get("gateway_cpu 1")->tooltip == "Empty CPU slot",
                        "Translated tooltips changed occupancy or lost numeric formatting");
            frame(desktop);
            click(desktop, "gateway_close", 1003);
            require(!desktop.buttons().get("gateway_background") && desktop.buttons().get("worldmap_smallmap") &&
                        !desktop.takeError(), "Translated close changed navigation");
        } else {
            std::shared_ptr<Button> foreign;
            if (variant == "ownership") {
                desktop.buttons().remove("gateway_cpu 0");
                foreign = desktop.buttons().add("gateway_cpu 0", {1, 1, 1, 1});
            }
            click(desktop, "gateway_close", 1003);
            require(desktop.buttons().get("gateway_background") == overlay &&
                        !desktop.buttons().get("worldmap_smallmap") && desktop.takeSoundCommands().empty(),
                    "Failed/silent close restored the map or published sound");
            require(desktop.messages().visible() && desktop.takeError(), "Bad close did not report failure");
            desktop.messages().close();
            click(desktop, "gateway_close", 1004);
            require(!desktop.takeError() && !desktop.messages().visible() &&
                        desktop.buttons().get("gateway_background") == overlay && desktop.takeSoundCommands().empty(),
                    "Failed close retried or published effects");
            if (foreign)
                require(desktop.buttons().get("gateway_cpu 0") == foreign, "Failure removed a foreign control");
        }
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        GatewayDefinitions definitions;
        definitions.load(*shared->resources);
        const auto *definition = definitions.find(session.state()->gateway.definition);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            GatewayLayout layout(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                                 shared->assets->theme, buttons, messages, session, *definition, *shared->resources, 0,
                                 false, token);
            buttons.remove("gateway_close");
            const auto replacement = buttons.add("gateway_close", {0, 0, 1, 1});
            token->store(true);
            buttons.activate("gateway_close");
            require(!layout.takeCloseRequest(), "Cancelled layout delivered close");
            layout.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Stale layout retirement removed a replacement");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1 && buttons.contains(foreign), "Layout retirement retained controls");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "linksscreen_link 1", 1002);
        const auto number = desktop.buttons().get("dialler.number");
        require(bool(number), "Missing pending dialler");
        click(desktop, "hw_showgateway", 1003);
        const auto drawing = desktop.buttons().drawing();
        require(
            desktop.buttons().get("gateway_picture") && desktop.buttons().contains(number) &&
                std::ranges::find(drawing, number, &ButtonPresentation::button) >
                    std::ranges::find(drawing, desktop.buttons().get("gateway_picture"), &ButtonPresentation::button),
            "Layout entry retired or covered the pending dialler");
        frame(desktop);
        click(desktop, "gateway_close", 1004);
        require(desktop.buttons().contains(number) && desktop.buttons().get("worldmap_smallmap"),
                "Layout close retired the pending dialler");
    }
    for (const auto name : {"gateway1.tif", "cpu.tif"}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const auto old = desktop.buttons().get("hw_title"), map = desktop.buttons().get("worldmap_smallmap");
        const auto path = root / "graphics/gateway" / name, backup = root / name;
        fs::rename(path, backup);
        click(desktop, "hw_showgateway", 1002);
        fs::rename(backup, path);
        require(desktop.buttons().get("hw_title") == old && desktop.buttons().get("worldmap_smallmap") == map &&
                    !desktop.buttons().get("gateway_background") && desktop.messages().visible() &&
                    desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Required-image failure changed the accepted view or published audio");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        const auto path = root / "graphics/gateway/gateway1.tif", backup = root / "gateway1.tif";
        fs::rename(path, backup);
        fs::copy_file(root / "small-diagram.tif", path);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        openLayout(desktop);
        fs::remove(path);
        fs::rename(backup, path);
        auto pixels = frame(desktop);
        const auto background = shared->assets->theme.color("Background").rgb();
        require(desktop.buttons().get("gateway_picture") &&
                    pixel(pixels.get(), 402, 232) == std::array<Uint8, 3>{10, 20, 30} &&
                    pixel(pixels.get(), 480, 280) == std::array{background.r, background.g, background.b},
                "Diagram pixels were stretched to definition bounds");
    }
    for (const auto name : {"retired-feature", "retired-target"}) {
        bool rejected = false;
        try {
            auto ignored = sharedData(name);
        } catch (const std::runtime_error &why) {
            const auto expected = std::string_view(name) == "retired-feature" ? "desktop-gateway-layout-v1" : "desktop.gateway-layout";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos, "Unexpected retired API error");
            rejected = true;
        }
        require(rejected, "Retired gateway-layout API was accepted");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        const auto record = encodeSessionRecord(*session.state(), *shared->content);
        const auto files = snapshot(root / "active");
        GatewayDefinitions definitions;
        definitions.load(*shared->resources);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        GatewayLayout layout(*renderer, shared->data, *shared->content, "en", shared->assets->fonts,
                             shared->assets->theme, buttons, messages, session,
                             *definitions.find(session.state()->gateway.definition), *shared->resources, 0);
        const auto close = buttons.get("gateway_close");
        require(messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                              shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 0),
                "Cannot prepare shared modal");
        buttons.activate("gateway_close");
        require(!layout.takeCloseRequest(), "Shared modal allowed close");
        messages.close();
        buttons.activate("gateway_close");
        buttons.activate("gateway_close");
        require(layout.takeCloseRequest() && !layout.takeCloseRequest() && buttons.contains(close) &&
                    record == encodeSessionRecord(*session.state(), *shared->content) && snapshot(root / "active") == files,
                "Close intent repeated, retired controls or mutated state/storage");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << "\nGateway layout contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("gateway-layout-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Layout: " << why.what() << '\n';
        return 1;
    }
}
