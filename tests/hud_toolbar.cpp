// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "app/hud_toolbar.h"
#include "inspection_scenario.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "app/catalog_login_options.h"
#include "resources/detail.h"
#include "app/hud_header.h"
#include <SDL3/SDL_main.h>
#include <iostream>
#include <map>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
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
    throw std::runtime_error("Expected toolbar rejection");
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files snapshot(const fs::path &root) {
    Files files;
    for (const auto &e : fs::directory_iterator(root))
        files[e.path().filename()] = {Detail::readFile(e.path(), 4 * 1024 * 1024), e.last_write_time()};
    return files;
}
const std::array<std::string, 1> analysisUpgrade{"HUD_ConnectionAnalysis"};
const std::array<std::string, 1> lanUpgrade{"HUD_LANView"};
const std::array<std::string, 2> bothUpgrades{"HUD_ConnectionAnalysis", "HUD_LANView"};

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Hacker Elite toolbar", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto sharedData = [&](std::string_view variant = {}, std::string locale = "en") {
        std::vector<std::string> args{"test",     "--login",    "macos",    utf8(root), utf8(data),
                                      utf8(base), "--fallback", utf8(font), "--locale", locale};
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        if (!variant.empty()) {
            std::vector packs{base, root / ("toolbar-" + std::string(variant))};
            if (variant == "undeclared") packs.push_back(root / "unrelated-toolbar");
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        }
        return shared;
    };
    const auto pointer = [&](HudToolbar &toolbar, ButtonManager &buttons, std::string_view id, Uint32 type) {
        auto b = buttons.get(id);
        require(bool(b), "Missing toolbar control");
        SDL_Event e{};
        e.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.windowID = SDL_GetWindowID(window.get());
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.motion.x,
                                                &e.motion.y));
        } else {
            e.button.windowID = SDL_GetWindowID(window.get());
            e.button.button = SDL_BUTTON_LEFT;
            check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                                &e.button.y));
        }
        toolbar.event(*renderer, e);
    };
    const auto click = [&](HudToolbar &t, ButtonManager &b, std::string_view id) {
        pointer(t, b, id, SDL_EVENT_MOUSE_BUTTON_UP);
    };
    const auto readPixel = [&](HudToolbar &toolbar, ButtonManager &buttons, std::string_view id,
                               SDL_Point offset) {
        check(SDL_SetRenderClipRect(renderer.get(), nullptr));
        check(SDL_SetRenderDrawColor(renderer.get(), 10, 20, 30, 255));
        check(SDL_RenderClear(renderer.get()));
        toolbar.draw();
        const auto b = buttons.get(id);
        SDL_Rect area{b->bounds.x + offset.x, b->bounds.y + offset.y, 1, 1};
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), &area),
                                                                          SDL_DestroySurface);
        check(bool(image));
        Uint8 r, g, c, a;
        check(SDL_ReadSurfacePixel(image.get(), 0, 0, &r, &g, &c, &a));
        return Rgb{r, g, c};
    };
    const auto pixel = [&](HudToolbar &toolbar, ButtonManager &buttons, std::string_view id,
                           Rgb expected) {
        const auto rgb = readPixel(toolbar, buttons, id, {1, 1});
        require(rgb.r == expected.r && rgb.g == expected.g && rgb.b == expected.b,
                "Toolbar bitmap state or opaque drawing differs");
    };
    const auto original = snapshot(root / "active");
    {
        auto shared = sharedData();
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudToolbar toolbar(*renderer, *shared, buttons, messages, 768, 100);
        const HudHeaderState initial{1, 1, "127.0.0.1"};
        HudHeader header(*renderer, *shared, buttons, messages, [](unsigned) {}, initial);
        for (const auto id : {"hud_hardware", "hud_memory", "hud_status", "hud_finance", "hud_sendmail"})
            require(buttons.get(id)->bounds.x == 60 && buttons.get(id)->bounds.y == 726,
                    "Toolbar did not start overlapped at native origin");
        require(buttons.get("hud_software")->bounds.x == 3 && buttons.get("hud_software")->bounds.y == 698 &&
                    buttons.get("hud_software")->bounds.w == 53,
                "Software icon bounds differ");
        click(toolbar, buttons, "hud_hardware");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:mail-composer"}},
                "Newest overlapping toolbar control did not receive input");
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 100);
        buttons.activate("hud_status");
        require(!toolbar.takeRequest(), "Modal allowed toolbar navigation during movement");
        toolbar.update(150);
        require(buttons.get("hud_memory")->bounds.x == 64 && buttons.get("hud_status")->bounds.x == 66 &&
                    buttons.get("hud_finance")->bounds.x == 68 && buttons.get("hud_sendmail")->bounds.x == 69,
                "Stored float movement displacement differs while a modal is open");
        messages.close();
        toolbar.update(699);
        require(toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 167,
                "Toolbar completed before its final deadline");
        toolbar.update(700);
        require(!toolbar.animating() && buttons.get("hud_sendmail")->bounds.x == 168,
                "Toolbar did not snap at duration equality");
        toolbar.rebaseClock(9000);
        toolbar.update(701);
        require(buttons.get("hud_memory")->bounds.x == 87, "Late rebase restarted accepted animation");
        for (const auto &[id, action] :
             std::array<std::pair<const char *, HudToolbar::Request>, 5>{{
                 {"hud_hardware", HudToolbar::PackPane{"hacker-elite:hardware-pane"}},
                 {"hud_memory", HudToolbar::PackPane{"hacker-elite:memory-pane"}},
                 {"hud_status", HudToolbar::PackPane{"hacker-elite:status-pane"}},
                 {"hud_finance", HudToolbar::PackPane{"hacker-elite:finance-pane"}}, {"hud_sendmail", HudToolbar::PackPane{"hacker-elite:mail-composer"}}}}) {
            toolbar.setSelection(HudToolbar::ClosePane{});
            click(toolbar, buttons, id);
            require(toolbar.takeRequest() == action && !toolbar.takeRequest(),
                    "Default toolbar route or one-shot intent differs");
            pixel(toolbar, buttons, id, {220, 0, 0});
            toolbar.setSelection(action);
            pixel(toolbar, buttons, id, {0, 220, 0});
            pointer(toolbar, buttons, id, SDL_EVENT_MOUSE_MOTION);
            pixel(toolbar, buttons, id, {0, 220, 0});
            pointer(toolbar, buttons, id, SDL_EVENT_MOUSE_BUTTON_DOWN);
            pixel(toolbar, buttons, id, {220, 0, 0});
            click(toolbar, buttons, id);
            require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::ClosePane{}},
                    "Selected toolbar button did not request local close");
        }
        toolbar.setSelection(HudToolbar::ClosePane{});
        toolbar.configureUpgrades(analysisUpgrade, 701);
        toolbar.update(1401);
        const auto analysis = buttons.get("hud_analyser");
        const auto mail = buttons.get("hud_sendmail");
        require(analysis && analysis->bounds.w == 24 && analysis->bounds.h == 24 &&
                    analysis->bounds.x - mail->bounds.x - mail->bounds.w == 3 &&
                    analysis->bounds.y == mail->bounds.y, "Analyser left the toolbar grid");
        pixel(toolbar, buttons, "hud_analyser", {230, 10, 10});
        pointer(toolbar, buttons, "hud_analyser", SDL_EVENT_MOUSE_MOTION);
        pixel(toolbar, buttons, "hud_analyser", {10, 10, 230});
        pointer(toolbar, buttons, "hud_analyser", SDL_EVENT_MOUSE_BUTTON_DOWN);
        pixel(toolbar, buttons, "hud_analyser", {10, 230, 10});
        click(toolbar, buttons, "hud_analyser");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:connection-analysis"}},
                "Analyser did not request its local pane");
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:connection-analysis"});
        pixel(toolbar, buttons, "hud_analyser", {10, 230, 10});
        pointer(toolbar, buttons, "hud_analyser", SDL_EVENT_MOUSE_BUTTON_DOWN);
        pixel(toolbar, buttons, "hud_analyser", {230, 10, 10});
        click(toolbar, buttons, "hud_analyser");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::ClosePane{}},
                "Selected analyser did not request local close");
        rejects([&] { toolbar.setSelection(HudToolbar::PackPane{"missing:form"}); });
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:memory-pane"});
        require(!buttons.get("hud_lanview"), "LAN View appeared before attachment");
        toolbar.configureUpgrades(bothUpgrades, 1401);
        const auto lan = buttons.get("hud_lanview");
        const SDL_Rect lanBounds{222, 726, 32, 24};
        require(lan && SDL_RectsEqual(&lan->bounds, &lanBounds) && lan->caption == "LAN",
                "Default LAN View control differs");
        click(toolbar, buttons, "hud_lanview");
        require(toolbar.takeLanViewRequest() && !toolbar.takeRequest() && toolbar.selection() == "hacker-elite:memory-pane",
                "LAN View toggle changed the local pane");
        click(toolbar, buttons, "hud_lanview");
        toolbar.configureUpgrades(analysisUpgrade, 1401);
        require(!buttons.get("hud_lanview") && !toolbar.takeLanViewRequest(), "Removed LAN View retained an intent");
        click(toolbar, buttons, "hud_software");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:software-launcher"}},
                "Software menu did not issue its independent toggle intent");
        pixel(toolbar, buttons, "hud_memory", {0, 220, 0});
        rejects([&] { toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:software-launcher"}); });
        click(toolbar, buttons, "hud_hardware");
        click(toolbar, buttons, "hud_finance");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:hardware-pane"}},
                "Pending intent was overwritten before consumption");
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 740);
        auto dialog = buttons.get("msgbox_title");
        buttons.activate("hud_status");
        require(!toolbar.takeRequest(), "Modal blocker was bypassed");
        toolbar.cancel();
        require(buttons.get("msgbox_title") == dialog && buttons.get("hud_date") && !buttons.get("hud_hardware"),
                "Toolbar teardown removed shared header/dialog controls");
        auto replacement = buttons.add("hud_hardware", {10, 10, 1, 1});
        toolbar.cancel();
        require(buttons.contains(replacement), "Stale toolbar owner removed a replacement control");
    }
    {
        auto shared = sharedData("compact");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudToolbar toolbar(*renderer, *shared, buttons, messages, 480, 100);
        const auto shortcut = buttons.get("shortcut");
        require(shortcut && !buttons.get("hud_hardware") && !buttons.get("inspect") &&
                    shortcut->bounds.x == 200 && shortcut->bounds.y == 450, "Replacement toolbar layout differs");
        toolbar.update(200);
        require(shortcut->bounds.x == 300 && !toolbar.animating(), "Replacement slide duration ignored");
        bool prepared = false;
        rejects([&] {
            toolbar.configureUpgrades(analysisUpgrade, 400, [&] {
                prepared = bool(buttons.get("inspect"));
                throw std::runtime_error("Rejected publication");
            });
        });
        require(prepared && !buttons.get("inspect") && !toolbar.animating(),
                "Rejected publication did not roll back the prepared upgrade");
        toolbar.configureUpgrades(lanUpgrade, 450);
        const auto lan = buttons.get("inspect_lan");
        require(lan && lan->bounds.x == 370 && lan->bounds.y == 450 && !buttons.get("hud_lanview"),
                "Replacement LAN layout did not supply the installed control");
        click(toolbar, buttons, "inspect_lan");
        require(toolbar.takeLanViewRequest(), "Replacement LAN control did not request the map");
        auto conflict = buttons.add("inspect", {0, 0, 1, 1});
        rejects([&] { toolbar.configureUpgrades(bothUpgrades, 450); });
        require(buttons.contains(conflict), "Upgrade replaced a foreign control");
        buttons.remove(conflict);
        toolbar.configureUpgrades(bothUpgrades, 500);
        require(toolbar.animating() && shortcut->bounds.x == 300, "Upgrade failed to start independently");
        toolbar.update(550);
        require(buttons.get("inspect")->bounds.x == 269, "Upgrade did not truncate its stored float displacement");
        toolbar.update(600);
        click(toolbar, buttons, "shortcut");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:finance-pane"}},
                "Replacement shortcut did not redirect");
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:finance-pane"});
        pixel(toolbar, buttons, "shortcut", {0, 220, 0});
        click(toolbar, buttons, "shortcut");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:connection-analysis"}},
                "Selected destination ignored");
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:connection-analysis"});
        click(toolbar, buttons, "inspect");
        require(toolbar.configureUpgrades(lanUpgrade, 600, {}, HudToolbar::SelectionLoss::Clear),
                "Removed upgrade retained selection");
        require(!toolbar.takeRequest() && !buttons.get("inspect") && toolbar.selection() == "none",
                "Removed upgrade retained an intent or its controls");
        toolbar.configureUpgrades(bothUpgrades, 700);
        toolbar.update(700, false);
        require(buttons.get("inspect")->bounds.x == 340, "Disabled upgrade animation did not settle");
        toolbar.configureUpgrades(lanUpgrade, 700);
        toolbar.configureUpgrades(bothUpgrades, 800);
        toolbar.update(850);
        require(buttons.get("inspect")->bounds.x == 269, "Reinstalled upgrade did not restart");
        toolbar.configureUpgrades(lanUpgrade, 850);
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:finance-pane"});
        click(toolbar, buttons, "shortcut");
        require(!toolbar.takeRequest() && toolbar.takeError() && messages.visible(),
                "Replacement bypassed upgrade ownership");
        messages.close();
        toolbar.setSelection(HudToolbar::ClosePane{});
        click(toolbar, buttons, "shortcut");
        require(!toolbar.takeRequest() && !toolbar.takeError(), "Failed provider kept dispatching");
    }
    for (const auto locale : {"fr", "de"}) {
        const bool french = std::string_view(locale) == "fr";
        auto shared = sharedData(french ? "french" : "", locale);
        const auto defaults = ContentSet::load({base}, &shared->data);
        require(shared->content->sha256() == defaults.sha256(), "Toolbar catalogs changed gameplay identity");
        if (french)
            fs::remove_all(root / "toolbar-french");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, locale,
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, locale,
                            1024, 768);
        HudToolbar toolbar(*renderer, *shared, buttons, messages, 768, 100);
        require(buttons.get("hud_hardware")->caption == (french ? "Matériel" : "Hardware") &&
                    buttons.get("hud_hardware")->tooltip ==
                        (french ? "Voir le matériel" : "Show the hardware installed in your gateway"),
                "Toolbar ignored the frozen catalog text");
        toolbar.update(700);
        click(toolbar, buttons, "hud_hardware");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::PackPane{"hacker-elite:hardware-pane"}},
                "Translated toolbar redirected navigation");
        toolbar.setSelection(HudToolbar::PackPane{"hacker-elite:hardware-pane"});
        click(toolbar, buttons, "hud_hardware");
        require(toolbar.takeRequest() == HudToolbar::Request{HudToolbar::ClosePane{}},
                "Translated toolbar changed same-button closing");
        pixel(toolbar, buttons, "hud_hardware", {0, 220, 0});
        check(SDL_RenderPresent(renderer.get()));
    }
    for (const auto variant : {"bad-tip", "undeclared"}) {
        auto shared = sharedData(variant);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), false);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto retained = buttons.add("retained", {0, 0, 1, 1});
        rejects([&] { HudToolbar t(*renderer, *shared, buttons, messages, 768, 100); });
        require(buttons.drawing().size() == 1 && buttons.contains(retained) && !messages.visible(),
                "Failed toolbar preparation registered partial controls or a modal");
    }
    {
        auto shared = sharedData("bad-lan");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudToolbar toolbar(*renderer, *shared, buttons, messages, 768, 0);
        const auto shortcut = buttons.get("shortcut");
        rejects([&] { toolbar.configureUpgrades(lanUpgrade, 1); });
        require(buttons.get("shortcut") == shortcut && !buttons.get("inspect_lan"),
                "Failed upgrade preparation changed live controls");
    }
    for (const auto variant : {"retired-feature", "retired-target"})
        rejects([&] { auto ignored = sharedData(variant); });
    {
        auto shared = sharedData();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto existing = buttons.add("hud_memory", {0, 0, 1, 1});
        rejects([&] { HudToolbar t(*renderer, *shared, buttons, messages, 768, 0); });
        require(buttons.contains(existing) && buttons.drawing().size() == 1,
                "Duplicate preparation changed existing controls");
        buttons.remove(existing);
        const auto image = root / "graphics/hud/newmail_c.tif", parked = root / "parked-toolbar.tif";
        fs::rename(image, parked);
        rejects([&] { HudToolbar t(*renderer, *shared, buttons, messages, 768, 0); });
        require(buttons.drawing().empty(), "Late asset failure left a partial toolbar");
        fs::rename(parked, image);
        auto token = std::make_shared<std::atomic_bool>(false);
        HudToolbar t(*renderer, *shared, buttons, messages, 480, 100, token);
        t.rebaseClock(UINT32_MAX - 100);
        t.update(UINT32_MAX - 101);
        require(t.animating() && buttons.get("hud_sendmail")->bounds.x == 60, "Pre-start update lost movement");
        t.update(499);
        require(!t.animating() && buttons.get("hud_sendmail")->bounds.x == 168 &&
                    buttons.get("hud_sendmail")->bounds.y == 438,
                "Wrapped clock/alternate height differs");
        click(t, buttons, "hud_status");
        token->store(true);
        require(!t.takeRequest(), "Cancellation delivered an outstanding request");
    }
    {
        auto shared = sharedData();
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        HudToolbar t(*renderer, *shared, buttons, messages, 768, 1000);
        t.rebaseClock(5000);
        t.update(4999, false);
        require(!t.animating() && buttons.get("hud_sendmail")->bounds.x == 168,
                "Disabled animations failed to snap before start");
    }
    const Test::InspectionScenario scenario(*renderer, *window, root, "hud_toolbar.lua");
    for (const std::string mode : {"owned", "unowned", "hidden_entry", "analysis_alias"}) {
        auto shared = sharedData(mode == "hidden_entry" ? "hidden" : "");
        shared->developmentPacks = {base, root / "toolbar-reload"};
        const auto home = root / (mode + "-toolbar");
        fs::create_directory(home);
        OnboardingProfiles profiles(home);
        OnboardingProfile profile{{"Toolbar", "toolbar-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Cannot create toolbar reload checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const SessionStorage storage(home);
        auto opening = prepareSession(storage, *shared->content, profile, [&](ScriptCancellation token) {
            return createSession(*shared->content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        GameSession session;
        session.publish(opening, *shared->content);
        auto &world = *session.state();
        world.bootComplete = true;
        world.speed = 1;
        world.route = {"127.0.0.1"};
        world.connected = false;
        if (mode == "analysis_alias") world.gateway.upgrades = {"Lab Network Analyser"};
        else if (mode != "unowned") world.gateway.upgrades = {"HUD_ConnectionAnalysis", "HUD_LANView"};
        world.validate(*shared->content);
        const auto upgrades = world.gateway.upgrades;
        Desktop desktop(*renderer, *shared, session, world, 0, Desktop::Entry::Restored);
        desktop.start(0);
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario(mode, desktop, *shared, 0, {
            {"raise", {String}, Nil, [&](Args a) -> ScriptValue {
                desktop.buttons().bringToFront(Test::Scenario::text(a[0]));
                return {};
            }},
            {"layer", {String}, Integer, [&](Args a) {
                const auto controls = desktop.buttons().drawing();
                const auto found = std::ranges::find_if(controls, [&](const auto &item) {
                    return item.button->id() == Test::Scenario::text(a[0]);
                });
                require(found != controls.end(), "Missing toolbar layer control");
                return std::int64_t(found - controls.begin());
            }},
        });
        require(world.gateway.upgrades == upgrades, "Toolbar policy changed installed upgrades");
    }
    require(snapshot(root / "active") == original, "Toolbar changed profile/session storage");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get())
              << '\n';
    std::cout << "Lua toolbar motion, selected image swaps, catalogs, requests and ownership passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        const auto path = [](const char *x) {
            std::string_view s(x);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
