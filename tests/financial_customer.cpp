// SPDX-License-Identifier: GPL-3.0-or-later
#include "bank_scenario.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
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
            const fs::path &home, const std::string &name, bool restart) {
        fs::create_directory(home);
        const auto retail = std::getenv("HE_BANK_RETAIL");
        std::vector<std::string> args{"test",     "--login",    "macos",    path(retail ? fs::path(retail) : root),   path(data),
                                      path(base), "--profiles", path(home), "--fallback", path(font),
                                      "--pack", path(root / "no-offers")};
        if (name != "default")
            args.insert(args.end(), {"--pack", path(root / name)});
        if (name == "default" && !restart)
            args.insert(args.end(), {"--pack", path(root / "balance"), "--pack", path(root / "remit"), "--dev-pack", path(base)});
        if (name == "current")
            args.insert(args.end(), {"--pack", path(root / "balance"), "--dev-pack", path(base)});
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
};
template<class Edit>
void editAccount(Fixture &f, Edit edit) {
    auto &banks = f.session.state()->financial->banks;
    auto &bank = std::ranges::find(banks, f.target.bank, &SessionFinancialBank::host)->accounts;
    auto accounts = bank.entries();
    edit(std::get<OwnedFinancialAccount>(
        std::ranges::find(accounts, f.target.number, &FinancialAccount::number)->value));
    bank = FinancialBank::restore(std::move(accounts), bank.previousNumber());
}

void seedStatement(Fixture &f) {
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
    editAccount(f, [&](OwnedFinancialAccount &account) {
        account.logs = AccessLogBank::restore(std::move(pairs));
    });
}

