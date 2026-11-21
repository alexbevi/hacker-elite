// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "desktop_arrival_sounds.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hardware", 1024, 768, 0),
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("hardware-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Hardware" + std::to_string(++serial), "hardware-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create hardware checkpoint");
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
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing hardware control: " + std::string(id));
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
    const auto caption = [&](Desktop &desktop, std::string_view id) {
        const auto b = desktop.buttons().get(id);
        require(bool(b), "Hardware caption is absent");
        return b->caption;
    };
    {
        auto shared = sharedData();
        shared->assets->theme.load(
            "NAME: Hardware buttons\nAUTHOR: Tests\nCOMMENT: Solid button state\n"
            "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.cpus = {10, 20};
        model.gateway.modem = 50;
        model.gateway.security = {"Device B", "Device A"};
        model.gateway.upgrades = {"Custom feature", "Other"};
        model.validate(*shared->content);
        const auto encoded = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        const auto remote = desktop.buttons().get("linksscreen_link 0"), header = desktop.buttons().get("hud_date");
        auto before = frame(desktop);
        click(desktop, "hud_hardware", 1001);
        require(caption(desktop, "hw_title") == "GATEWAY" && caption(desktop, "hw_cpu").empty() &&
                    desktop.buttons().get("hw_cpu")->bounds.x == 728 &&
                    desktop.buttons().get("hw_cpu")->bounds.y == 257 &&
                    desktop.buttons().get("hw_hardwaretitle")->bounds.x == 768 &&
                    desktop.buttons().get("hw_hardware")->bounds.h == 240 &&
                    desktop.buttons().get("hw_showgateway")->bounds.y == 649,
                "Hardware registration or initial caption changed");
        require(desktop.buttons().get("linksscreen_link 0") == remote && desktop.buttons().get("hud_date") == header,
                "Hardware replaced a sibling owner");
        desktop.update(2000);
        require(caption(desktop, "hw_hardware") != "DEVICES\nDevice B\nDevice A\n",
                "Device reveal completed before 1000 ms");
        desktop.update(2001);
        require(caption(desktop, "hw_hardware") == "DEVICES\nDevice B\nDevice A\n",
                "Device order or fixed reveal changed");
        const std::string total = "Total CPU speed: 30 Ghz";
        const auto complete = 1001 + static_cast<std::uint32_t>(total.size()) * 50;
        desktop.update(complete - 1);
        require(caption(desktop, "hw_cpu") != total, "CPU reveal finished before its default duration");
        desktop.update(complete);
        require(caption(desktop, "hw_cpu") == total, "CPU reveal missed its default duration boundary");
        desktop.update(6001);
        require(caption(desktop, "hw_cpu") == total &&
                    caption(desktop, "hw_modem") == "Bandwidth: 7 Gq/s" &&
                    caption(desktop, "hw_memory") == "Memory Capacity: 24 Gq" &&
                    caption(desktop, "hw_hudupgrades") == "Custom feature\nOther\n",
                "Hardware aggregation, cap or labels changed");
        auto after = frame(desktop);
        require(color(before.get(), 20, 200) == color(after.get(), 20, 200), "Hardware painted outside its panel");
        const auto layout = desktop.buttons().get("hw_showgateway")->bounds;
        require(color(after.get(), layout.x + 2, layout.y + 2) == std::array<Uint8, 3>{0, 0, 255},
                "Hardware Show Gateway lost its button background");
        click(desktop, "hw_showgateway", 6002);
        require(desktop.buttons().get("gateway_background") && !desktop.buttons().get("hw_title") &&
                    !desktop.buttons().get("worldmap_smallmap") && !desktop.messages().visible(),
                "Layout did not retire hardware and hide the map");
        require(desktop.takeSoundCommands().size() == 1, "Layout entry lost its close cue");
        click(desktop, "gateway_close", 6002);
        require(!desktop.buttons().get("gateway_background") && desktop.buttons().get("worldmap_smallmap") &&
                    desktop.takeSoundCommands().size() == 1,
                "Layout close did not restore compact mode");
        click(desktop, "hud_hardware", 6002);
        require(desktop.messages().show(
                    shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                    shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 6002),
                "Cannot prepare modal gating check");
        click(desktop, "hw_title", 6003);
        require(desktop.buttons().get("hw_title") && desktop.takeSoundCommands().empty(), "Modal leaked a close");
        click(desktop, "msgbox_title", 6004);
        click(desktop, "hw_title", 6005);
        const auto sounds = desktop.takeSoundCommands();
        require(!desktop.buttons().get("hw_title") && sounds.size() == 1 &&
                    std::holds_alternative<PlaySound>(sounds[0]) &&
                    std::get<PlaySound>(sounds[0]).resource == "sounds/close.wav" &&
                    std::get<PlaySound>(sounds[0]).gain == .25f,
                "Hardware close did not publish one quarter-gain cue");
        require(encodeSessionRecord(model, *shared->content) == encoded && snapshot(root / "active") == files,
                "Hardware changed saved state");
        model.gateway.cpus = {55};
        model.gateway.modem = 3;
        model.gateway.security.clear();
        model.gateway.upgrades.clear();
        click(desktop, "hud_hardware", 6006);
        desktop.update(12006);
        require(caption(desktop, "hw_cpu") == "Total CPU speed: 55 Ghz" &&
                    caption(desktop, "hw_modem") == "Bandwidth: 3 Gq/s" &&
                    caption(desktop, "hw_hardware") == "DEVICES\nNone" &&
                    caption(desktop, "hw_hudupgrades") == "None\n",
                "Reopened hardware lost empty lists or modem branch");
        model.gateway.cpus = {99};
        desktop.update(13006);
        require(caption(desktop, "hw_cpu") == "Total CPU speed: 55 Ghz", "Hardware repolled its entry snapshot");
        click(desktop, "hud_finance", 13007);
        require(!desktop.buttons().get("hw_title") && desktop.buttons().get("finance_title"),
                "Finance did not replace hardware");
        click(desktop, "hud_hardware", 13008);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().get("hw_title"),
                "Hardware did not replace finance");
        click(desktop, "worldmap_smallmap", 13009);
        require(bool(desktop.buttons().get("worldmap_largemap")) && !desktop.buttons().get("hw_title") &&
                    !desktop.buttons().get("localint_background"),
                "Map expansion retained hardware");
        click(desktop, "hud_hardware", 13010);
        require(bool(desktop.buttons().get("worldmap_largemap")) && desktop.buttons().get("hw_title"),
                "Hardware closed the expanded map");
        click(desktop, "hud_hardware", 13011);
        require(!desktop.buttons().get("hw_title"), "Repeated toolbar hardware selection did not close");
        require(!desktop.takeError(), "Base hardware reported an error");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const auto path = root / "data/gatewaydefs.txt";
        const auto original = Detail::readFile(path, 65536);
        {
            std::ofstream output(path, std::ios::binary);
            output << "broken";
        }
        click(desktop, "hw_title", 1002);
        click(desktop, "hud_hardware", 1003);
        desktop.update(7003);
        require(caption(desktop, "hw_modem") == "Bandwidth: 1 Gq/s" && !desktop.takeError(),
                "Desktop reloaded its immutable gateway catalog");
        {
            std::ofstream output(path, std::ios::binary);
            output.write(reinterpret_cast<const char *>(original.data()),
                         static_cast<std::streamsize>(original.size()));
        }
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        const auto path = root / "data/gatewaydefs.txt";
        const auto original = Detail::readFile(path, 65536);
        {
            std::ofstream output(path, std::ios::binary);
            output << "broken";
        }
        click(desktop, "hud_hardware", 1002);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("hw_title") &&
                    desktop.takeError(),
                "Malformed gateway catalog retired finance or substituted metadata");
        {
            std::ofstream output(path, std::ios::binary);
            output.write(reinterpret_cast<const char *>(original.data()),
                         static_cast<std::streamsize>(original.size()));
        }
    }
    {
        auto shared = sharedData({}, "fr");
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 0;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(6001);
        require(caption(desktop, "hw_hardware") == "DEVICES\nNone" && !desktop.takeError(),
                "Paused hardware reveal failed with English fallback");
        frame(desktop);
    }
    for (const auto name : {"bad-title", "bad-tooltip", "bad-stat", "bad-list"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        const auto encoded = encodeSessionRecord(model, *shared->content);
        click(desktop, "hud_hardware", 1002);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("hw_title") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Hardware text preparation retired finance or published a partial pane");
        desktop.update(10000);
        require(!desktop.takeError() && encodeSessionRecord(model, *shared->content) == encoded,
                "Failed hardware preparation retried or mutated state");
    }
    {
        auto shared = sharedData("translation");
        auto plain = ContentSet::load({base}, &shared->data);
        require(shared->content->sha256() == plain.sha256(), "Catalog-only hardware change altered gameplay identity");
        const auto catalog = root / "hardware-translation/locales/en.json";
        const auto original = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "broken after content load";
        }
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(caption(desktop, "hw_title") == "Réseau", "Hardware ignored its translated title");
        for (std::uint32_t now = 1001; now < 3000; now += 17) {
            desktop.update(now);
            const auto text = caption(desktop, "hw_cpu");
            TextBuffer valid(shared->data, text);
            require(!text.ends_with("e"), "Hardware split a combining grapheme");
            frame(desktop);
        }
        desktop.update(6001);
        require(caption(desktop, "hw_cpu").starts_with("CPU e\u0301 ") &&
                    caption(desktop, "hw_hardware") == "DEVICES\nAucun" &&
                    caption(desktop, "hw_hudupgrades") == "Aucun\n" && !desktop.takeError(),
                "Translated combining caption did not render from frozen catalogs");
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.cpus.assign(32, 100000);
        model.gateway.memory = 65536;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.modem = 100000;
        model.gateway.security.assign(256, "Device");
        model.gateway.upgrades.assign(256, "Upgrade");
        model.validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(200000);
        require(caption(desktop, "hw_cpu") == "Total CPU speed: 3200000 Ghz" &&
                    caption(desktop, "hw_hardware").size() == 8 + 256 * 7 && !desktop.takeError(),
                "Bounded hardware list exceeded its numeric range");
        frame(desktop);
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        model.gateway.definition = "Missing definition";
        click(desktop, "hud_hardware", 1002);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("hw_title") &&
                    desktop.takeError(),
                "Missing selected definition substituted a default or retired finance");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        GatewayDefinitions definitions;
        definitions.load(*shared->resources);
        const auto *definition = definitions.find(session.state()->gateway.definition);
        require(bool(definition), "Missing authored definition");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        auto token = std::make_shared<std::atomic_bool>(false);
        {
            HardwarePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                              *definition, 0);
            const auto state = encodeSessionRecord(*session.state(), *shared->content);
            buttons.activate("hw_showgateway");
            buttons.activate("hw_title");
            require(pane.takeRequest() == HardwareAction::Layout && !pane.takeRequest(),
                    "Hardware replaced or repeated a pending intent");
            require(messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                                  shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 0),
                    "Cannot show hardware modal");
            buttons.activate("hw_title");
            require(!pane.takeRequest(), "Shared modal leaked a hardware intent");
            messages.close();
            buttons.activate("hw_title");
            require(pane.takeRequest() == HardwareAction::Close && !pane.takeRequest(),
                    "Hardware Close was not a one-shot fixed intent");
            require(encodeSessionRecord(*session.state(), *shared->content) == state,
                    "Hardware intents changed session state");
        }
        {
            HardwarePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                              *definition, 0, false, token);
            const auto old = buttons.get("hw_cpu");
            token->store(true);
            pane.update(10000);
            buttons.activate("hw_title");
            require(old->caption.empty() && !buttons.get("hw_title") && !pane.takeRequest() && !messages.visible(),
                    "Cancelled hardware delivered late work");
        }
        require(buttons.contains(foreign) && buttons.drawing().size() == 1,
                "Hardware retirement removed a foreign control");
        {
            HardwarePane pane(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages, session,
                              *definition, 0);
            buttons.remove("hw_cpu");
            const auto replacement = buttons.add("hw_cpu", {0, 0, 1, 1});
            const auto title = buttons.get("hw_title"), upgrades = buttons.get("hw_hudupgrades");
            pane.update(1000);
            require(pane.takeError() && messages.visible() && upgrades->caption.empty(),
                    "Hardware ownership loss published captions or did not fail");
            messages.close();
            pane.update(10000);
            buttons.activate("hw_title");
            require(!pane.takeError() && !pane.takeRequest() && !messages.visible() &&
                        buttons.get("hw_title") == title && upgrades->caption.empty(),
                    "Failed hardware owner retried or delivered an intent");
            pane.cancel();
            require(buttons.contains(replacement) && !messages.visible(),
                    "Stale hardware owner removed replacement controls or kept its error dialog");
            buttons.remove(replacement);
        }
    }
    {
        auto shared = sharedData();
        const auto &fonts = shared->assets->fonts;
        const auto &theme = shared->assets->theme;
        const auto titleColor = theme.color("TitleText").rgb();
        const Rgb background{static_cast<std::uint8_t>(titleColor.r ^ 255),
                             static_cast<std::uint8_t>(titleColor.g ^ 255),
                             static_cast<std::uint8_t>(titleColor.b ^ 255)};
        const auto clear = [&] {
            check(SDL_SetRenderClipRect(renderer.get(), nullptr));
            check(SDL_SetRenderDrawColor(renderer.get(), background.r, background.g, background.b, 255));
            check(SDL_RenderClear(renderer.get()));
        };
        const auto selected =
            shared->content->catalogs().lookup("en", "org.hackerelite.base:desktop.hardware.heading.hardware");
        RemoteTextPainter painter(*renderer, fonts, theme);
        const auto heading =
            prepareRemoteText(shared->data, fonts, selected, RemoteTextStyle::MiniTitle, {20, 20, 1, 1}, true);
        clear();
        painter.draw(heading);
        auto actual = capture();
        TextRenderer direct(*renderer, fonts.get(FontRole::Large));
        clear();
        direct.drawLegacy(selected.message.text, 30, 30, titleColor);
        auto expected = capture();
        using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
        Surface a(SDL_ConvertSurface(actual.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface),
            e(SDL_ConvertSurface(expected.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
        check(bool(a) && bool(e));
        require(a->w == e->w && a->h == e->h, "Title readback size changed");
        for (int row = 0; row < a->h; ++row)
            require(std::memcmp(static_cast<const char *>(a->pixels) + row * a->pitch,
                                static_cast<const char *>(e->pixels) + row * e->pitch,
                                static_cast<std::size_t>(a->w) * 4) == 0,
                    "Mini-title clipping, font, baseline or color differs from direct native-style drawing");
        bool ink = false;
        for (int y = 0; y < 100 && !ink; ++y)
            for (int x = 0; x < 200 && !ink; ++x)
                ink = color(e.get(), x, y) != std::array{background.r, background.g, background.b};
        require(ink, "Mini-title comparison contained no glyph pixels");
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = sharedData(std::string("retired-") + name);
            throw std::logic_error("Retired hardware API accepted");
        } catch (const std::runtime_error &why) {
            const auto expected = name == std::string_view("feature") ? "desktop-hardware-v1" : "desktop.hardware";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected retired hardware API rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get())
              << "\nHardware pane contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("hardware-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Hardware: " << why.what() << '\n';
        return 1;
    }
}
