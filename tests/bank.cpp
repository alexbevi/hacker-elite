// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "financial_scenario.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Bank", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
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
                ContentSet::load({base, root / ("bank-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Bank" + std::to_string(++serial), "bank-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() &&
                    shared.onboarding->complete(profile).succeeded(),
                "Cannot create bank checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening =
            prepareSession(*shared.sessions, *shared.content, profile, [&](ScriptCancellation token) {
                return createSession(*shared.content, profile,
                                     Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                     SessionRandom(12345), std::move(token));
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
            throw std::runtime_error("Missing bank control: " + std::string(id) + ": " + desktop.takeError().value_or("no controller error"));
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
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(
            SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const auto finish = [&](Desktop &desktop, std::uint32_t start) {
        std::uint32_t now = start;
        for (unsigned i = 0; i < 64 && desktop.buttons().get("dialler.number"); ++i) {
            now = start + i * 110;
            desktop.update(now);
            (void)desktop.takeSoundCommands();
        }
        require(!desktop.buttons().get("dialler.number"),
                "Account dial did not complete within its bounded input length");
        if (desktop.buttons().get("bank_maintitle"))
            require(desktop.buttons().get("bank_option0")->bounds.x == -300 &&
                        desktop.buttons().get("bank_icon0")->bounds.x == -350,
                    "Bank menu did not start at native movement origins");
        desktop.update(now + 1000);
        return now + 1000;
    };
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        const auto &model = *session.state();
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en",
                            1024, 768);
        constexpr std::uint32_t start = 0xffffff00U;
        const auto &bank = *model.findHost(model.account.bank);
        ViewForm::Model form{"bank.customer-menu", bank.address,
                             {formatSessionText(*shared->content, shared->locale, bank.owner), false, true, true, true}, {}, start};
        ViewForm menu(*renderer, *shared, *shared->content, buttons, messages, std::move(form),
                      [](const ViewForm::Event &) {});
        menu.update(start - 1);
        require(buttons.get("bank_icon0")->bounds.x == -350, "Backward clock moved bank row");
        menu.update(start + 100);
        require(buttons.get("bank_icon0")->bounds.x == -125 && buttons.get("bank_option0")->bounds.x == -80 &&
                    buttons.get("bank_icon0")->bounds.y == 125 &&
                    buttons.get("bank_option0")->bounds.y == 120,
                "Bank movement lost native rates/truncation");
        menu.update(start + 1000);
        require(!menu.animating() && buttons.get("bank_option4")->bounds.x == 140 &&
                    buttons.get("bank_icon4")->bounds.y == 250,
                "Bank rows did not settle across clock wrap");
    }
    for (const auto locale : {"en", "fr"}) {
        auto shared = sharedData({}, locale);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        const auto bank = model.account.bank;
        auto connection = session.prepareConnection({"127.0.0.1", "234.773.0.666"}, true, *shared->content);
        session.commitConnection(connection);
        model.savedRoute = model.route;
        const auto saved = model.savedRoute;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const bool expanded = locale == std::string_view("fr");
        if (expanded) {
            click(desktop, "worldmap_smallmap", 1002);
            click(desktop, "hud_finance", 1003);
        }
        const auto beforeMap = expanded ? desktop.buttons().get("worldmap_connect")->caption : std::string{};
        const auto local = desktop.buttons().get("finance_title");
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        require(model.connected, "Desktop entry lost its connected fixture before account dial");
        click(desktop, "finance_account 0", 1004);
        require(bool(desktop.buttons().get("worldmap_largemap")) == expanded,
                "Account dial changed expanded mode before completion");
        if (expanded)
            require(desktop.buttons().get("worldmap_connect")->caption != beforeMap,
                    "Account reset left expanded map connection feedback stale");
        require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                    desktop.buttons().get("dialler.number") && desktop.buttons().contains(remote),
                "Account dial did not reset before retaining the old remote");
        const auto keypad = desktop.buttons().get("dialler.number");
        model.speed = 0;
        desktop.update(100000);
        require(desktop.buttons().get("dialler.number") == keypad && !model.connected,
                "Pause advanced account completion");
        model.speed = 1;
        model.route = {"127.0.0.1", "234.773.0.666"};
        auto ready = finish(desktop, 101000);
        require(model.connected && model.route == std::vector<std::string>{"127.0.0.1", bank} &&
                    model.savedRoute == saved && !desktop.buttons().contains(remote) &&
                    desktop.buttons().get("finance_title") == local &&
                    desktop.buttons().get("bank_maintitle") && !desktop.buttons().get("dialler.number") &&
                    !desktop.buttons().get("worldmap_largemap"),
                "Account callback lost its retained identity or independent local "
                "pane");
        auto title = desktop.buttons().get("bank_maintitle");
        require(locale != std::string_view("en") || title->caption == "Uplink",
                "Bank heading used full host name instead of company owner");
        if (locale == std::string_view("en")) {
            click(desktop, "finance_account 0", ready + 1);
            click(desktop, "bank_option4", ready + 2);
            require(desktop.messages().visible() && desktop.buttons().get("dialler.number"),
                    "Pending bank message fixture did not open");
            const auto previous = title;
            ready = finish(desktop, ready + 110);
            title = desktop.buttons().get("bank_maintitle");
            require(title && title != previous && !desktop.buttons().contains(previous) &&
                        desktop.buttons().get("finance_title") == local && !desktop.messages().visible(),
                    "Bank redial lost the Finance pane or failed to replace the previous menu and dialog");
        }
        const auto &catalogs = shared->content->catalogs();
        const auto unavailable = catalogs.lookup(locale, "hacker-elite:desktop.bank.unavailable.title");
        const auto owner = catalogs.format(locale, "hacker-elite:desktop.bank.account.owner",
                                           {{"owner", model.profile.registration.name}});
        using Test::Scenario::Args;
        using Test::Scenario::FinancialScenario;
        using Test::Scenario::number;
        using Test::Scenario::text;
        using enum ScriptKind;
        FinancialScenario(*renderer, desktop, ready, session, *shared, root)
            .run("legacy", {unavailable.message.text, owner.message.text, std::int64_t(model.account.balance), expanded}, {
                {"amount", {String, String, Integer}, String, [&](Args a) {
                    return catalogs.format(locale, "hacker-elite:desktop.bank.account." + text(a[0]),
                                           {{text(a[1]), number(a[2])}}).message.text;
                }},
                {"set_money", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                    model.account.balance = number(a[0]);
                    model.account.loan = number(a[1]);
                    return {};
                }},
                {"show_dialog", {}, Boolean, [&](Args) {
                    return desktop.messages().show(unavailable,
                        catalogs.lookup(locale, "hacker-elite:desktop.bank.unavailable.body"), ready);
                }},
            });
        require(snapshot(root / "active") == files, "Read-only bank navigation wrote session/profile files");
    }
    for (const std::string_view variant : {"navigation-custom", "navigation-invalid"}) {
        auto shared = sharedData(variant);
        GameSession session;
        prepare(*shared, session);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "finance_account 0", 1002);
        auto now = finish(desktop, 2000);
        Test::Scenario::FinancialScenario(*renderer, desktop, now, session, *shared, root)
            .run("navigation_notice", {variant == "navigation-custom"});
        require(snapshot(root / "active") == files, "Bank navigation notice wrote session/profile files");
    }
    {
        auto shared = sharedData("route");
        GameSession session;
        prepare(*shared, session);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "finance_account 0", 1002);
        auto now = finish(desktop, 2000);
        Test::Scenario::FinancialScenario(*renderer, desktop, now, session, *shared, root)
            .run("replacement_navigation", {false});
        require(snapshot(root / "active") == files, "Rejected bank navigation wrote session/profile files");
    }
    for (const bool changeAgent : {false, true}) {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "finance_account 0", 1002);
        const auto keypad = desktop.buttons().get("dialler.number");
        click(desktop, "finance_title", 1003);
        require(desktop.buttons().get("dialler.number") == keypad,
                "Local retirement cancelled the owned account dial");
        if (changeAgent)
            model.profile.registration.name += "Other";
        else
            ++model.account.number;
        finish(desktop, 2000);
        require(!model.connected && !desktop.buttons().get("bank_maintitle") && desktop.messages().visible(),
                "Changed account owner/number inherited captured authentication");
    }
    for (const auto variant : {"bad-title", "bad-label", "bad-tooltip", "custom", "conflict"}) {
        auto shared = sharedData(variant == std::string_view("conflict") ? std::string_view{} : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        std::shared_ptr<Button> foreign;
        if (variant == std::string_view("conflict"))
            foreign = desktop.buttons().add("bank_subtitle", {1, 700, 2, 2});
        click(desktop, "finance_account 0", 1002);
        {
            const auto ready = finish(desktop, 2000);
            const bool failed = std::string_view(variant).starts_with("bad-") || variant == std::string_view("conflict");
            if (failed) {
                require(!model.connected && !desktop.buttons().get("bank_maintitle") &&
                            desktop.buttons().contains(remote) && desktop.messages().visible() &&
                            desktop.takeError(),
                        "Failed bank preparation/completion published state or removed "
                        "remote");
            } else {
                require(model.connected && desktop.buttons().get("bank_maintitle"),
                        "Selected bank menu did not publish");
                if (std::string_view(variant) == "custom") {
                    require(desktop.buttons().get("bank_maintitle")->caption == "Vault: Uplink" &&
                                desktop.buttons().get("bank_option0")->caption == "My account e\u0301",
                            "Custom menu did not own its catalogs");
                    require(shared->content->sha256() == ContentSet::load({base}, &shared->data).sha256(),
                            "Bank translation changed gameplay identity");
                }
                click(desktop, "bank_option0", ready + 1);
                require(desktop.buttons().get("accountscreen_close") && !desktop.messages().visible(),
                        "C++ bank action was not delivered");
                frame(desktop);
            }
        }
        if (foreign)
            require(desktop.buttons().get("bank_subtitle") == foreign,
                    "Bank preparation removed a foreign control");
        require(snapshot(root / "active") == files, "Bank provider altered profile files");
    }
    for (const auto variant : {"retired-feature", "retired-target"}) {
        bool rejected = false;
        try {
            auto shared = sharedData(variant);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Retired bank menu contract was accepted");
    }
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get())
              << "\nAccount dial and bank menu contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("Usage: bank-contract FIXTURES ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
