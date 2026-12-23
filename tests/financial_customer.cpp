// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const std::string &why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
std::string path(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    std::unique_ptr<Resources> gameplayResources;
    GameSession session;
    FinancialAccountReference target;
    std::uint32_t now = 0;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            const std::string &name, bool restart) {
        const auto home = root / (name + "-profiles");
        fs::create_directory(home);
        const auto retail = std::getenv("HE_BANK_RETAIL");
        std::vector<std::string> args{"test",     "--login",    "macos",    path(retail ? fs::path(retail) : root),   path(data),
                                      path(base), "--profiles", path(home), "--fallback", path(font),
                                      "--pack", path(root / "no-offers")};
        if (name != "default")
            args.insert(args.end(), {"--pack", path(root / name)});
        if (name == "default" && !restart)
            args.insert(args.end(), {"--pack", path(root / "balance"), "--pack", path(root / "remit"), "--dev-pack", path(base)});
        if (name == "current") args.insert(args.end(), {"--dev-pack", path(base)});
        if (name == "deny")
            args.insert(args.end(), {"--pack", path(root / "teller"), "--dev-pack", path(base)});
        if (std::getenv("HE_BANK_TRACE"))
            Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        shared = loadCatalogLogin(argv.size(), argv.data(), 1);
        if (retail) {
            gameplayResources = std::make_unique<Resources>();
            gameplayResources->load(root, ResourceVariant::MacOS);
        }
        const auto &rules = gameplayResources ? *gameplayResources : *shared->resources;
        OnboardingProfile profile{{"Agent", "customer-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        if (restart)
            require(shared->onboarding->load("Agent", profile).succeeded(),
                    "Cannot restore customer profile");
        else {
            require(shared->onboarding->create(profile).succeeded() &&
                        shared->onboarding->complete(profile).succeeded(),
                    "Cannot create customer profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        const auto stored = restart ? shared->sessions->load(profile, *shared->content) : std::nullopt;
        const CompanyWorldSource source{
            [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
            [&](std::string_view key) { return rules.read(key); }};
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](auto token) {
                auto state =
                    createSession(*shared->content, profile, source.mask(), SessionRandom(12345), token);
                state.account.number = 50;
                state.codes.clear();
                Test::addFinancialWorld(state);
                state.account.logs.append({state.date, "unknown", "Agent", 1, 0,
                    {"hacker-elite:software.market", "hacker-elite:software.market.charge.description", {}}});
                state.financial.reset();
                state = prepareFinancialWorld(*shared->content, state, source, true, token);
                if (name == "named") {
                    const auto reference = state.financial->people.front().accounts.front();
                    auto &records = std::ranges::find(state.companyWorld->computers, reference.bank,
                                                     &SessionComputer::address)->records;
                    require(records.setField(records.first("Account Number", std::to_string(reference.number))->id,
                                             "Name", std::string(state.financialAccount(reference)->owner)),
                            "Cannot prepare renamed bank credentials");
                }
                require(state.gateway.files.insert({"Password_Breaker", 2, 2, 0, 0, 1, 4}).has_value(),
                        "Cannot install customer tool");
                if (name == "current")
                    require(state.gateway.files.insert({"Log_Deleter", 2, 1, 0, 0, 4, 3}).has_value(),
                            "Cannot install current-statement editor");
                return state;
            },
            {}, nullptr, rules.reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        require(session.state()->financial && !session.state()->financial->people.empty(),
                "Customer fixture lacks financial facts");
        target = session.state()->financial->people.front().accounts.front();
        if (name == "current") target = {session.state()->account.bank, std::int32_t(session.state()->account.number)};
        if (restart)
            require(stored && !session.state()->connected && !session.remotePrincipal() &&
                        session.tasks()->snapshot().empty() &&
                        encodeSessionRecord(*session.state(), *shared->content) == stored->record,
                    "Restoring customer world changed its record or recreated grants/tasks");
        else if (std::ranges::find(session.state()->links, target.bank) == session.state()->links.end())
            session.state()->links.push_back(target.bank);
    }
    auto record() { return encodeSessionRecord(*session.state(), *shared->content); }
};
struct Tour {
    SDL_Renderer &renderer;
    Fixture &f;
    Desktop desktop;
    Tour(SDL_Renderer &r, Fixture &value)
        : renderer(r), f(value),
          desktop(r, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored) {
        desktop.start(0);
        click("okbutton 0 0 127.0.0.1");
        wait(12);
    }
    void frame(unsigned elapsed = 110, bool errors = true) {
        desktop.update(f.now += elapsed);
        if (errors)
            if (auto e = desktop.takeError())
                throw std::runtime_error(*e);
    }
    void wait(unsigned count) {
        while (count--)
            frame();
    }
    std::shared_ptr<Button> button(std::string_view id) {
        auto b = desktop.buttons().get(id);
        require(bool(b), "Missing customer control " + std::string(id));
        return b;
    }
    void click(std::string_view id) {
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        auto b = button(id);
        float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 2.f, b->bounds.y + 2.f, &x, &y));
        for (auto type : {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event e{};
            e.type = type;
            if (type == SDL_EVENT_MOUSE_MOTION) {
                e.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                e.motion.x = x;
                e.motion.y = y;
            } else {
                e.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                e.button.button = SDL_BUTTON_LEFT;
                e.button.x = x;
                e.button.y = y;
            }
            desktop.event(e, ++f.now);
        }
    }
    void type(const std::string &text) {
        SDL_Event e{};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        e.text.text = text.c_str();
        desktop.event(e, ++f.now);
    }
    void connect() {
        const auto &links = f.session.state()->links;
        auto row = std::ranges::find(links, f.target.bank);
        require(row != links.end(), "Customer bank link missing");
        click("linksscreen_link " + std::to_string(row - links.begin()));
        for (unsigned i = 0; i < 40 && desktop.buttons().get("dialler.number"); ++i)
            frame();
        wait(12);
        require(f.session.state()->connected && f.session.state()->route.back() == f.target.bank &&
                    !f.session.remotePrincipal(),
                "Bank public connection bypassed login");
        require(button("menuscreen_maintitle")->caption ==
                    f.session.state()->findComputer(f.target.bank)->company,
                "Bank title ignored canonical Lua company");
        click("menuscreentext 2 2 " + f.target.bank);
        require(button("useridscreen_subtitle")->caption == "Log in" &&
                    button("useridscreen_name")->caption.empty(),
                "Customer UserID did not start empty");
    }
    void credentials(bool tool) {
        const auto *record = f.session.state()->findComputer(f.target.bank)->records.first(
            "Account Number", std::to_string(f.target.number));
        require(record, "Customer record missing");
        const auto name = record->fields.at("Name");
        click("useridscreen_name");
        type(name);
        if (tool) {
            click("hud_software");
            wait(6);
            click("hud_swmenu 4");
            wait(6);
            click("hud_software 0");
            const auto task = f.session.tasks()->first("Password_Breaker");
            require(bool(task), "Customer password work did not launch");
            click("useridscreen_image");
            require(f.session.security()->progress.tracing, "Customer Monitor did not trace password work");
            for (unsigned i = 0;
                 i < 5000 && button("useridscreen_code")->caption != record->fields.at("Password"); ++i)
                frame(100);
            require(button("useridscreen_code")->caption == record->fields.at("Password") &&
                        !f.session.remotePrincipal(),
                    "Customer password discovery failed or granted access early");
            if (f.session.passwordBreaker(task))
                click("passwordbreaker_close " + std::to_string(task.instance));
        } else {
            click("useridscreen_code");
            type(record->fields.at("Password"));
        }
    }
    void home() {
        click("worldmap_connect");
        click("disconnectedscreen_click 0 127.0.0.1");
        wait(12);
        require(!f.session.remoteBankAccount(), "Disconnect retained customer authority");
    }
    void key(SDL_Keycode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        event.key.key = code;
        desktop.event(event, ++f.now);
    }
    void reload(const fs::path &pack, const char *manifest) {
        fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
        key(SDLK_F5);
    }
    void capture(const std::string &name) {
        if (const auto directory = std::getenv("HE_BANK_CAPTURE")) {
            desktop.draw();
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(
                SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            check(bool(image));
            check(SDL_SaveBMP(image.get(), path(fs::path(directory) / (name + ".bmp")).c_str()));
        }
    }
};
void seedStatement(Fixture &f) {
    auto &banks = f.session.state()->financial->banks;
    auto &bank = std::ranges::find(banks, f.target.bank, &SessionFinancialBank::host)->accounts;
    auto accounts = bank.entries();
    auto &logs = std::get<OwnedFinancialAccount>(
        std::ranges::find(accounts, f.target.number, &FinancialAccount::number)->value).logs;
    std::vector<AccessLogPair> pairs;
    for (int i = 0; i < 20; ++i) {
        AccessLog entry{f.session.state()->date, "10.20.30.40", "Hidden actor", 1, 0,
                       {"Entry " + std::to_string(i), {}, {}}};
        pairs.push_back({entry, entry});
    }
    pairs[3].visible.reset(); pairs[4] = {};
    for (const auto [slot, type] : {std::pair{19, 6}, std::pair{18, 7}}) {
        auto &log = *pairs[slot].visible;
        log.type = type; log.data = {" 77.8.9.12  700 extra", "000500", "Hidden receiver"};
        pairs[slot].original = log;
    }
    pairs[17].visible->type = 6; pairs[17].visible->data[0].reset();
    pairs[17].original = pairs[17].visible;
    // Spaces fit the row but push the counterpart past the old character wrapping budget.
    pairs[19].visible->data[1] = "          000500";
    pairs[19].original = pairs[19].visible;
    pairs.push_back({{}, pairs[0].original});
    logs = AccessLogBank::restore(std::move(pairs));
    bank = FinancialBank::restore(std::move(accounts), bank.previousNumber());
}
void previewBankMenu(Tour &t, const fs::path &pack) {
    t.frame(300);
    const auto principal = *t.f.session.remotePrincipal();
    const auto before = t.f.record();
    const auto unchanged = [&] {
        const auto *current = t.f.session.remotePrincipal();
        return current && *current == principal && t.f.record() == before;
    };
    const auto original = t.button("bank_option4");
    require(original->bounds.x > -300 && original->bounds.x < 140, "Expected a moving bank menu");
    t.reload(pack, "invalid.json");
    require(t.desktop.takeError() && t.desktop.messages().visible() && t.desktop.buttons().contains(original) &&
                !t.desktop.buttons().get("partial") && unchanged(),
            "Failed reload lost the customer's controls or grant");
    t.click("msgbox_close");
    t.reload(pack, "replacement.json");
    const auto history = t.button("history");
    require(history->bounds.x >= 80 && history->bounds.x < 85 && !t.desktop.buttons().contains(original) && unchanged(),
            "Bank menu replacement restarted motion or changed the account");
    t.click("invalid");
    require(t.desktop.takeError().value_or("").find("Invalid bank menu destination") != std::string::npos &&
                t.desktop.messages().visible() && !t.desktop.buttons().get("accountscreen_close") && unchanged(),
            "A custom bank menu bypassed a denied account read");
    t.click("msgbox_close");
    t.click("history");
    t.click("logscreen_close");
    require(t.button("history") != history && unchanged(), "Statement return lost the selected menu or account");
    t.reload(pack, "original.json");
    require(t.desktop.buttons().get("bank_option4") && unchanged(), "Restoring the default menu lost authentication");
}

void previewTransfer(Tour &t, const fs::path &pack) {
    const auto before = t.f.record();
    const auto grant = *t.f.session.remotePrincipal();
    const auto old = t.button("amount_value 0 0");
    const auto set = [&](const char *id, const std::string &value) {
        t.desktop.buttons().highlight(t.button(id));
        t.key(SDLK_ESCAPE);
        t.type(value);
    };
    set("s_accno_value -1 -1", "006");
    set("t_ip_value 0 0", "10.1.2.3");
    set("t_accno_value 0 0", "+3");
    set("amount_value 0 0", "17");
    t.reload(pack, "invalid.json");
    require(t.desktop.takeError() && t.desktop.messages().visible() && t.desktop.buttons().contains(old) &&
                old->caption == "17" && !t.desktop.buttons().get("partial"),
            "Rejected transfer layout replaced live edits");
    t.click("msgbox_close");
    t.desktop.buttons().highlight(old);
    t.reload(pack, "replacement.json");
    require(!t.desktop.buttons().contains(old) && t.desktop.buttons().highlighted() == t.button("review-amount") &&
                t.button("review-source")->caption == "006" && t.button("review-destination-account")->caption == "+3" &&
                t.button("review-destination-bank")->caption == "10.1.2.3",
            "Reload lost a transfer key or focused the wrong editor");
    t.type("5");
    require(t.button("review-amount")->caption == "175", "Reload lost the text buffer");
    t.key(SDLK_TAB);
    require(t.desktop.buttons().highlighted() == t.button("review-source"), "Replacement lost its Tab order");
    t.reload(pack, "original.json");
    require(t.desktop.buttons().highlighted() == t.button("s_accno_value -1 -1") &&
                t.button("amount_value 0 0")->caption == "175" && t.f.session.remotePrincipal() &&
                *t.f.session.remotePrincipal() == grant && t.f.record() == before,
            "Restoring transfer controls changed the grant, edits or world");
}

void previewAccount(Tour &t, const fs::path &pack) {
    const auto grant = *t.f.session.remotePrincipal();
    const auto before = t.f.record();
    const auto old = t.button("accountscreen_balance");
    const auto due = (t.f.now / 1000 + 6) * 1000;
    t.frame(2500);
    t.reload(pack, "invalid.json");
    require(t.desktop.takeError() && t.desktop.messages().visible() && t.desktop.buttons().contains(old) &&
                !t.desktop.buttons().get("partial"),
            "Failed account reload replaced the live fields");
    t.click("msgbox_close");
    t.reload(pack, "replacement.json");
    auto amount = t.button("amount");
    require(!t.desktop.buttons().contains(old) && amount->caption == old->caption,
            "Account reload polled early or kept the old controls");
    t.frame(due - t.f.now - 1);
    require(amount->caption == old->caption, "Replacement changed the pending account deadline");
    t.frame(1);
    require(amount->caption == "-321", "Replacement missed the pending account update");
    t.reload(pack, "original.json");
    require(t.button("accountscreen_balance")->caption == "-321" &&
                t.button("accountscreen_accountnumber")->caption == std::to_string(t.f.target.number) &&
                t.f.session.remotePrincipal() && *t.f.session.remotePrincipal() == grant && t.f.record() == before,
            "Account reload changed the selected account, grant or world");
}

void statement(Tour &t, const std::string &name) {
    auto &f = t.f;
    const auto option = t.button("bank_option1");
    const auto before = f.record();
    t.click("bank_option1");
    if (name == "statement-denied") {
        require(!t.desktop.buttons().get("logscreen_close") && t.button("bank_option1") == option &&
                    !t.desktop.messages().visible() && f.record() == before,
                "Denied statement row retained an active callback");
        return;
    }
    if (name == "bad-statement") {
        require(t.desktop.messages().visible() && t.button("bank_option1") == option &&
                    !t.desktop.buttons().get("logscreen_close") && f.session.remotePrincipal() &&
                    f.record() == before && t.desktop.takeError().has_value(),
                "Failed statement preflight replaced its menu, authority or world");
        t.desktop.messages().close();
        return;
    }
    t.wait(2);
    require(t.button("logscreen_subtitle")->caption == "Account Statement" &&
                t.button("logscreen_maintitle")->caption == f.session.state()->findComputer(f.target.bank)->company &&
                !t.desktop.buttons().get("bank_option1") && f.record() == before,
            "Statement used a computer-log source/title or changed canonical facts");
    auto expected = before;
    if (name == "current") {
        const auto original = t.button("logscreen_log 0");
        t.key(SDLK_F5);
        require(!t.desktop.buttons().contains(original) && f.record() == before && f.session.remotePrincipal(),
                "Statement reload retained old controls or changed the account or grant");
    }
    const auto row = t.button("logscreen_log 0");
    if (name == "current") {
        require(row->caption.ends_with("From unknown : Saved purchase é") &&
                    !t.desktop.buttons().get("scrolldown logscreen_scroll"),
                "Current statement discarded its catalog recipe or fabricated raw entries");
        t.capture("current-statement");
        auto current = f.session.state()->account.logs.entries();
        AccessLog receipt{f.session.state()->date,"77.8.9.12","Hidden actor",7,91,
            {std::string("77.8.9.12 700"),std::string("500"),std::string("Hidden payer")}};
        current.push_back({{}, {}}); current.push_back({{}, SessionAccountLogValue(receipt)});
        current.push_back({SessionAccountLogValue(receipt), SessionAccountLogValue(receipt)});
        f.session.state()->account.logs = SessionAccountLogBank::restore(std::move(current));
        expected = f.record(); t.frame();
        require(t.button("logscreen_log 0")->caption.ends_with("500c deposited from IP 77.8.9.12, acc no. 700") &&
                    t.button("logscreen_log 1")->caption.empty() && t.button("logscreen_log 2")->caption.empty() &&
                    t.button("logscreen_log 3")->caption.ends_with("From unknown : Saved purchase é") &&
                    f.record() == expected,
                "Current statement lost raw receipts, physical holes, catalog recipes or immutable evidence");
        const auto original=f.session.state()->account.logs;
        t.click("hud_software"); t.wait(6); t.click("hud_swmenu 3"); t.wait(6);
        const auto program=t.button("hud_software 0")->caption; t.click("hud_software 0"); t.frame();
        const auto task=f.session.tasks()->first("Log_Deleter"); require(bool(task),"Current statement tool did not launch from HUD: "+program);
        t.click("logscreen_log 0");
        require(f.session.logDeleter(task)->slot==3 && !t.desktop.messages().visible(),
                "Current statement row did not bind its physical slot to the selected tool");
        for (unsigned i=0;i<500 && f.session.logDeleter(task)->slot!=-1;++i) t.frame();
        auto edited=original.entries(); edited.pop_back();
        require(f.session.logDeleter(task)->slot==-1 && f.session.state()->account.logs==SessionAccountLogBank::restore(edited) &&
                    t.button("logscreen_log 0")->caption.ends_with("From unknown : Saved purchase é") &&
                    f.session.remotePrincipal() && f.session.state()->route.back()==f.target.bank,
                "Current statement did not refresh paired deletion or retain catalog text/customer authority");
        SDL_Event drop{}; drop.type=SDL_EVENT_MOUSE_BUTTON_UP;
        drop.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&t.renderer)); drop.button.button=SDL_BUTTON_RIGHT;
        t.desktop.event(drop,++f.now);
        t.click("logdeleter_close "+std::to_string(task.instance));
        require(!f.session.logDeleter(task),"Current statement tool did not retire after drop/Close");
        f.session.state()->account.logs = {}; expected = f.record(); t.frame();
        require(row->caption.empty(), "Current statement cached deleted fixture recipes");
    } else {
        require(row->caption.ends_with("000500c transfered to IP 77.8.9.12, acc no. 700") &&
                    row->caption.find("Hidden") == row->caption.npos &&
                    t.button("logscreen_log 1")->caption.ends_with("000500c deposited from IP 77.8.9.12, acc no. 700") &&
                    t.button("logscreen_log 2")->caption.ends_with("Invalid TransferTO log") &&
                    t.desktop.buttons().get("scrolldown logscreen_scroll"),
                "Statement lost raw transfer text, exposed hidden identity or read computer logs");
        t.desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> actual(
            SDL_RenderReadPixels(&t.renderer, nullptr), SDL_DestroySurface);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> expectedText(
            SDL_CreateSurface(310, 14, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
        check(bool(actual) && bool(expectedText));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> expectedRenderer(
            SDL_CreateSoftwareRenderer(expectedText.get()), SDL_DestroyRenderer);
        check(bool(expectedRenderer));
        check(SDL_SetRenderDrawColor(expectedRenderer.get(), 0, 0, 0, 255));
        check(SDL_RenderClear(expectedRenderer.get()));
        const auto foreground = f.shared->assets->theme.color("DefaultText").rgb();
        TextRenderer text(*expectedRenderer, f.shared->assets->fonts.cascade(FontRole::Small));
        text.drawLegacy("          000500c transfered to IP 77.8.9.12, acc no. 700", 10, 10, foreground);
        check(SDL_FlushRenderer(expectedRenderer.get()));
        unsigned checked = 0;
        for (int y = 0; y < 14; ++y) for (int x = 0; x < 310; ++x) {
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(expectedText.get(), x, y, &r, &g, &b, &a));
            if (r != foreground.r || g != foreground.g || b != foreground.b) continue;
            check(SDL_ReadSurfacePixel(actual.get(), 105+x, row->bounds.y+y, &r, &g, &b, &a));
            require(r == foreground.r && g == foreground.g && b == foreground.b,
                    "Statement wrapped or lost a visible single-line description glyph");
            ++checked;
        }
        require(checked > 0, "Statement pixel check did not cover any glyphs");
        t.capture(name + "-statement");
        t.click("scrolldown logscreen_scroll");
        require(row->caption.ends_with("000500c deposited from IP 77.8.9.12, acc no. 700"),
                "Statement scroll did not follow physical account slots");
    }
    t.click("logscreen_close"); t.wait(12);
    require(t.desktop.buttons().get("bank_option1") && f.session.remotePrincipal() &&
                f.session.state()->connected && f.session.state()->route.back() == f.target.bank && f.record() == expected,
            "Statement close lost same-bank authentication, menu or world integrity");
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         bool restart) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Customer accounts", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto cases = restart ? std::vector<std::string>{"default", "custom", "named"}
                               : std::vector<std::string>{"default", "custom",   "deny",       "limited",
                                                          "allow",   "bad-menu", "bad-account", "statement-only",
                                                          "statement-denied", "bad-statement", "current", "named"};
    unsigned checked = 0;
    for (const auto &name : cases) {
        if (const auto selected = std::getenv("HE_BANK_SCENARIO"); selected && name != selected) continue;
        ++checked;
        stage = name;
        Fixture f(root, data, base, font, name, restart);
        if (!restart && name != "current") seedStatement(f);
        const auto finance = f.session.state()->account;
        const auto initial = *f.session.state();
        Tour t(*renderer, f);
        t.connect();
        if (!restart && name == "default") {
            t.click("useridscreen_name");
            t.type("Not an account");
            t.click("useridscreen_code");
            t.type("wrong");
            t.click("useridscreen_proceed");
            t.wait(12);
            require(!f.session.remotePrincipal() &&
                        t.button("useridscreen_message")->caption == "Invalid Name or Code",
                    "Wrong customer credentials bypassed denial");
            // Reopen the same bank through the public entry to start a fresh form.
            t.home();
            t.connect();
        }
        t.credentials(!restart && (name == "default" || name == "custom" || name == "named"));
        auto userid = t.button("useridscreen_name");
        t.click("useridscreen_proceed");
        if (name == "bad-menu") {
            require(t.desktop.messages().visible() && !f.session.remotePrincipal() &&
                        t.button("useridscreen_name") == userid && !t.desktop.buttons().get("bank_option0"),
                    "Failed menu preflight published a customer grant or replaced UserID");
            require(t.desktop.takeError().has_value(), "Menu preflight failure lost diagnostics");
            continue;
        }
        require(f.session.remotePrincipal() &&
                    f.session.remotePrincipal()->name == f.session.state()->findComputer(f.target.bank)->records.first(
                        "Account Number", std::to_string(f.target.number))->fields.at("Name"),
                "Customer menu has the wrong stored login name");
        if (name == "deny") previewBankMenu(t, root / "teller");
        t.wait(12);
        if (name == "default") {
            const auto before = f.record();
            t.click("bank_option2");
            require(t.button("dialogscreen_subtitle")->caption == "Transfer money" &&
                        t.button("s_accno_value -1 -1")->caption == std::to_string(f.target.number) && f.record() == before,
                    "Management transfer entry lost numeric source or changed world values");
            if (!restart) previewTransfer(t, root / "remit");
            t.click("cancel 3 -1 " + f.target.bank); t.wait(12);
            require(t.desktop.buttons().get("bank_option2") && f.session.remotePrincipal() && f.record() == before,
                    "Transfer cancellation lost management authority or changed the world");
        }
        auto option = t.button("bank_option0");
        if (name == "statement-only" || name == "current") {
            if (name == "statement-only") require(!f.session.remoteBankAccount(), "Statement permission granted Read Account");
            statement(t, name); t.home(); continue;
        }
        if (name == "deny" || name == "limited") {
            const auto before = f.record();
            t.click("bank_option0");
            require(!t.desktop.buttons().get("accountscreen_accountname") && f.record() == before,
                    "Denied customer row retained an active callback");
            t.capture(name + "-menu");
            if (name == "deny") {
                t.click("bank_option4");
                t.wait(12);
                require(t.desktop.buttons().get("menuscreentext 2 2 " + f.target.bank) &&
                            f.session.remotePrincipal(),
                        "Read denial prevented Done or revoked same-bank authentication");
            }
            t.home();
            continue;
        }
        const auto beforeView = f.record();
        t.click("bank_option0");
        if (name == "bad-account") {
            require(t.desktop.messages().visible() && t.button("bank_option0") == option &&
                        f.session.remoteBankAccount() && f.record() == beforeView,
                    "Failed account preflight replaced menu, account authority or world");
            require(t.desktop.takeError().has_value(), "Account preflight failure lost diagnostics");
            t.desktop.messages().close();
            t.click("bank_option4");
            t.wait(12);
            require(bool(t.desktop.buttons().get("menuscreen_maintitle")),
                    "Failed account preflight poisoned later navigation");
            t.home();
            continue;
        }
        const auto account = f.session.remoteBankAccount();
        require(account.has_value(), "Customer view lost its account");
        require(t.button("accountscreen_accountname")->caption == account->owner &&
                    t.button("accountscreen_accountnumber")->caption == std::to_string(f.target.number) &&
                    t.button("accountscreen_balance")->caption == std::to_string(account->balance) &&
                    t.button("accountscreen_loan")->caption == std::to_string(account->loan) &&
                    f.session.state()->account == finance,
                "Customer view displayed Finance or changed its current money owner");
        t.capture(name + "-account");
        if (!restart) {
            auto &banks = f.session.state()->financial->banks;
            auto &bank = std::ranges::find(banks, f.target.bank, &SessionFinancialBank::host)->accounts;
            auto entries = bank.entries();
            auto &owned = std::get<OwnedFinancialAccount>(
                std::ranges::find(entries, f.target.number, &FinancialAccount::number)->value);
            owned.balance = -321;
            owned.loan = 7001;
            bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
            if (name == "default") previewAccount(t, root / "balance");
            else t.frame(6100);
            auto close = t.button("accountscreen_close");
            require(t.button("accountscreen_balance")->caption == "-321" &&
                        t.button("accountscreen_loan")->caption == "7001" &&
                        t.button("accountscreen_loanrate")->caption == "(70% apr)",
                    "Customer polling did not observe canonical signed values and selected APR");
            auto &negativeBank = std::ranges::find(f.session.state()->financial->banks, f.target.bank,
                                                  &SessionFinancialBank::host)->accounts;
            auto negativeEntries = negativeBank.entries();
            std::get<OwnedFinancialAccount>(std::ranges::find(negativeEntries, f.target.number,
                &FinancialAccount::number)->value).loan = INT32_MIN;
            negativeBank = FinancialBank::restore(std::move(negativeEntries), negativeBank.previousNumber());
            if (name == "default") {
                const auto due = (f.now / 1000 + 2) * 1000;
                t.frame(due - f.now - 1);
                require(t.button("accountscreen_loan")->caption == "7001", "Custom interval expired early");
                t.frame(1);
            } else t.frame(6100);
            require(t.button("accountscreen_loan")->caption == "-2147483648" &&
                    t.button("accountscreen_loanrate")->caption == "(20% apr)" &&
                    f.session.state()->account == finance,
                    "Negative customer loan failed APR polling or changed the Finance account");
            t.click("accountscreen_close");
            t.wait(12);
            require(t.desktop.buttons().get("bank_option0") &&
                        !t.desktop.buttons().get("accountscreen_close"),
                    "Account OK did not return to the current management menu");
            statement(t, name);
            t.click("bank_option4");
            t.wait(12);
            require(f.session.remotePrincipal() && t.desktop.buttons().get("menuscreen_maintitle"),
                    "Done replaced the connection or lost its native authentication lifetime");
            t.home();
            const auto after = f.record();
            {
                ButtonManager::Replacement old(t.desktop.buttons(), {});
                const std::array retired{close, option};
                old.attach(retired);
                old.commit();
            }
            t.desktop.buttons().activate("accountscreen_close");
            t.desktop.buttons().activate("bank_option0");
            t.frame();
            require(!f.session.state()->connected && !t.desktop.buttons().get("accountscreen_accountname") &&
                        f.record() == after,
                    "Retired customer callbacks acted on a disconnected page");
            t.desktop.buttons().remove("accountscreen_close");
            t.desktop.buttons().remove("bank_option0");
            require(f.session.state()->account == finance,
                    "Customer work changed the selected Finance account");
            if (name == "default" || name == "custom" || name == "named") {
                t.desktop.storeState();
                f.session.save(*f.shared->sessions, *f.shared->content);
            }
        } else {
            t.click("accountscreen_close");
            t.wait(12);
            statement(t, name);
            t.click("bank_option4");
            t.wait(12);
            t.home();
            auto observed = *f.session.state();
            for (auto &computer : observed.companyWorld->computers) {
                if (computer.address != f.target.bank) continue;
                const auto &before = initial.findComputer(computer.address)->logs;
                require(before && computer.logs, "Customer access lost prepared computer logs");
                const auto &old = before->entries(), &logs = computer.logs->entries();
                require(logs.size() == old.size() + 3 && std::equal(old.begin(), old.end(), logs.begin()),
                        "Customer inspection changed existing evidence or lost connection/login/disconnect logs");
                const std::array types{2, 1, 3};
                for (std::size_t i = 0; i < types.size(); ++i) {
                    const auto &pair = logs[old.size() + i];
                    require(pair.visible && pair.visible == pair.original && pair.visible->type == types[i] &&
                                pair.visible->source == "127.0.0.1" && pair.visible->owner == "PLAYER" &&
                                pair.visible->suspicious == 0,
                            "Customer inspection produced unexpected access evidence");
                }
                computer.logs = before;
            }
            require(encodeSessionRecord(observed, *f.shared->content) ==
                        encodeSessionRecord(initial, *f.shared->content),
                    "Fresh-process customer inspection changed facts beyond its access-log appends");
        }
    }
    require(checked != 0, "Selected customer scenario does not exist in this phase");
    std::cout << (restart ? "Fresh-process customer scenarios passed: " : "Customer scenarios passed: ") << checked << '\n';
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 6)
            return 2;
        run(argv[1], argv[2], argv[3], argv[4], argc == 6);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Customer " << stage << ": " << e.what() << '\n';
        return 1;
    }
}
