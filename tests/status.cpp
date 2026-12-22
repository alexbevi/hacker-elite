// SPDX-License-Identifier: GPL-3.0-or-later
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
StatusPane statusPane(const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                      const GameSession &session, ScriptCancellation cancellation = {}) {
    return StatusPane(shared.data, *shared.content, "en", shared.assets->fonts, buttons, messages,
                      sessionHudStatus(*session.state()),
                      [cancellation = std::move(cancellation)] { return !cancellation || !cancellation->load(); }, 0);
}
void run(const fs::path &root, const fs::path &icu, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Status", 1024, 768, 0),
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
                ContentSet::load({base, root / ("status-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Status" + std::to_string(++serial), "status-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create status checkpoint");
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
            throw std::runtime_error("Missing status control: " + std::string(id));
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
        click(desktop, "hud_status", 1001);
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
    const auto caption = [&](Desktop &desktop, std::string_view id) {
        const auto b = desktop.buttons().get(id);
        require(bool(b), "Status caption is absent");
        return b->caption;
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.uplinkRating = 1;
        model.neuromancerRating = 5;
        const auto record = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto remote = desktop.buttons().get("linksscreen_link 0"),
                   map = desktop.buttons().get("worldmap_smallmap");
        require(desktop.buttons().get("status_title") && desktop.buttons().contains(remote) &&
                    desktop.buttons().contains(map) && !desktop.messages().visible(),
                "Status entry lost its pane or siblings");
        const auto bounds = desktop.buttons().get("status_uplinkrating")->bounds;
        require(bounds.x == 728 && bounds.y == 257 && bounds.w == 291 && bounds.h == 30 &&
                    desktop.buttons().get("status_legal")->bounds.y == 407,
                "Status geometry changed");
        require(caption(desktop, "status_uplinkrating").empty() && caption(desktop, "status_neuromancerrating").empty(),
                "Status revealed before its first update");
        desktop.update(1050);
        require(caption(desktop, "status_uplinkrating").empty(), "Status revealed before 50 ms");
        desktop.update(1051);
        require(caption(desktop, "status_uplinkrating").empty(), "Status lost native float-rate truncation");
        desktop.update(1052);
        require(caption(desktop, "status_uplinkrating") == "G", "Status lost the first native float-rate boundary");
        desktop.update(1201);
        require(caption(desktop, "status_legal") == "None", "Legal fallback timing changed");
        desktop.update(6001);
        require(caption(desktop, "status_uplinkrating") == "GRADE 16 UPLINK AGENT\nRating: Registered" &&
                    caption(desktop, "status_neuromancerrating") == "NEUROMANCER (Unofficial)\nRating: Neutral",
                "Default status presentation changed");
        require(!desktop.buttons().get("status_completed"), "Empty progress opened an awards section");
        frame(desktop);
        require(encodeSessionRecord(model, *shared->content) == record && snapshot(root / "active") == files &&
                    desktop.takeSoundCommands().empty(),
                "Read-only status changed state, files or cues");
        model.uplinkRating = 16;
        model.neuromancerRating = 10;
        model.speed = 0;
        model.progress.emplace().completedObjectives = {15, 10, 5, 1, 16};
        desktop.update(7000);
        require(caption(desktop, "status_uplinkrating").ends_with("Registered") &&
                    !desktop.buttons().get("status_completed"),
                "Status repolled its entry snapshot");
        const auto agent = model.profile.registration.name;
        model.profile.registration.name = "Different Agent";
        desktop.buttons().activate("status_title");
        model.profile.registration.name = agent;
        desktop.update(7000);
        require(desktop.buttons().get("status_title") && desktop.takeSoundCommands().empty(),
                "A stale Status callback closed the pane");
        click(desktop, "status_title", 7001);
        require(!desktop.buttons().get("status_title") && desktop.takeSoundCommands().size() == 1 &&
                    desktop.buttons().contains(remote),
                "Status close lost its cue or retired its remote");
        click(desktop, "hud_status", 7002);
        desktop.update(12002);
        require(caption(desktop, "status_uplinkrating") == "GRADE 1 UPLINK AGENT\nRating: TERMINAL" &&
                    caption(desktop, "status_neuromancerrating").ends_with("Revolutionary"),
                "Paused/reopened status lost its new snapshot or reveal");
        require(caption(desktop, "status_completed") == "Completed missions" &&
                    caption(desktop, "status_completed 1") == "Tracer" &&
                    caption(desktop, "status_completed 5") == "MaidenFlight" &&
                    caption(desktop, "status_completed 10") == "Mole????" &&
                    caption(desktop, "status_completed 15") == "15" &&
                    !desktop.buttons().get("status_completed 0") && !desktop.buttons().get("status_completed 16"),
                "Statuses did not display the saved native award range and labels");
        const auto tracer = desktop.buttons().get("status_completed 1")->bounds;
        const auto maiden = desktop.buttons().get("status_completed 5")->bounds;
        const auto directory = desktop.buttons().get("status_completed 10")->bounds;
        require(tracer.y == maiden.y && tracer.x < maiden.x && maiden.y < directory.y && directory.x == tracer.x,
                "Status awards are not packed in objective order");
        frame(desktop);
        click(desktop, "hud_finance", 12003);
        require(!desktop.buttons().get("status_title") && desktop.buttons().get("finance_title"),
                "Finance did not replace status");
        click(desktop, "hud_status", 12004);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().get("status_title"),
                "Status did not replace finance");
        click(desktop, "worldmap_smallmap", 12005);
        require(!desktop.buttons().get("status_title") && desktop.buttons().get("worldmap_largemap"),
                "Map expansion retained status");
        click(desktop, "hud_status", 12006);
        require(desktop.buttons().get("status_title") && desktop.buttons().get("worldmap_largemap"),
                "Status collapsed the expanded map");
        click(desktop, "hud_status", 12007);
        require(!desktop.buttons().get("status_title") && !desktop.buttons().get("status_completed 1") &&
                    desktop.buttons().get("worldmap_largemap"),
                "Repeated status did not close independently");

        session.save(*shared->sessions, *shared->content);
        GameSession restored;
        auto opening = prepareSession(*shared->sessions, *shared->content, model.profile, {});
        restored.publish(opening, *shared->content);
        ButtonManager reopened;
        MessageBox messages(shared->data, reopened, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto pane = statusPane(*shared, reopened, messages, restored);
        require(restored.state()->progress == model.progress && reopened.get("status_completed 5") &&
                    reopened.get("status_completed 5")->caption == "MaidenFlight" && !reopened.get("status_completed 16"),
                "Completed mission labels did not survive session restore");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        constexpr std::array uplink{"Unregistered", "Registered", "Beginner",    "Novice",        "Confident",
                                    "Intermediate", "Skilled",    "Experienced", "Knowledgeable", "Uber-Skilled",
                                    "Professional", "Elite",      "Mage",        "Expert",        "Veteren",
                                    "Techno-mage",  "TERMINAL"};
        constexpr std::array neuromancer{"Morally bankrupt", "Sociopathic", "Indiscriminate", "Notorious",
                                         "Untrustworthy",    "Neutral",     "Aggressive",     "Single minded",
                                         "Activist",         "Anarchic",    "Revolutionary"};
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        StatusPaneView view(*renderer, shared->assets->fonts, shared->assets->theme);
        for (unsigned i = 0; i < uplink.size(); ++i) {
            session.state()->uplinkRating = i;
            const auto n = std::min(i, 10u);
            session.state()->neuromancerRating = n;
            auto pane = statusPane(*shared, buttons, messages, session);
            pane.update(10000);
            require(buttons.get("status_uplinkrating")->caption ==
                            "GRADE " + std::to_string(17 - i) + " UPLINK AGENT\nRating: " + uplink[i] &&
                        buttons.get("status_neuromancerrating")->caption ==
                            std::string("NEUROMANCER (Unofficial)\nRating: ") + neuromancer[n],
                    "Native rating table order, label or grade changed");
            view.draw(pane);
        }
        require(buttons.drawing().empty(), "Status retirement retained controls");
    }
    for (const auto field : {"uplink", "neuromancer"}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        if (field == std::string_view("uplink"))
            session.state()->uplinkRating = 17;
        else
            session.state()->neuromancerRating = 11;
        session.state()->validate(*shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        click(desktop, "hud_status", 1002);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("status_title") &&
                    desktop.messages().visible() && desktop.takeError(),
                "Unsupported rating replaced the accepted pane");
    }
    for (const auto name : {"bad-title", "bad-tooltip", "bad-template", "bad-rating", "bad-legal"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        session.state()->uplinkRating = 1;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        const auto old = desktop.buttons().get("finance_title");
        click(desktop, "hud_status", 1002);
        require(desktop.buttons().get("finance_title") == old && !desktop.buttons().get("status_title") &&
                    desktop.messages().visible() && desktop.takeError() && desktop.takeSoundCommands().empty(),
                "Status text preparation published a partial pane or retired its predecessor");
        desktop.update(10000);
        require(!desktop.takeError(), "Failed status preparation retried");
    }
    {
        auto shared = sharedData("translation");
        auto plain = ContentSet::load({base}, &shared->data);
        require(plain.sha256() == shared->content->sha256(), "Status translation changed gameplay identity");
        const auto catalog = root / "status-translation/locales/en.json";
        const auto original = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        GameSession session;
        prepare(*shared, session);
        session.state()->uplinkRating = 1;
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        require(caption(desktop, "status_title") == "Agent e\u0301", "Status ignored translated title");
        for (std::uint32_t now = 1001; now < 3000; now += 31) {
            desktop.update(now);
            const auto text = caption(desktop, "status_uplinkrating");
            TextBuffer valid(shared->data, text);
            require(!text.ends_with(" e"), "Status split a combining grapheme");
            frame(desktop);
        }
        desktop.update(6001);
        require(caption(desktop, "status_uplinkrating") == "GRADE 16 UPLINK AGENT\nRating: Élite e\u0301" &&
                    !desktop.takeError(),
                "Translated status label failed from frozen catalogs");
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "linksscreen_link 1", 1002);
        const auto number = desktop.buttons().get("dialler.number");
        require(number && desktop.buttons().get("status_title"), "Dialler entry retired status");
        click(desktop, "hud_hardware", 1003);
        click(desktop, "hw_showgateway", 1004);
        click(desktop, "hud_status", 1005);
        const auto title = desktop.buttons().get("status_title");
        require(title && desktop.buttons().get("gateway_background") && !desktop.buttons().get("worldmap_smallmap") &&
                    desktop.buttons().contains(number),
                "Status changed layout/hidden-map/dialler lifetime");
        frame(desktop);
        click(desktop, "gateway_close", 1006);
        require(desktop.buttons().get("status_title") == title && desktop.buttons().get("worldmap_smallmap") &&
                    desktop.buttons().contains(number),
                "Layout close retired status or dialler");
        click(desktop, "status_title", 1007);
        require(desktop.buttons().contains(number), "Status close retired the pending dialler");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            auto pane = statusPane(*shared, buttons, messages, session);
            buttons.activate("status_title");
            buttons.activate("status_title");
            require(pane.takeCloseRequest() && !pane.takeCloseRequest(), "Status Close was not one-shot");
            require(messages.show(shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"),
                                  shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 0),
                    "Cannot show status modal");
            buttons.activate("status_title");
            require(!pane.takeCloseRequest(), "Shared modal leaked a status intent");
            messages.close();
            pane.update(250);
            const auto old = buttons.get("status_uplinkrating")->caption;
            buttons.remove("status_neuromancerrating");
            const auto replacement = buttons.add("status_neuromancerrating", {0, 0, 1, 1});
            buttons.activate("status_title");
            require(pane.takeError() && messages.visible() && !pane.takeCloseRequest(),
                    "Status ownership loss did not stop its action");
            messages.close();
            pane.update(10000);
            buttons.activate("status_title");
            require(!pane.takeError() && !pane.takeCloseRequest() && !messages.visible() &&
                        buttons.get("status_uplinkrating")->caption == old,
                    "Failed status retried or published captions/Close");
            pane.cancel();
            require(buttons.contains(replacement), "Status cancelled a foreign replacement");
            buttons.remove(replacement);
        }
        {
            auto pane = statusPane(*shared, buttons, messages, session, token);
            buttons.remove("status_title");
            const auto replacement = buttons.add("status_title", {0, 0, 1, 1});
            token->store(true);
            pane.update(500);
            pane.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign) && !pane.takeCloseRequest(),
                    "Cancelled/stale status altered replacement controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1 && buttons.contains(foreign), "Status teardown retained controls");
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = sharedData(std::string("retired-") + name);
            throw std::logic_error("Retired status API accepted");
        } catch (const std::runtime_error &why) {
            const auto expected = name == std::string_view("feature") ? "desktop-status-v1" : "desktop.status";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected retired status API rejection");
        }
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get())
              << "\nStatus contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("status-contract ROOT ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Status: " << why.what() << '\n';
        return 1;
    }
}
