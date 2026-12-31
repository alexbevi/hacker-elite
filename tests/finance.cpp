// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/view_tooltip.h"
#include "desktop_arrival_sounds.h"
#include "inspection_scenario.h"
#include "game/session_creation.h"
#include "game/company_world.h"
#include "game/player_financial.h"
#include "loan_interest_fixture.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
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
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Finance", 1024, 768, 0),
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
        if (variant == "reload")
            args.insert(args.end(), {"--pack", utf8(root / "alternate-finance"), "--dev-pack", utf8(base)});
        if (variant == "selected")
            args.insert(args.end(), {"--pack", utf8(root / "finance-world"), "--pack", utf8(root / "finance-selected"),
                                     "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        shared->locale = std::move(locale);
        if (variant == "world" || variant == "capacity" || variant == "preview" || variant == "total" || variant == "rebind" || variant == "localized" ||
            variant == "projected" || variant == "connection-denied" || variant == "permission-error" ||
            variant == "permission-denied") {
            std::vector<fs::path> packs{base, root / "finance-world"};
            if (variant == "preview") packs.push_back(root / "finance-bad-total");
            if (variant == "total")
                packs.push_back(root / "finance-total");
            if (variant == "rebind")
                packs.push_back(root / "finance-rebind");
            if (variant == "permission-error" || variant == "permission-denied" ||
                variant == "connection-denied")
                packs.push_back(root / ("finance-" + std::string(variant)));
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        } else if (!variant.empty() && variant != "reload" && variant != "selected")
            shared->content = std::make_unique<const ContentSet>(
                ContentSet::load({base, root / ("finance-" + std::string(variant))}, &shared->data));
        return shared;
    };
    unsigned serial = 0;
    const auto prepare = [&](const CatalogLoginData &shared, GameSession &session, bool rich = false) {
        OnboardingProfile profile{{"Finance" + std::to_string(++serial), "finance-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared.content)};
        require(shared.onboarding->create(profile).succeeded() && shared.onboarding->complete(profile).succeeded(),
                "Cannot create finance checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const CompanyWorldSource source{
            [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
            [&](std::string_view key) { return shared.resources->read(key); }};
        auto opening = prepareSession(
            *shared.sessions, *shared.content, profile,
            [&](ScriptCancellation token) {
                return createSession(*shared.content, profile,
                                     Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                     SessionRandom(12345), std::move(token));
            },
            {}, rich ? &source : nullptr);
        session.publish(opening, *shared.content);
        auto &model = *session.state();
        model.bootComplete = true;
        model.speed = 1;
        model.route = {"127.0.0.1"};
        model.connected = false;
        model.links = {model.account.bank, "234.773.0.666"};
        model.validate(*shared.content);
        // Settle the initial world sweep before checking UI-only state changes.
        auto sweep = rich ? session.prepareWorldUpdate() : session.prepareSecurity(SecurityEvent::Update);
        session.commitSecurity(sweep);
    };
    const auto click = [&](Desktop &desktop, std::string_view id, std::uint32_t now) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing finance control: " + std::string(id));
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
        click(desktop, "hud_finance", 1001);
    };
    const auto frame = [&](Desktop &desktop) {
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> p(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                      SDL_DestroySurface);
        check(bool(p));
        check(SDL_RenderPresent(renderer.get()));
        return p;
    };
    const Test::InspectionScenario scenario(*renderer, *window, root, "finance.lua");
    const auto play = [&](const std::string &name, Desktop &desktop, const CatalogLoginData &shared,
                          SessionState &state, std::uint32_t now) {
        using enum ScriptKind;
        using Test::Scenario::Args;
        using Test::Scenario::number;
        Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
        scenario(name, desktop, shared, now, {
            {"account", {}, Integer, [&](Args) -> std::int64_t { return state.account.number; }},
            {"bank", {}, String, [&](Args) { return state.account.bank; }},
            {"route_size", {}, Integer, [&](Args) -> std::int64_t { return state.route.size(); }},
            {"connected", {}, Boolean, [&](Args) { return state.connected; }},
            {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(state, *shared.content)); }},
            {"set_balance", {Integer}, Nil, [&](Args args) -> ScriptValue {
                state.account.balance = number(args[0]);
                return {};
            }},
            {"set_speed", {Integer}, Nil, [&](Args args) -> ScriptValue {
                state.speed = number(args[0]);
                return {};
            }},
            {"preloads", {}, Integer, [&](Args) -> std::int64_t {
                const auto cues = desktop.takeSoundCommands();
                require(std::ranges::all_of(cues, [](const auto &cue) { return std::holds_alternative<CacheSound>(cue); }),
                        "Unexpected playback during preload");
                return cues.size();
            }},
        });
    };
    for (const std::string name : {"refresh-deferred", "refresh-rejected"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session, true);
        auto &state = *session.state();
        state.account.loan = 3000;
        session.save(*shared->sessions, *shared->content);
        Desktop desktop(*renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        open(desktop);
        const auto files = snapshot(root / "active");
        std::vector<std::uint8_t> before;
        using enum ScriptKind;
        using Test::Scenario::Args;
        scenario(name == "refresh-deferred" ? "scheduled_deferred" : "scheduled_rejected", desktop, *shared, 1001, {
            {"interest_due", {}, Nil, [&](Args) -> ScriptValue {
                Test::setInterestDeadline(state, state.date - 1);
                state.worldNextUpdate = state.date - 1;
                before = encodeSessionRecord(state, *shared->content);
                return {};
            }},
            {"loan", {}, Integer, [&](Args) -> ScriptValue { return std::int64_t(state.account.loan); }},
            {"world_unchanged", {}, Boolean, [&](Args) -> ScriptValue {
                return before == encodeSessionRecord(state, *shared->content);
            }},
            {"save_unchanged", {}, Boolean, [&](Args) -> ScriptValue { return files == snapshot(root / "active"); }},
        });
    }
    const auto row = [&](Desktop &desktop) {
        auto b = desktop.buttons().get("finance_account 0");
        require(bool(b), "Finance row is absent");
        return b->caption;
    };
    for (const auto variant : {"capacity", "preview", "connection-denied", "projected", "localized", "world", "total", "rebind", "selected",
                               "permission-error", "permission-denied"}) {
        auto shared = sharedData(variant, std::string_view(variant) == "localized" ? "fr" : "en");
        GameSession session;
        prepare(*shared, session, true);
        auto &initial = *session.state();
        const FinancialAccountReference starting{initial.account.bank, initial.account.number};
        auto &banks = initial.financial->banks;
        const auto other =
            std::ranges::find_if(banks, [&](const auto &b) { return b.host != starting.bank; })->host;
        const FinancialAccountReference first{starting.bank, -17}, last{other, -17};
        const auto addAccount = [&](const FinancialAccountReference &ref, int balance) {
            auto &bank = *std::ranges::find(banks, ref.bank, &SessionFinancialBank::host);
            const auto cursor = bank.accounts.previousNumber();
            auto values = FinancialBank::restore(bank.accounts.entries(), 0);
            values.insert({ref.number, PlayerFinancialAccount{balance, 7200, {}}});
            bank.accounts = FinancialBank::restore(values.entries(), cursor);
            auto &records =
                std::ranges::find(initial.companyWorld->computers, ref.bank, &SessionComputer::address)
                    ->records;
            records.insertSorted({{"Name", std::to_string(ref.number)},
                                  {"Account Number", std::to_string(ref.number)},
                                  {"Password", "finance-owned-private-marker"},
                                  {"Security", "3"}},
                                 "Name");
        };
        addAccount(first, 50);
        addAccount(last, 700);
        std::vector references{first, starting, last};
        if (std::string_view(variant) == "capacity") {
            for (int i = 3; i < 256; ++i) {
                const auto bank = std::ranges::find_if(banks, [](const auto &bank) {
                    return bank.accounts.entries().size() < FinancialBank::maxAccounts;
                });
                require(bank != banks.end(), "No space for the account fixture");
                references.push_back({bank->host, -1000 - i});
                addAccount(references.back(), 1);
            }
        }
        initial.financial->playerAccounts = references;
        if (std::string_view(variant) == "projected") {
            auto &records =
                std::ranges::find(initial.companyWorld->computers, starting.bank, &SessionComputer::address)
                    ->records;
            for (const auto &reference : {first, starting}) {
                const auto id = records.first("Account Number", std::to_string(reference.number))->id;
                require(records.setField(id, "Name", initial.profile.registration.name),
                        "Cannot capture projected owner names");
            }
        }
        initial.validate(*shared->content);
        session.save(*shared->sessions, *shared->content);
        const auto profile = initial.profile;
        auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(restored, *shared->content);
        auto &model = *session.state();
        require(model.financial->playerAccounts == references,
                "Opening reordered additional Player accounts");
        if (std::string_view(variant) == "selected") {
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            play("selected_form", desktop, *shared, model, 1001);
            require(model.account.bank == last.bank && model.account.number == last.number &&
                        model.account.balance == 700 && !session.remotePrincipal(),
                    "Selected Finance form lost the checked account action");
            continue;
        }
        if (std::string_view(variant) == "capacity") {
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            play("capacity", desktop, *shared, model, 1001);
            continue;
        }
        if (std::string_view(variant) == "preview") {
            Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
            open(desktop);
            const auto before = encodeSessionRecord(model, *shared->content);
            play("rejected", desktop, *shared, model, 1001);
            require(encodeSessionRecord(model, *shared->content) == before, "Failed preview changed the account");
            continue;
        }
        if (std::string_view(variant) == "permission-error" ||
            std::string_view(variant) == "permission-denied") {
            const auto before = encodeSessionRecord(model, *shared->content);
            const auto files = snapshot(root / "active");
            if (std::string_view(variant) == "permission-error") {
                bool failed = false;
                try {
                    (void)session.prepareBankConnection(first, *shared->content);
                } catch (const std::exception &) {
                    failed = true;
                }
                require(failed && encodeSessionRecord(model, *shared->content) == before &&
                            snapshot(root / "active") == files && !session.remotePrincipal(),
                        "Failed Finance permission prepared a live connection or identity");
            } else {
                auto denied = session.prepareBankConnection(first, *shared->content);
                const auto *identity = denied.bankIdentity();
                require(identity && !identity->readAccount && !identity->manageAccount &&
                            !identity->readStatement &&
                            encodeSessionRecord(model, *shared->content) == before &&
                            !session.remotePrincipal(),
                        "Selected Finance denial became a default permission or early identity");
                session.commitConnection(denied);
                require(session.remotePrincipal() && !session.remoteBankAccount(),
                        "Denied Finance identity gained an account read");
            }
            continue;
        }
        if (std::string_view(variant) == "rebind") {
            auto sameBank = session.prepareCurrentAccount(first);
            session.commitSecurity(sameBank);
            const auto before = encodeSessionRecord(model, *shared->content);
            const auto files = snapshot(root / "active");
            bool failed = false;
            try {
                (void)session.prepareCurrentAccount(last);
            } catch (const std::exception &) {
                failed = true;
            }
            require(failed && encodeSessionRecord(model, *shared->content) == before &&
                        snapshot(root / "active") == files,
                    "Failed selected security rebind published account ownership or wrote files");
            failed = false;
            try {
                (void)session.prepareCurrentAccount(last);
            } catch (const std::exception &) {
                failed = true;
            }
            require(failed, "Failed security rebind fell back or retried through a retired owner");
            continue;
        }
        const auto random = model.randomSeed;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1002);
        auto held = session.prepareCurrentAccount(last);
        play(std::string_view(variant) == "total" ? "custom_total" : "linked", desktop, *shared, model, 1002);
        require(model.account.bank == starting.bank && model.account.balance == 50 && model.randomSeed == random,
                "Selection changed RNG or published the wrong account");
        bool rejected = false;
        try {
            session.commitSecurity(held);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Selection did not retire an older security command");
        const auto selected = encodeSessionRecord(model, *shared->content);
        auto pending = session.prepareCurrentAccount(last);
        model.financial->banks.front().accounts =
            FinancialBank::restore(model.financial->banks.front().accounts.entries(), 123);
        bool stale = false;
        try {
            session.commitSecurity(pending);
        } catch (const std::exception &) {
            stale = true;
        }
        require(stale, "Account selection accepted stale financial history");
        // Restore the captured cursor without replacing live session owners.
        auto decoded = decodeSessionRecord(selected, profile, *shared->content);
        model.financial = decoded.financial;
        play("retained", desktop, *shared, model, 1003);
        require(model.account.number == starting.number, "Selection lost the current account");
        for (unsigned tick = 1100; tick < 18000 && !desktop.buttons().get("bank_option0"); tick += 100) {
            desktop.update(tick);
            if (auto error = desktop.takeError())
                throw std::runtime_error(*error);
        }
        if (std::string_view(variant) == "connection-denied") {
            require(!model.connected && model.route == std::vector<std::string>{"127.0.0.1"} &&
                        !session.remotePrincipal() && !desktop.buttons().get("bank_option0") &&
                        desktop.buttons().get("messagescreen_subtitle") &&
                        desktop.buttons().get("messagescreen_subtitle")->caption ==
                            "External connections not permitted",
                    "Denied Finance admission did not retain the disconnected failure screen");
            continue;
        }
        require(model.connected && model.route.back() == first.bank && desktop.buttons().get("bank_option0"),
                "Account dial lost its captured reference after selection changed");
        desktop.update(18000);
        require(session.remotePrincipal() && session.remotePrincipal()->security == 3 &&
                    !session.permitsRemote(RemoteOperation::ReadRecords),
                "Finance callback lost its customer identity or fabricated bank administration");
        click(desktop, "bank_option0", 18001);
        if (auto error = desktop.takeError())
            throw std::runtime_error(*error);
        require(desktop.buttons().get("accountscreen_accountnumber") &&
                    desktop.buttons().get("accountscreen_accountnumber")->caption == "-17" &&
                    desktop.buttons().get("accountscreen_balance")->caption == "50",
                "Bank page followed current selection instead of the dialled account");
        click(desktop, "finance_account 2", 18002);
        require(
            model.account.bank == other && model.connected && model.route.back() == first.bank &&
                session.security(),
            "Different-bank selection tore down connection or left security bound to the old current bank");
        const auto notices = model.messages.size();
        Test::setInterestDeadline(model, model.date - 1);
        model.worldNextUpdate = model.date - 1;
        desktop.update(25001);
        require(model.messages.size() == notices + 3 && model.account.loan == 7619 &&
                    model.financialAccount(first)->loan == 7619 &&
                    model.financialAccount(starting)->loan == 3050 &&
                    desktop.buttons().get("accountscreen_loan")->caption == "7619",
                "Live additional-account interest lost its owners or retained bank-page consequence");
        require(desktop.buttons().get("accountscreen_accountnumber")->caption == "-17" &&
                    desktop.buttons().get("accountscreen_balance")->caption == "50",
                "Retained bank page read the newly selected account");
        if (std::string_view(variant) == "projected") {
            click(desktop, "finance_account 1", 25002);
            click(desktop, "finance_account 1", 25003);
            for (unsigned tick = 25100; tick < 40000 && desktop.buttons().get("dialler.number"); tick += 100)
                desktop.update(tick);
            desktop.update(40000);
            require(session.remotePrincipal() &&
                        session.remotePrincipal()->name == profile.registration.name &&
                        session.remoteBankAccount() && session.remoteBankAccount()->reference == first,
                    "Finance callback bypassed native first-Name lookup after owner projection");
            click(desktop, "bank_option0", 40001);
            require(
                desktop.buttons().get("accountscreen_accountnumber") &&
                    desktop.buttons().get("accountscreen_accountnumber")->caption == "-17",
                "Projected Finance identity followed its retained account key instead of native Name lookup");
            click(desktop, "finance_account 2", 40002);
        }
        const auto traced = std::ranges::find_if(model.companyWorld->computers, [](const auto &c) {
            return c.security.type == 2 && c.security.speed > 0;
        });
        require(traced != model.companyWorld->computers.end(), "Trace fixture has no monitored computer");
        auto connection = session.prepareConnection({"127.0.0.1", traced->address}, true, *shared->content);
        session.commitConnection(connection);
        auto target = session.prepareSecurity(SecurityEvent::PasswordTarget);
        session.commitSecurity(target);
        require(session.security() && session.security()->progress.tracing,
                "Trace fixture did not start tracing");
        const auto trace = *session.security();
        const auto epoch = session.remoteAccessEpoch();
        auto restoreCurrent = session.prepareCurrentAccount(starting);
        session.commitSecurity(restoreCurrent);
        require(session.security() && session.security()->progress == trace.progress &&
                    session.security()->remaining == trace.remaining && session.remoteAccessEpoch() == epoch,
                "Selection replaced trace progress or customer access lifetime");
        auto consumed = false;
        try {
            session.commitSecurity(restoreCurrent);
        } catch (const std::exception &) {
            consumed = true;
        }
        require(consumed, "Selection command published twice");
        session.save(*shared->sessions, *shared->content);
        auto saved = prepareSession(*shared->sessions, *shared->content, profile, {});
        require(saved.state()->account.bank == starting.bank &&
                    saved.state()->financial->playerAccounts == std::vector{first, starting, last},
                "Saved continuation lost selected account or ordered owners");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        const auto encoded = encodeSessionRecord(model, *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        play("poll", desktop, *shared, model, 1000);
        require(encodeSessionRecord(model, *shared->content) == encoded && snapshot(root / "active") == files,
                "Finance UI changed session/storage beyond fixture edits");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        auto &model = *session.state();
        model.speed = 0;
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        play("transitions", desktop, *shared, model, 1001);
    }
    {
        auto shared = sharedData("alternate");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        play("replacement", desktop, *shared, *session.state(), 1001);
    }
    {
        auto shared = sharedData("reload");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        play("reload", desktop, *shared, *session.state(), 1001);
    }
    {
        auto shared = sharedData({}, "fr");
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1002);
        require(desktop.buttons().get("finance_title")->caption == "FINANCIAL" && row(desktop).ends_with("3000c") &&
                    !desktop.takeError(),
                "English fallback did not prepare Finance text/numeric data");
        frame(desktop);
    }
    for (const auto name : {"bad-title", "bad-close-tip", "bad-account-tip", "bad-heading", "bad-loading"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        click(desktop, "hud_status", 1001);
        const auto accepted = desktop.buttons().get("status_title");
        click(desktop, "hud_finance", 1002);
        require(accepted && desktop.buttons().get("status_title") == accepted &&
                    !desktop.buttons().get("finance_title") && !desktop.buttons().get("finance_account 0") &&
                    desktop.messages().visible() && desktop.takeError() &&
                    encodeSessionRecord(*session.state(), *shared->content) == encoded,
                "Failed finance preparation replaced the accepted pane or published partial state");
    }
    for (const auto name : {"bad-total", "bad-number", "bad-bank", "bad-balance", "bad-positive", "bad-negative"}) {
        auto shared = sharedData(name);
        GameSession session;
        prepare(*shared, session);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        const bool delta = name == std::string_view("bad-positive") || name == std::string_view("bad-negative");
        if (delta) {
            desktop.update(1002);
            session.state()->account.balance = name == std::string_view("bad-positive") ? 3500 : 2500;
        }
        const auto acceptedRow = row(desktop);
        const auto acceptedTotal = desktop.buttons().get("finance_balance")->caption;
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        desktop.update(delta ? 7000 : 1002);
        require(desktop.messages().visible() && desktop.takeError() && row(desktop) == acceptedRow &&
                    desktop.buttons().get("finance_balance")->caption == acceptedTotal &&
                    encodeSessionRecord(*session.state(), *shared->content) == encoded,
                "Failed finance poll published a partial total/row or changed the model");
        desktop.messages().close();
        desktop.update(100000);
        click(desktop, "finance_account 0", 100001);
        require(!desktop.messages().visible() && !desktop.takeError() && row(desktop) == acceptedRow &&
                    !desktop.buttons().get("dialler.number"),
                "Failed finance owner retried a poll or delivered a late account intent");
    }
    {
        auto shared = sharedData("translation");
        GameSession session;
        prepare(*shared, session);
        const auto catalog = root / "finance-translation/locales/en.json";
        const auto original = Detail::readFile(catalog, 65536);
        {
            std::ofstream changed(catalog);
            changed << "changed after content load";
        }
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        open(desktop);
        desktop.update(1002);
        frame(desktop);
        require(desktop.buttons().get("finance_title")->caption == "Compte e\u0301" &&
                    desktop.buttons().get("finance_balance")->caption == "Disponible 3000" &&
                    row(desktop).ends_with("3000c") &&
                    ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                "Frozen finance translation changed gameplay identity or account formatting");
        click(desktop, "finance_title", 1003);
        require(!desktop.buttons().get("finance_title"), "Translated finance close lost its action identity");
        std::ofstream restored(catalog, std::ios::binary);
        restored.write(reinterpret_cast<const char *>(original.data()), static_cast<std::streamsize>(original.size()));
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
        const auto files = snapshot(root / "active");
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        consumeDesktopArrivalSounds(desktop);
        click(desktop, "okbutton 0 0 127.0.0.1", 1);
        desktop.update(1000);
        const auto remote = desktop.buttons().get("linksscreen_link 0");
        const auto foreign = desktop.buttons().add("finance_balance", {1, 700, 5, 5});
        click(desktop, "hud_finance", 1001);
        require(!desktop.buttons().get("finance_title") && desktop.buttons().contains(remote),
                "Failed finance preparation replaced shared controls");
        require(desktop.messages().visible() && desktop.takeError(), "Failed local preparation did not report failure");
        if (foreign)
            require(desktop.buttons().get("finance_balance") == foreign,
                    "Failed finance preparation removed a foreign control");
        require(encodeSessionRecord(*session.state(), *shared->content) == encoded && snapshot(root / "active") == files,
                "Finance navigation failure changed persistent state");
    }

    for (const auto name : {"retired-feature", "retired-target"}) {
        bool rejected = false;
        try {
            auto shared = sharedData(name);
        } catch (const std::exception &why) {
            rejected = true;
            const auto expected = name == std::string_view("retired-feature") ? "desktop-finance-v1"
                                  : "desktop.finance";
            require(std::string_view(why.what()).find(expected) != std::string_view::npos,
                    "Unexpected finance API/prerequisite rejection");
        }
        require(rejected, "Retired finance API accepted");
    }
    {
        auto shared = sharedData();
        GameSession session;
        prepare(*shared, session);
        ButtonManager buttons;
        buttons.enableTooltips(shared->data, shared->assets->fonts, "en",
                              selectTooltipLayout(*shared->content, "desktop", 1024, 768), true);
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        const auto makePane = [&](ScriptCancellation cancellation = {}) {
            return LocalFormPane(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Accounts{session}, [&session, cancellation] {
                    return session.state() && !(cancellation && cancellation->load());
                }, 0, "hacker-elite:finance-pane");
        };
        auto foreign = buttons.add("sibling", {1, 1, 1, 1});
        {
            auto pane = makePane();
            pane.update(1002);
            const auto accepted = buttons.get("finance_account 0")->caption;
            buttons.remove("finance_title");
            const auto replacement = buttons.add("finance_title", {0, 0, 1, 1});
            const auto encoded = encodeSessionRecord(*session.state(), *shared->content);
            buttons.activate("finance_account 0");
            require(messages.visible() && pane.takeError() && !pane.takeCommand() &&
                        buttons.get("finance_account 0")->caption == accepted &&
                        encodeSessionRecord(*session.state(), *shared->content) == encoded,
                    "Registration loss published an account intent or changed accepted state");
            const auto feedback = buttons.get("msgbox_title");
            pane.update(100000);
            require(messages.visible() && buttons.get("msgbox_title") == feedback && !pane.takeError() &&
                        buttons.get("finance_account 0")->caption == accepted && buttons.contains(replacement),
                    "Failed finance registration retried polling or feedback");
        }
        require(buttons.get("finance_title") && buttons.contains(foreign),
                "Finance teardown removed a replacement or unrelated control");
        buttons.remove("finance_title");
        require(!messages.visible() && buttons.contains(foreign) && buttons.drawing().size() == 1,
                "Finance retirement leaked owned UI or removed siblings");
        messages.show(shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.title"),
                      shared->content->catalogs().lookup("en", "hacker-elite:ui.action.failed.body"), 0);
        const auto modal = buttons.get("msgbox_title");
        {
            auto pane = makePane();
            buttons.activate("finance_account 0");
            require(!pane.takeCommand(), "Finance action crossed a shared modal");
        }
        require(buttons.get("msgbox_title") == modal && buttons.contains(foreign),
                "Finance retirement closed a foreign dialog");
        messages.close();
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        {
            auto pane = makePane(cancelled);
            const auto row = buttons.get("finance_account 0");
            cancelled->store(true);
            pane.update(100000);
            buttons.activate("finance_account 0");
            require(row->caption == "Logging on..." && !messages.visible() && !pane.takeCommand(),
                    "Cancelled finance owner delivered a late poll/action");
        }
        require(buttons.contains(foreign) && buttons.drawing().size() == 1,
                "Cancelled finance retirement retained controls");
    }
    {
        auto shared = sharedData("world");
        GameSession session;
        prepare(*shared, session, true);
        auto &initial = *session.state();
        const FinancialAccountReference current{initial.account.bank, initial.account.number};
        auto &bank = *std::ranges::find(initial.financial->banks, current.bank, &SessionFinancialBank::host);
        auto accounts = FinancialBank::restore(bank.accounts.entries(), 0);
        accounts.insert({-17, PlayerFinancialAccount{400, 200, {}}});
        bank.accounts = FinancialBank::restore(accounts.entries(), bank.accounts.previousNumber());
        auto &computer = *std::ranges::find(initial.companyWorld->computers, current.bank, &SessionComputer::address);
        computer.records.insertSorted({{"Name", "-17"}, {"Account Number", "-17"},
                                       {"Password", "finance-owned-private-marker"}, {"Security", "3"}}, "Name");
        initial.financial->playerAccounts = std::vector{FinancialAccountReference{current.bank, -17}, current};
        initial.account.balance = 1000;
        initial.account.loan = 300;
        initial.creditRating = 30;
        initial.validate(*shared->content);
        session.save(*shared->sessions, *shared->content);
        const auto profile = initial.profile;
        auto restored = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(restored, *shared->content);
        auto &model = *session.state();
        Desktop desktop(*renderer, *shared, session, model, 0, Desktop::Entry::Restored);
        open(desktop);
        click(desktop, "finance_account 1", 1002);
        for (unsigned tick = 1100; tick < 18000 && !desktop.buttons().get("bank_option0"); tick += 100)
            desktop.update(tick);
        desktop.update(18000);
        click(desktop, "bank_option0", 18001);
        click(desktop, "loan-repayment-open", 18002);
        auto amount = desktop.buttons().get("loan-repayment-amount");
        require(bool(amount) && !desktop.buttons().get("accountscreen_close"),
                "Current account did not open repayment with a different first Player link");
        click(desktop, amount->id(), 18003);
        SDL_Event input{};
        input.type = SDL_EVENT_TEXT_INPUT;
        input.text.windowID = SDL_GetWindowID(window.get());
        input.text.text = "100";
        desktop.event(input, 18004);
        click(desktop, "loan-repayment-submit", 18005);
        desktop.update(18006);
        require(!desktop.takeError() && desktop.buttons().get("loan-repayment-result") &&
                    model.account.balance == 900 && model.account.loan == 200 && model.creditRating == 31 &&
                    model.financialAccount({current.bank, -17})->loan == 200,
                "Desktop repayment failed or changed a non-current account");
        click(desktop, "loan-repayment-done", 18007);
        desktop.update(18008);
        require(desktop.buttons().get("bank_option0") && !desktop.buttons().get("loan-repayment-done"),
                "Repayment result did not return to the authenticated bank menu");
        desktop.update(18208);
        require(desktop.buttons().get("bank_option0")->bounds.x >= 0,
                "Returning bank account option did not animate into view");
        click(desktop, "bank_option0", 18209);
        if (auto error = desktop.takeError())
            throw std::runtime_error(*error);
        require(desktop.buttons().get("accountscreen_close") && desktop.buttons().get("loan-borrowing-open"),
                "Authenticated account page did not offer borrowing");
        click(desktop, "loan-borrowing-open", 18210);
        require(desktop.buttons().get("loan-borrowing-summary") &&
                    desktop.buttons().get("loan-borrowing-summary")->caption.find("3100") != std::string::npos,
                "Borrowing form did not quote current credit headroom");
        click(desktop, "loan-borrowing-amount", 18211);
        input.text.text = "3100";
        desktop.event(input, 18212);
        click(desktop, "loan-borrowing-submit", 18213);
        desktop.update(18214);
        require(!desktop.takeError() && desktop.buttons().get("loan-borrowing-result") &&
                    model.account.balance == 4000 && model.account.loan == 3300 && model.creditRating == 0 &&
                    model.financialAccount({current.bank, -17})->loan == 200,
                "Desktop borrowing failed or changed a non-current account");
        click(desktop, "loan-borrowing-done", 18215);
        desktop.update(18216);
        require(desktop.buttons().get("bank_option0") && !desktop.buttons().get("loan-borrowing-done"),
                "Borrowing result did not return to the authenticated bank menu");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "\nRenderer: " << SDL_GetRendererName(renderer.get()) << "\nFinance pane contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            throw std::runtime_error("Usage: finance-contract FIXTURES ICU BASE FONT");
        const auto path = [&](int i) {
            const std::string s = argv[i];
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(1), path(2), path(3), path(4));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
