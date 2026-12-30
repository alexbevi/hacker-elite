// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_payment.h"
#include "desktop_input.h"
#include "resources/detail.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <utility>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string path(const fs::path &p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
struct Setup { bool proxy = false, restore = false, player = false; };
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession game;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            const std::string &name, std::string_view selection = {}, Setup setup = {}) {
        stage = name;
        const auto home = root / ("transfer-" + name + "-profiles"); fs::create_directory(home);
        const auto retail = std::getenv("HE_TRANSFER_RETAIL");
        std::vector<std::string> args{"test", "--login", retail ? "windows-linux" : "macos", path(retail ? fs::path(retail) : root), path(data), path(base),
            "--profiles", path(home), "--fallback", path(font), "--pack", path(root / "no-offers")};
        if (!selection.empty()) args.insert(args.end(), {"--pack", path(root / ("transfer-" + std::string(selection)))});
        std::vector<char *> argv; for (auto &a : args) argv.push_back(a.data());
        shared = loadCatalogLogin(argv.size(), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "transfer-ui-private"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        if (setup.restore) require(shared->onboarding->load("Agent", profile).succeeded(), "Missing saved profile");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(), "Cannot create profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](auto token) {
            auto state = createSession(*shared->content, profile,
                {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345), token);
            state.account.number = 50; state.codes.clear(); Test::addFinancialWorld(state);
            if (setup.player) {
                state.account.balance = 1000;
                state.account.loan = 300;
                state.creditRating = 30;
            }
            state.companyWorld->computers[1].security.systems = {{1, 5, setup.proxy, false}};
            auto &bank = state.financial->banks.front().accounts; auto entries = bank.entries();
            for (auto &entry : entries) std::get<OwnedFinancialAccount>(entry.value).balance = entry.number == 50 ? 1000 : entry.number == 6 ? 500 : 200;
            bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
            return state;
        }, {}, nullptr, shared->resources->reader());
        game.publish(opening, *shared->content); game.state()->bootComplete = true;
        require(!game.remotePrincipal(), "Opening restored transient authority");
        if (setup.player) {
            auto connection = game.prepareBankConnection({game.state()->account.bank, 50}, *shared->content);
            game.commitConnection(connection);
            return;
        }
        auto connection = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *shared->content);
        game.commitConnection(connection);
        auto authentication = game.prepareAuthentication("50", "private-bank-password-50");
        require(authentication.has_value(), "Cannot authenticate customer"); game.commitAuthentication(*authentication);
    }
    auto record() const { return encodeSessionRecord(*game.state(), *shared->content); }
};
struct Harness {
    SDL_Renderer &renderer;
    Fixture &f;
    ButtonManager buttons;
    MessageBox messages;
    std::unique_ptr<ContentSet> preview;
    std::unique_ptr<DialogForm> page;
    std::uint32_t now = 0;
    std::optional<std::string> error;
    Harness(SDL_Renderer &r, Fixture &fixture) : renderer(r), f(fixture),
        messages(f.shared->data, buttons, f.shared->assets->fonts, *f.shared->content, "en", 640, 480) { reopen(); }
    void reopen(std::optional<LoanOperation> loan = {}) {
        page.reset();
        page = prepareBankPayment(renderer, *f.shared, buttons, messages, f.game, now, loan, nullptr,
                                  loan ? bankLoanOperation(*loan) : bankPaymentOperation);
        page->start();
    }
    auto button(std::string_view id) { auto b = buttons.get(id); require(bool(b), "Missing transfer control"); return b; }
    void step(unsigned elapsed = 1) {
        page->update(now += elapsed); messages.update(now);
        if (auto e = page->takeError()) error = std::move(e);
    }
    void key(SDL_Keycode key) { SDL_Event e{}; e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); e.key.key = key; page->event(e, ++now); step(); }
    void type(const std::string &value) { SDL_Event e{}; e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); e.text.text = value.c_str(); page->event(e, ++now); step(); }
    void click(std::string_view id) {
        auto b = button(id); const int x = b->bounds.x + 2, y = b->bounds.y + 2;
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
            if (!messages.visible() || !messages.pointer(action, x, y)) buttons.pointer(action, x, y);
        }
        step();
    }
    void capture(std::string_view name) {
        check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255)); check(SDL_RenderClear(&renderer)); page->draw();
        if (const auto folder = std::getenv("HE_TRANSFER_CAPTURE")) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            check(bool(image)); check(SDL_SaveBMP(image.get(), path(fs::path(folder) / (std::string(name) + ".bmp")).c_str()));
        }
    }
};

