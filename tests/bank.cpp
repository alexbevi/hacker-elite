// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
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
            throw std::runtime_error("Missing bank control: " + std::string(id));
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
    const auto color = [&](SDL_Surface *surface, int x, int y) {
        Uint8 r, g, b, a;
        check(SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a));
        return std::array{r, g, b};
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
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en",
                            1024, 768);
        const auto owner = model.findHost(model.account.bank)->owner;
        constexpr std::uint32_t start = 0xffffff00U;
        BankMenu menu(shared->data, *shared->content, "en", shared->assets->fonts, buttons, messages,
                      *shared->resources, owner, start);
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
        const auto label =
            shared->content->catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title");
        require(messages.show(label, label, start + 1001), "Cannot prepare foreign bank modal");
        buttons.activate("bank_option0");
        require(!menu.takeRequest(), "Shared modal allowed bank navigation");
        messages.close();
        buttons.activate("bank_icon0");
        buttons.activate("bank_option1");
        require(menu.takeRequest() == "account" && !menu.takeRequest(),
                "Pending bank action was overwritten");
        const auto retained = buttons.get("bank_option0");
        buttons.remove(retained);
        const auto foreign = buttons.add("bank_option0", {1, 1, 2, 2});
        menu.update(start + 1002);
        require(menu.takeError() && !menu.takeError() && messages.visible() && !menu.animating(),
                "Lost bank registration did not fail once");
        buttons.activate("bank_icon0");
        require(!menu.takeRequest(), "Failed menu emitted navigation");
        messages.close();
        require(messages.show(label, label, start + 1003), "Cannot replace bank failure dialog");
        const auto foreignDialog = buttons.get("msgbox_title");
        menu.cancel();
        require(buttons.contains(foreign) && buttons.contains(foreignDialog) && messages.visible() &&
                    !buttons.get("bank_icon0"),
                "Bank cancellation removed foreign controls or dialog");
    }
    for (const auto locale : {"en", "en-xa"}) {
        auto shared = sharedData({}, locale);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        const auto bank = model.account.bank;
        model.route = {"127.0.0.1", "234.773.0.666"};
        model.connected = true;
        model.savedRoute = model.route;
        const auto saved = model.savedRoute;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        const bool expanded = locale == std::string_view("en-xa");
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
                        !desktop.messages().visible(),
                    "Bank replacement retained its old message or removed the "
                    "replacement page");
        }
        for (unsigned i = 1; i < 5; ++i) {
            const auto b = desktop.buttons().get("bank_option" + std::to_string(i));
            require(b && b->bounds.x == 140 && b->bounds.y == 125 + static_cast<int>(i) * 30,
                    "Bank menu movement geometry differs");
            click(desktop, i % 2 ? "bank_icon" + std::to_string(i) : "bank_option" + std::to_string(i),
                  ready + 1 + i);
            require(desktop.messages().visible() && desktop.buttons().get("bank_maintitle") == title &&
                        model.connected,
                    "Unsupported bank choice fabricated success or retired the menu");
            if (locale == std::string_view("en"))
                require(desktop.buttons().get("msgbox_title")->caption == "Bank page unavailable",
                        "Account completion did not grant bank-scoped availability");
            desktop.messages().close();
        }
        click(desktop, "bank_option0", ready + 20);
        if (auto why = desktop.takeError())
            throw std::runtime_error("Account page preparation [" + std::string(locale) + "]: " + *why);
        require(!desktop.buttons().get("bank_maintitle") && desktop.buttons().get("accountscreen_close") &&
                    desktop.buttons().get("finance_title") == local && model.connected,
                "View Account did not replace only the bank remote");
        require(desktop.buttons().get("accountscreen_accountname")->caption ==
                        shared->content
                            ->format("org.hackerelite.base:desktop.bank-account", locale,
                                     "org.hackerelite.base:desktop.bank.account.owner",
                                     {{"owner", model.profile.registration.name}})
                            .message.text &&
                    desktop.buttons().get("accountscreen_accountnumber")->bounds.x == 190 &&
                    desktop.buttons().get("accountscreen_accountname")->bounds.w == 200,
                "Account page confused human owner, number or native bounds");
        const auto expected = [&](std::string key, std::string arg, std::int64_t value) {
            return shared->content
                ->format("org.hackerelite.base:desktop.bank-account", locale,
                         "org.hackerelite.base:desktop.bank.account." + key, {{std::move(arg), value}})
                .message.text;
        };
        require(desktop.buttons().get("accountscreen_balance")->caption ==
                        expected("balance", "balance", model.account.balance) &&
                    desktop.buttons().get("accountscreen_loanrate")->caption == expected("apr", "rate", 20),
                "Account page did not poll at creation");
        const auto balance = desktop.buttons().get("accountscreen_balance");
        const auto baseline = balance->caption;
        const auto firstSecond = (ready + 20) / 1000;
        model.account.balance = -2147483647;
        desktop.update(firstSecond * 1000 + 5999);
        require(balance->caption == baseline, "Account polled at the inclusive five-second boundary");
        model.speed = 0;
        desktop.update(firstSecond * 1000 + 6000);
        require(balance->caption == baseline, "Pause advanced the bank account poll");
        model.speed = 1;
        desktop.update(firstSecond * 1000 + 6000);
        require(balance->caption == expected("balance", "balance", model.account.balance),
                "Account missed strict poll");
        ready = firstSecond * 1000 + 6000;
        for (const auto [loan, rate] : std::array<std::pair<std::int32_t, int>, 8>{{{0, 20},
                                                                                    {3000, 20},
                                                                                    {3001, 40},
                                                                                    {7000, 40},
                                                                                    {7001, 70},
                                                                                    {10000, 70},
                                                                                    {10001, 100},
                                                                                    {2147483647, 100}}}) {
            model.account.loan = loan;
            ready += 6000;
            desktop.update(ready);
            require(desktop.buttons().get("accountscreen_loan")->caption == expected("loan", "loan", loan) &&
                        desktop.buttons().get("accountscreen_loanrate")->caption ==
                            expected("apr", "rate", rate),
                    "Account loan/APR threshold differs");
        }
        SDL_Event blockedEscape{};
        blockedEscape.type = SDL_EVENT_KEY_DOWN;
        blockedEscape.key.key = SDLK_ESCAPE;
        desktop.messages().show(
            shared->content->catalogs().lookup(locale, "org.hackerelite.base:desktop.bank.unavailable.title"),
            shared->content->catalogs().lookup(locale, "org.hackerelite.base:desktop.bank.unavailable.body"),
            ready);
        desktop.event(blockedEscape, ready);
        require(bool(desktop.buttons().get("accountscreen_close")), "Escape routed through an active dialog");
        desktop.messages().close();
        const auto overview = desktop.buttons().get("accountscreen_maintitle");
        auto accountFrame = frame(desktop);
        const auto accountBackground = color(accountFrame.get(), 20, 60);
        bool accountInk = false;
        for (int y = 60; y < 85; ++y)
            for (int x = 80; x < 430; ++x)
                accountInk = accountInk || color(accountFrame.get(), x, y) != accountBackground;
        require(accountInk, "Desktop cleared the prepared account view");
        if (locale == std::string_view("en"))
            click(desktop, "accountscreen_close", ++ready);
        else {
            SDL_Event e{};
            e.type = SDL_EVENT_KEY_DOWN;
            e.key.key = SDLK_ESCAPE;
            desktop.event(e, ++ready);
        }
        require(!desktop.buttons().contains(overview) && desktop.buttons().get("bank_maintitle") &&
                    desktop.buttons().get("finance_title") == local && model.connected,
                "OK/Escape lost the account grant or local pane");
        desktop.update(ready + 1000);
        ready += 1000;
        title = desktop.buttons().get("bank_maintitle");
        auto painted = frame(desktop);
        const auto background = color(painted.get(), 20, 60);
        bool ink = false;
        for (int y = 60; y < 85; ++y)
            for (int x = 80; x < 430; ++x)
                ink = ink || color(painted.get(), x, y) != background;
        require(ink, "Desktop cleared the bank view after its preparation draw");
        click(desktop, "finance_title", ready + 100);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().get("bank_maintitle") == title,
                "Local close retired bank remote");
        click(desktop, "worldmap_smallmap", ready + 101);
        click(desktop, "worldmap_connect", ready + 102);
        require(!model.connected && !desktop.buttons().get("bank_maintitle"),
                "Disconnection retained the bank page");
        require(snapshot(root / "active") == files, "Read-only bank navigation wrote session/profile files");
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
    for (const auto variant : {"bad-title", "bad-label", "bad-tooltip", "custom", "dial-error",
                               "connect-error", "wrong-mode", "suppress", "feature", "conflict"}) {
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
        if (std::string_view(variant) == "suppress") {
            require(!desktop.buttons().get("dialler.number") && !desktop.messages().visible() &&
                        desktop.buttons().contains(remote),
                    "Silent account navigation fell back");
        } else if (std::string_view(variant) == "dial-error" || std::string_view(variant) == "feature") {
            require(!desktop.buttons().get("dialler.number") && desktop.messages().visible() &&
                        desktop.takeError() && desktop.buttons().contains(remote),
                    "Failed account dial published its attempt");
        } else {
            const auto ready = finish(desktop, 2000);
            const bool failed = std::string_view(variant).starts_with("bad-") ||
                                std::string_view(variant) == "connect-error" ||
                                std::string_view(variant) == "wrong-mode" ||
                                variant == std::string_view("conflict");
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
    bool rejected = false;
    try {
        auto shared = sharedData("requires");
    } catch (const std::exception &) {
        rejected = true;
    }
    require(rejected, "Account feature accepted without connection prerequisite");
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
