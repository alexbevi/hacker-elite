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
                ContentSet::load({base, root / ("account-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session) {
        OnboardingProfile profile{{"Bank" + std::to_string(++serial), "bank-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create bank checkpoint");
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
            throw std::runtime_error("Missing bank control: " + std::string(id));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(window.get());
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x,
                                            &e.button.y));
        desktop.event(e, now);
    };
    for (const auto variant : {"custom", "start-error", "first-error", "advance-error", "silent", "action-error",
                               "duplicate", "feature", "requires", "conflict", "cancel"}) {
        const bool conflict = variant == std::string_view("conflict"), cancel = variant == std::string_view("cancel");
        std::unique_ptr<CatalogLoginData> shared;
        if (variant == std::string_view("requires")) {
            bool rejected = false;
            try {
                shared = sharedData(variant);
            } catch (const std::exception &) {
                rejected = true;
            }
            require(rejected, "Account feature accepted without MessageFormat");
            continue;
        }
        shared = sharedData(conflict || cancel ? "" : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.route.push_back(model.account.bank);
        model.connected = true;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto foreign = buttons.add(conflict ? "accountscreen_subtitle" : "unrelated", {1, 700, 2, 2});
        auto token = std::make_shared<std::atomic_bool>(cancel);
        std::unique_ptr<BankAccountPage> account;
        bool rejected = false;
        try {
            account = std::make_unique<BankAccountPage>(shared->data, *shared->content, "en", shared->assets->fonts,
                                                        buttons, messages, session, 1000, false, token);
        } catch (const std::exception &) {
            rejected = true;
        }
        const bool failing = conflict || cancel || variant == std::string_view("start-error") ||
                             variant == std::string_view("first-error") || variant == std::string_view("duplicate") ||
                             variant == std::string_view("feature");
        require(rejected == failing, "Account preparation result differs");
        require(buttons.contains(foreign), "Account preparation removed a foreign control");
        if (!failing) {
            BankAccountView view(*renderer, shared->assets->fonts, shared->assets->theme);
            view.draw(*account);
            check(SDL_RenderPresent(renderer.get()));
            if (variant == std::string_view("custom"))
                require(buttons.get("accountscreen_subtitle")->caption == "Custom account" &&
                            buttons.get("accountscreen_loanrate")->caption == "17%",
                        "Custom account policy/catalogs fell back");
            const auto old = buttons.get("accountscreen_balance")->caption;
            model.account.balance = 777;
            account->update(7000);
            if (variant == std::string_view("advance-error")) {
                require(buttons.get("accountscreen_balance")->caption == old && account->takeError() &&
                            messages.visible(),
                        "Failed account poll published its attempt");
                messages.close();
                account->update(13000);
                require(buttons.get("accountscreen_balance")->caption == old && !account->takeError(),
                        "Failed account provider retried");
            } else {
                require(buttons.get("accountscreen_balance")->caption == "777",
                        "Account advance did not publish snapshot");
                account->setEventTime(7001);
                account->escape();
                if (variant == std::string_view("silent"))
                    require(!account->takeMenuRequest() && !messages.visible(), "Silent account action fell back");
                else if (variant == std::string_view("action-error"))
                    require(!account->takeMenuRequest() && account->takeError() && messages.visible(),
                            "Failed close leaked intent");
                else
                    require(account->takeMenuRequest(), "Custom close intent was not delivered");
            }
            auto retired = buttons.get("accountscreen_close");
            account->cancel();
            require(!buttons.contains(retired) && buttons.contains(foreign) && !messages.visible(),
                    "Account cancellation retired foreign ownership or retained its dialog");
        } else
            require(!buttons.get("accountscreen_close") && !messages.visible(),
                    "Failed preparation published controls/dialog");
        require(snapshot(root / "active") == files, "Read-only account page changed storage");
    }
    // Failed/suppressed navigation preserves the accepted menu and its grant.
    for (const auto variant :
         {"nav-error", "nav-silent", "nav-feature", "nav-no-grant", "start-error", "first-error", "conflict"}) {
        const bool conflict = variant == std::string_view("conflict");
        auto shared = sharedData(conflict ? "" : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        if (variant == std::string_view("nav-no-grant")) {
            model.route.push_back(model.account.bank);
            model.connected = true;
        }
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        click(desktop, "finance_account 0", 1002);
        if (variant == std::string_view("nav-no-grant")) {
            require(model.connected && model.route.back() == model.account.bank &&
                        !desktop.buttons().get("dialler.number") && !desktop.buttons().get("accountscreen_close") &&
                        desktop.buttons().get("linksscreen_link 0") && desktop.messages().visible() &&
                        desktop.takeError(),
                    "Bank page host bypassed the accepted account grant");
            require(snapshot(root / "active") == files, "Rejected bank grant changed storage");
            continue;
        }
        std::uint32_t now = 1100;
        for (unsigned i = 0; i < 64 && desktop.buttons().get("dialler.number"); ++i) {
            now = 1100 + i * 110;
            desktop.update(now);
            desktop.takeSoundCommands();
        }
        desktop.update(now + 1000);
        now += 1000;
        const auto old = desktop.buttons().get("bank_maintitle");
        require(bool(old), "Navigation fixture did not reach bank menu");
        std::shared_ptr<Button> foreign;
        if (conflict)
            foreign = desktop.buttons().add("accountscreen_subtitle", {1, 700, 2, 2});
        click(desktop, "bank_option0", now + 1);
        require(desktop.buttons().get("bank_maintitle") == old && !desktop.buttons().get("accountscreen_close") &&
                    model.connected,
                "Failed/silent account navigation replaced the menu/connection");
        if (variant == std::string_view("nav-silent"))
            require(!desktop.messages().visible() && !desktop.takeError(), "Silent bank navigation fell back");
        else
            require(desktop.messages().visible() && desktop.takeError(),
                    "Failed account navigation did not report failure");
        if (foreign)
            require(desktop.buttons().contains(foreign), "Page rollback removed foreign control");
        require(snapshot(root / "active") == files, "Bank page attempt changed storage");
    }
    std::cout << "Account polling, selected rules/catalogs, rollback and lifetime contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("Usage: bank-account-contract FIXTURES ICU BASE FONT");
        const auto path = [](const char *value) {
            const std::string_view s(value);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Bank account contract: " << e.what() << '\n';
        return 1;
    }
}