struct PaymentScenario {
    using Args = Test::Scenario::Args;
    Harness &ui;
    GameSession &game;
    const ContentSet &content;
    std::vector<fs::path> previewPacks;
    SessionState expected;
    Test::Scenario::Snapshots<std::vector<std::uint8_t>> records;
    Test::Scenario::Snapshots<std::shared_ptr<Button>> controls;
    std::shared_ptr<std::atomic_bool> token;
    std::optional<SessionBankTransfer> pending;

    PaymentScenario(Harness &h, std::vector<fs::path> packs)
        : ui(h), game(h.f.game), content(*h.f.shared->content), previewPacks(std::move(packs)), expected(*game.state()) {}

    static LoanOperation operation(std::string_view mode) {
        if (mode == "repayment") return LoanOperation::Repay;
        if (mode == "borrowing") return LoanOperation::Borrow;
        throw std::invalid_argument("Invalid loan operation");
    }

    std::string prepare(LoanOperation mode, std::int32_t amount) {
        const auto account = game.remoteLoanAccount(content, mode);
        if (!account) throw std::logic_error("No authorized loan account");
        token = std::make_shared<std::atomic_bool>(false);
        pending.reset();
        try {
            pending = mode == LoanOperation::Repay
                ? game.prepareLoanRepayment(*account, amount, content, token)
                : game.prepareLoanBorrowing(*account, amount, content, token);
        } catch (const std::logic_error &) {
            return "invalid";
        } catch (const ScriptError &) {
            return "error";
        }
        switch (pending->outcome()) {
        case SessionBankTransferOutcome::Repaid: return "repaid";
        case SessionBankTransferOutcome::Borrowed: return "borrowed";
        case SessionBankTransferOutcome::Refused:
            if (!pending->state()) return "refused";
            break;
        default: break;
        }
        throw std::logic_error("Unexpected loan candidate");
    }

    void expectEntry(Args a) {
        using Test::Scenario::number;
        using Test::Scenario::text;
        auto &bank = expected.financial->banks.front().accounts;
        auto entries = bank.entries();
        auto it = std::ranges::find(entries, number(a[0]), &FinancialAccount::number);
        require(it != entries.end(), "No such fixture account");
        auto &account = std::get<OwnedFinancialAccount>(it->value);
        account.balance += number(a[1]);
        account.logs.append({expected.date, Test::companyInternal, "PLAYER", static_cast<int>(number(a[2])), 0,
                             {std::string(Test::companyInternal) + " " + text(a[3]), text(a[4]), text(a[5])}});
        bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    }