void statementPixels(SDL_Renderer &renderer, Desktop &desktop, Fixture &f, const std::string &expected) {
    const auto row = desktop.buttons().get("logscreen_log 0");
    require(bool(row), "Missing statement row");
    desktop.draw();
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> actual(
        SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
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
    text.drawLegacy(expected, 10, 10, foreground);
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
}

void customer(SDL_Renderer &renderer, Fixture &f, const fs::path &root, const std::string &name,
              bool restart, const SessionState &initial) {
    using namespace HackerElite::Test::Scenario;
    Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
    desktop.start(0);
    BankScenario scenario(renderer, desktop, f.now, f.session, *f.shared, root);
    TaskHandle task{};
    SessionAccountLogBank edited;
    const auto &links = initial.links;
    const auto link = std::ranges::find(links, f.target.bank);
    if (link == links.end()) throw std::runtime_error("Customer bank link missing");
    const auto account = std::to_string(f.target.number);
    const auto *bank = initial.findComputer(f.target.bank);
    const auto *record = bank->records.first("Account Number", account);
    if (!record) throw std::runtime_error("Customer record missing");
    scenario.run("customer", {name, restart, f.target.bank, account, std::int64_t(link - links.begin()),
                              bank->company, record->fields.at("Name"), record->fields.at("Password")}, {
        {"destination", {}, String, [&](Args) {
            const auto &route = f.session.state()->route;
            return route.empty() ? std::string{} : route.back();
        }},
        {"highlighted", {String}, Boolean, [&](Args a) {
            const auto button = desktop.buttons().get(text(a[0]));
            return button && desktop.buttons().highlighted() == button;
        }},
        {"select_manifest", {String, String}, Nil, [&](Args a) -> ScriptValue {
            const auto pack = root / leaf(text(a[0]));
            fs::copy_file(pack / (leaf(text(a[1])) + ".json"), pack / "manifest.json",
                          fs::copy_options::overwrite_existing);
            return {};
        }},
        {"task", {String}, Integer, [&](Args a) -> std::int64_t {
            task = f.session.tasks()->first(text(a[0]));
            return task ? task.instance : 0;
        }},
        {"tracing", {}, Boolean, [&](Args) { return f.session.security()->progress.tracing; }},
        {"breaking", {}, Boolean, [&](Args) { return bool(f.session.passwordBreaker(task)); }},
        {"slot", {}, Integer, [&](Args) -> std::int64_t {
            const auto *tool = f.session.logDeleter(task);
            return tool ? tool->slot : -2;
        }},
        {"drop", {}, Nil, [&](Args) -> ScriptValue {
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            event.button.button = SDL_BUTTON_RIGHT;
            desktop.event(event, ++f.now);
            return {};
        }},
        {"finance_unchanged", {}, Boolean, [&](Args) { return f.session.state()->account == initial.account; }},
        {"set_money", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            editAccount(f, [&](OwnedFinancialAccount &owned) {
                owned.balance = number(a[0]);
                owned.loan = number(a[1]);
            });
            return {};
        }},
        {"append_receipt", {}, Nil, [&](Args) -> ScriptValue {
            auto &logs = f.session.state()->account.logs;
            auto entries = logs.entries();
            AccessLog receipt{f.session.state()->date, "77.8.9.12", "Hidden actor", 7, 91,
                {std::string("77.8.9.12 700"), std::string("500"), std::string("Hidden payer")}};
            entries.push_back({{}, {}});
            entries.push_back({{}, SessionAccountLogValue(receipt)});
            edited = SessionAccountLogBank::restore(entries);
            entries.push_back({SessionAccountLogValue(receipt), SessionAccountLogValue(receipt)});
            logs = SessionAccountLogBank::restore(std::move(entries));
            return {};
        }},
        {"receipt_removed", {}, Boolean, [&](Args) { return f.session.state()->account.logs == edited; }},
        {"clear_logs", {}, Nil, [&](Args) -> ScriptValue {
            f.session.state()->account.logs = {};
            return {};
        }},
        {"ends_with", {String, String}, Boolean, [](Args a) { return text(a[0]).ends_with(text(a[1])); }},
        {"statement_pixels", {String}, Nil, [&](Args a) -> ScriptValue {
            statementPixels(renderer, desktop, f, text(a[0]));
            return {};
        }},
        {"access_appends", {}, Integer, [&](Args) -> std::int64_t {
            auto observed = *f.session.state();
            auto &logs = std::ranges::find(observed.companyWorld->computers, f.target.bank,
                                           &SessionComputer::address)->logs;
            if (!bank->logs || !logs) return -1;
            const auto &before = bank->logs->entries();
            const auto &after = logs->entries();
            if (after.size() < before.size() || !std::equal(before.begin(), before.end(), after.begin()))
                return -1;
            const auto count = after.size() - before.size();
            logs = bank->logs;
            if (encodeSessionRecord(observed, *f.shared->content) != encodeSessionRecord(initial, *f.shared->content))
                return -1;
            return count;
        }},
        {"matches_access", {Integer, Integer, String, String, Integer}, Boolean, [&](Args a) {
            const auto &logs = f.session.state()->findComputer(f.target.bank)->logs;
            const auto &pair = logs->entries().at(bank->logs->entries().size() + number(a[0]));
            return pair.visible && pair.visible == pair.original && pair.visible->type == number(a[1]) &&
                   pair.visible->source == text(a[2]) && pair.visible->owner == text(a[3]) &&
                   pair.visible->suspicious == number(a[4]);
        }},
        {"save", {}, Nil, [&](Args) -> ScriptValue {
            desktop.storeState();
            f.session.save(*f.shared->sessions, *f.shared->content);
            return {};
        }},
    });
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
                                                          "statement-denied", "bad-statement", "current", "named",
                                                          "repay-only", "borrow-only"};
    unsigned checked = 0;
    for (const auto &name : cases) {
        if (const auto selected = std::getenv("HE_BANK_SCENARIO"); selected && name != selected) continue;
        ++checked;
        stage = name;
        const bool singleLoan = name == "repay-only" || name == "borrow-only";
        const auto pack = singleLoan ? "current" : name;
        Fixture f(root, data, singleLoan ? root / name : base, font, root / (name + "-profiles"), pack, restart);
        if (!restart && pack != "current") seedStatement(f);
        const auto initial = *f.session.state();
        customer(*renderer, f, root, name, restart, initial);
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
