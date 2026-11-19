// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <array>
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
template <typename Operation> void rejects(Operation operation) {
    try { operation(); }
    catch (const std::exception &) { return; }
    throw std::runtime_error("Expected loan-terms rejection");
}
void rules(const fs::path &root, const fs::path &icu, const fs::path &base) {
    IcuData data(icu);
    const auto content = ContentSet::load({base}, &data);
    BankLoanTerms terms(content);
    for (const auto [loan, rate] : std::array<std::pair<std::int32_t, int>, 10>{{{INT32_MIN,20},{-1,20},{0,20},{3000,20},{3001,40},
            {7000,40},{7001,70},{10000,70},{10001,100},{2147483647,100}}})
        require(terms.annualRate(loan) == rate, "Default loan-rate threshold differs from native");
    const auto signedSelection = ContentSet::load({base, root / "account-signed"}, &data);
    BankLoanTerms signedTerms(signedSelection);
    require(signedTerms.annualRate(-7) == 23 && signedTerms.annualRate(INT32_MIN) == 29,
            "Selected terms did not receive the signed principal exactly");
    const auto selected = ContentSet::load({base, root / "account-custom"}, &data);
    BankLoanTerms custom(selected);
    require(custom.annualRate(3000) == 17 && custom.annualRate(3001) == 40,
            "Custom terms used default policy");
    const auto translated = ContentSet::load({base, root / "account-translation"}, &data);
    require(translated.sha256() == content.sha256(), "Account translation changed gameplay identity");
    for (const auto *name : {"feature", "requires", "schema", "signature", "module", "retired-feature", "retired-target"})
        rejects([&] {
            const auto invalid = ContentSet::load({base, root / ("account-" + std::string(name))}, &data);
            BankLoanTerms rule(invalid);
        });
    for (const auto *name : {"negative", "large", "fraction", "wrong", "host", "budget", "first-error"}) {
        const auto invalid = ContentSet::load({base, root / ("account-" + std::string(name))}, &data);
        BankLoanTerms rule(invalid);
        rejects([&] { rule.annualRate(3000); });
        rejects([&] { rule.annualRate(0); });
        require(terms.annualRate(0) == 20, "Failed replacement damaged a separate rule owner");
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    BankLoanTerms cancelled(content, token);
    require(cancelled.annualRate(0) == 20, "Prepared terms were unusable");
    token->store(true);
    rejects([&] { cancelled.annualRate(0); });
    token->store(false);
    rejects([&] { cancelled.annualRate(0); });
    token->store(true);
    rejects([&] { BankLoanTerms denied(content, token); });
    std::cout << "Host-free default/custom terms, numeric boundaries, identity and latched failures passed\n";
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
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        if (!variant.empty())
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("account-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, const ContentSet *selection = nullptr) {
        const auto &content = selection ? *selection : *shared.content;
        OnboardingProfile profile{{"Bank" + std::to_string(++serial), "bank-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create bank checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared.sessions, content, profile, [&](ScriptCancellation token) {
            return createSession(content, profile,
                                 Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345),
                                 std::move(token));
        });
        session.publish(opening, content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.speed = 1;
        model.route = {"127.0.0.1"};
        model.connected = false;
        model.links = {model.account.bank, "234.773.0.666"};
        model.validate(content);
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
    for (const auto variant : {"custom", "default-negative", "signed", "translation", "first-error", "later-error", "bad-title", "bad-tip",
                               "bad-apr", "conflict", "cancel", "foreign"}) {
        const bool conflict = variant == std::string_view("conflict"), cancel = variant == std::string_view("cancel");
        const bool foreignChange = variant == std::string_view("foreign");
        const bool defaultNegative = variant == std::string_view("default-negative");
        auto shared = sharedData(conflict || cancel || foreignChange || defaultNegative ? "" : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        if (defaultNegative || variant == std::string_view("signed")) model.account.loan = -7;
        if (variant == std::string_view("custom")) {
            require(session.bankLoanRate(3000) == 17, "Custom game-owned terms require an account view");
            const auto revision = session.revision();
            const auto accepted = encodeSessionRecord(model, *shared->content);
            const auto invalid = ContentSet::load({base, root / "account-module"}, &shared->data);
            rejects([&] { prepare(*shared, session, &invalid); });
            require(session.revision() == revision && encodeSessionRecord(*session.state(), *shared->content) == accepted &&
                        session.bankLoanRate(3000) == 17,
                    "Failed session preparation replaced live state or its selected terms");
        }
        model.route.push_back(model.account.bank);
        model.connected = true;
        const auto files = snapshot(root / "active");
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en", 768, true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(), "en", 1024, 768);
        auto foreign = buttons.add(conflict ? "accountscreen_subtitle" : "unrelated", {1, 700, 2, 2});
        auto token = std::make_shared<std::atomic_bool>(cancel);
        std::unique_ptr<BankAccountPage> account;
        bool rejected = false;
        std::string failure;
        try {
            account = std::make_unique<BankAccountPage>(shared->data, *shared->content, "en", shared->assets->fonts,
                                                        buttons, messages, session, 1000, false, token);
        } catch (const std::exception &error) { rejected = true; failure = error.what(); }
        const bool failing = conflict || cancel || variant == std::string_view("first-error") ||
            variant == std::string_view("bad-title") || variant == std::string_view("bad-tip") ||
            variant == std::string_view("bad-apr");
        if (rejected != failing)
            throw std::runtime_error("Account preparation " + std::string(variant) + ": " +
                                     (rejected ? failure : "unexpected success"));
        require(buttons.contains(foreign), "Account preparation removed a foreign control");
        if (!failing) {
            BankAccountView view(*renderer, shared->assets->fonts, shared->assets->theme);
            view.draw(*account);
            check(SDL_RenderPresent(renderer.get()));
            if (variant == std::string_view("custom"))
                require(buttons.get("accountscreen_loanrate")->caption == "(17% apr)",
                        "Custom terms did not reach the unchanged C++ view");
            if (defaultNegative || variant == std::string_view("signed"))
                require(buttons.get("accountscreen_loan")->caption == "-7" &&
                    buttons.get("accountscreen_loanrate")->caption == (defaultNegative ? "(20% apr)" : "(23% apr)"),
                    "Negative principal or selected APR did not reach the account page");
            if (variant == std::string_view("translation"))
                require(buttons.get("accountscreen_subtitle")->caption == "Custom account" &&
                            buttons.get("accountscreen_loanrate")->caption == "20%",
                        "Translation resolution depended on the retired UI provider");
            const auto old = buttons.get("accountscreen_balance")->caption;
            model.account.balance = 777;
            model.account.loan = 7001;
            std::shared_ptr<Button> replacement;
            if (foreignChange) {
                buttons.remove(buttons.get("accountscreen_loan"));
                replacement = buttons.add("accountscreen_loan", {1, 700, 2, 2});
            }
            account->update(7000);
            if (variant == std::string_view("later-error") || foreignChange) {
                require(buttons.get("accountscreen_balance")->caption == old && account->takeError() && messages.visible(),
                        "Failed account poll published its attempt");
                messages.close();
                model.account.loan = 0;
                account->update(13000);
                require(buttons.get("accountscreen_balance")->caption == old && !account->takeError(),
                        "Failed account page retried");
                account->escape();
                require(!account->takeMenuRequest(), "Failed account page leaked close intent");
                if (!foreignChange) rejects([&] { session.bankLoanRate(0); });
            } else {
                require(buttons.get("accountscreen_balance")->caption == "777", "Account poll did not publish snapshot");
                account->setEventTime(7001);
                account->escape();
                require(account->takeMenuRequest(), "C++ close intent was not delivered");
            }
            auto retired = buttons.get("accountscreen_close");
            account->cancel();
            require(!buttons.contains(retired) && buttons.contains(foreign) && !messages.visible(),
                    "Account cancellation retired foreign ownership or retained its dialog");
            if (replacement) require(buttons.contains(replacement), "Cancellation removed a replacement control");
            if (variant != std::string_view("later-error"))
                require(session.bankLoanRate(3000) == (variant == std::string_view("custom") ? 17 : variant == std::string_view("signed") ? 29 : 20),
                        "Closing an account view cancelled its game-owned terms");
        } else
            require(!buttons.get("accountscreen_close") && !messages.visible(), "Failed preparation published controls/dialog");
        require(snapshot(root / "active") == files, "Read-only account page changed storage");
    }
    // Failed account preparation preserves the accepted menu and its grant.
    for (const auto variant :
         {"bad-title", "bad-tip", "bad-apr", "first-error", "conflict"}) {
        const bool conflict = variant == std::string_view("conflict");
        auto shared = sharedData(conflict ? "" : variant);
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_finance", 1001);
        click(desktop, "finance_account 0", 1002);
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
                "Failed account preparation replaced the menu/connection");
        require(desktop.messages().visible() && desktop.takeError(), "Failed account preparation did not report failure");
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
        rules(path(argv[1]), path(argv[2]), path(argv[3]));
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Bank account contract: " << e.what() << '\n';
        return 1;
    }
}