    std::vector<ScriptHostFunction> bindings() {
        using enum ScriptKind;
        using Test::Scenario::text;
        using Test::Scenario::number;
        using Test::Scenario::leaf;
        return {
            {"open", {String}, Nil, [this](Args a) -> ScriptValue {
                if (text(a[0]) == "transfer") ui.reopen();
                else ui.reopen(operation(text(a[0])));
                return {};
            }},
            {"try_open", {String}, Boolean, [this](Args a) {
                try { ui.reopen(operation(text(a[0]))); }
                catch (const std::logic_error &) { return false; }
                return true;
            }},
            {"reload_view", {}, Nil, [this](Args) -> ScriptValue {
                auto candidate = std::make_unique<ContentSet>(ContentSet::load(previewPacks, &ui.f.shared->data));
                require(candidate->sha256() == content.sha256(), "View reload changed the gameplay selection");
                ui.page->reload(*candidate, ui.now);
                ui.preview = std::move(candidate);
                return {};
            }},
            {"key", {String}, Nil, [this](Args a) -> ScriptValue {
                const auto key = SDL_GetKeyFromName(text(a[0]).c_str());
                check(key != SDLK_UNKNOWN);
                ui.key(key);
                return {};
            }},
            {"focus", {String}, Nil, [this](Args a) -> ScriptValue {
                ui.buttons.highlight(ui.button(text(a[0])));
                return {};
            }},
            {"focused", {}, String, [this](Args) {
                auto button = ui.buttons.highlighted();
                return button ? button->id() : std::string{};
            }},
            {"type", {String}, Nil, [this](Args a) -> ScriptValue { ui.type(text(a[0])); return {}; }},
            {"click", {String}, Nil, [this](Args a) -> ScriptValue { ui.click(text(a[0])); return {}; }},
            {"activate", {String}, Nil, [this](Args a) -> ScriptValue {
                ui.buttons.activate(text(a[0]));
                return {};
            }},
            {"tick", {Integer}, Nil, [this](Args a) -> ScriptValue { ui.step(number(a[0])); return {}; }},
            {"control", {String}, Integer, [this](Args a) -> std::int64_t {
                auto button = ui.buttons.get(text(a[0]));
                return button ? controls.capture(button) : 0;
            }},
            {"caption", {String}, String, [this](Args a) { return ui.button(text(a[0]))->caption; }},
            {"animating", {}, Boolean, [this](Args) { return ui.page->animating(); }},
            {"reload", {}, Boolean, [this](Args) {
                try { ui.page->reload(content, ui.now); }
                catch (const std::logic_error &) { return false; }
                return true;
            }},
            {"capture", {String}, Nil, [this](Args a) -> ScriptValue { ui.capture(leaf(text(a[0]))); return {}; }},
            {"failed", {}, Boolean, [this](Args) { return std::exchange(ui.error, {}).has_value(); }},
            {"menu", {}, Boolean, [this](Args) { return ui.page->takeReturn().has_value(); }},
            {"modal", {}, Boolean, [this](Args) { return ui.messages.visible(); }},
            {"message", {}, String, [this](Args) { return std::string(ui.messages.text()); }},
            {"dismiss", {}, Nil, [this](Args) -> ScriptValue { ui.messages.close(); return {}; }},
            {"record", {}, Integer, [this](Args) { return records.capture(ui.f.record()); }},
            {"expect_entry", {Integer, Integer, Integer, String, String, String}, Nil, [this](Args a) -> ScriptValue {
                expectEntry(a);
                return {};
            }},
            {"expected", {}, Integer, [this](Args) { return records.capture(encodeSessionRecord(expected, content)); }},
            {"connected_customer", {}, Boolean, [this](Args) { return game.remotePrincipal() != nullptr; }},
            {"reconnect", {}, Nil, [this](Args) -> ScriptValue {
                auto next = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, content);
                game.commitConnection(next);
                return {};
            }},
            {"save", {}, Boolean, [this](Args) {
                game.save(*ui.f.shared->sessions, content);
                const auto stored = ui.f.shared->sessions->load(game.state()->profile, content);
                return stored && stored->state.sameWorld(*game.state());
            }},
            {"speed", {Integer}, Integer, [this](Args a) {
                return std::int64_t(std::exchange(game.state()->speed, static_cast<unsigned>(number(a[0]))));
            }},
            {"cash", {}, Integer, [this](Args) { return std::int64_t(game.state()->account.balance); }},
            {"principal", {}, Integer, [this](Args) { return std::int64_t(game.state()->account.loan); }},
            {"rating", {}, Integer, [this](Args) { return std::int64_t(game.state()->creditRating); }},
            {"account", {Integer, Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                game.state()->account.balance = number(a[0]);
                game.state()->account.loan = number(a[1]);
                game.state()->creditRating = number(a[2]);
                return {};
            }},
            {"balance", {Integer}, Integer, [this](Args a) {
                FinancialAccountReference ref{Test::companyInternal, static_cast<std::int32_t>(number(a[0]))};
                return std::int64_t(game.state()->financialAccount(ref).value().balance);
            }},
            {"logs", {}, Integer, [this](Args) { return std::int64_t(game.state()->account.logs.size()); }},
            {"receipt", {}, String, [this](Args) {
                const auto &entries = game.state()->account.logs.entries();
                require(!entries.empty(), "Missing receipt");
                const auto &receipt = entries.back();
                require(receipt.original && receipt.visible == receipt.original, "Unpaired receipt");
                return formatSessionText(content, "en", std::get<SessionAccountLog>(*receipt.original).description);
            }},
            {"schedule_unchanged", {}, Boolean, [this](Args) {
                return game.state()->worldSchedule == expected.worldSchedule;
            }},
            {"attempt", {Integer, String, String, Integer}, Boolean, [this](Args a) {
                const auto &events = game.state()->worldSchedule->events;
                const auto &initial = *expected.worldSchedule;
                const auto item = std::ranges::find(events, initial.nextSequence, &WorldEvent::sequence);
                if (events.size() != initial.events.size() + 1 || item == events.end())
                    return false;
                const auto captured = bankRobberyEventData(*item);
                if (!captured) return false;
                const auto &attempt = captured->transfer;
                return item->date == expected.date + number(a[0]) && attempt.source.account == text(a[1]) &&
                       attempt.destination.account == text(a[2]) && attempt.amount == number(a[3]);
            }},
            {"authorized", {String}, Boolean, [this](Args a) {
                return game.remoteLoanAccount(content, operation(text(a[0]))).has_value();
            }},
            {"available", {}, Integer, [this](Args) {
                auto account = game.remoteLoanAccount(content, LoanOperation::Borrow);
                return std::int64_t(game.availableLoanCredit(account.value(), content));
            }},
            {"prepare", {String, Integer}, String, [this](Args a) {
                return prepare(operation(text(a[0])), number(a[1]));
            }},
            {"cancel", {}, Nil, [this](Args) -> ScriptValue {
                require(bool(token), "No pending loan");
                token->store(true);
                return {};
            }},
            {"commit", {}, Boolean, [this](Args) {
                require(pending.has_value(), "No pending loan");
                try { game.commitBankTransfer(*pending, content); }
                catch (const std::logic_error &) { return false; }
                return true;
            }},
        };
    }
};

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool restore) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Transfer", 640, 480, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    const auto bytes = Detail::readFile(root / "bank_payment.lua", maxScriptSourceBytes);
    const std::string source(bytes.begin(), bytes.end());
    unsigned count = 0;
    const auto runCase = [&](const std::string &name, std::string_view selection = {}, Setup setup = {}) {
        if (const auto filter = std::getenv("HE_PAYMENT_CASE"); filter && name != filter) return;
        setup.restore = restore;
        Fixture fixture(root, data, base, font, name, selection, setup);
        Harness harness(*renderer, fixture);
        std::vector<fs::path> previewPacks{base, root / "no-offers", root / "quote-preview"};
        if (!selection.empty()) previewPacks.push_back(root / ("transfer-" + std::string(selection)));
        PaymentScenario scenario(harness, std::move(previewPacks));
        ScriptProgram suite(source, "bank payment", scenario.bindings(), {.instructions = 200000, .hostCalls = 4096});
        const auto &account = fixture.game.state()->account;
        const std::array<ScriptValue, 5> args{name, restore, std::string(Test::companyInternal),
                                              account.bank, std::to_string(account.number)};
        std::get<std::monostate>(suite.invoke("run", args));
        ++count;
    };
    if (!restore) {
        runCase("default");
        runCase("payment-actions", "payment-actions");
        for (const auto name : {"feedback-modal", "feedback-bad-modal", "feedback-reject"})
            runCase(name, name);
        runCase("repayment", {}, {.player = true});
        for (const auto name : {"repayment-decline", "repayment-invalid", "repayment-error",
                                "borrowing-limit", "borrowing-error", "quote-choice", "quote-invalid"})
            runCase(name, name, {.player = true});
        runCase("current-17");
        runCase("current-9999");
        runCase("proxy", {}, {.proxy = true});
        runCase("allow", "allow", {.proxy = true});
        for (const auto name : {"deny", "missing", "bad-success", "bad-failure"}) runCase(name, name);
    }
    runCase("borrowing", {}, {.player = true});
    runCase("persist", restore ? "deny" : "");
    require(count > 0, "Unknown payment fixture");
    std::cout << (restore ? "Restored" : "Fresh") << " payment cases passed: " << count << '\n';
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5 && argc != 6) return 2;
        run(argv[1], argv[2], argv[3], argv[4], argc == 6);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Transfer UI " << stage << ": " << why.what() << '\n';
        return 1;
    }
}
