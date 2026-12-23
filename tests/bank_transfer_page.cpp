// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/bank_transfer_page.h"
#include "app/bank_account.h"
#include "financial_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string path(const fs::path &p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
struct Setup { bool proxy = false, restore = false, repayment = false; };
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
            if (setup.repayment) {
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
        if (setup.repayment) {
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
    std::unique_ptr<BankTransferPage> page;
    std::uint32_t now = 0;
    std::optional<std::string> error;
    Harness(SDL_Renderer &r, Fixture &fixture) : renderer(r), f(fixture),
        messages(f.shared->data, buttons, f.shared->assets->fonts, f.shared->content->catalogs(), "en", 640, 480) { reopen(); }
    void reopen(bool repayment = false) {
        page.reset();
        page = std::make_unique<BankTransferPage>(renderer, *f.shared, buttons, messages, f.game, now, repayment ? std::optional{LoanOperation::Repay} : std::nullopt);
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
    void set(std::string_view id, const std::string &value) { buttons.highlight(button(id)); key(SDLK_ESCAPE); type(value); }
    void fill(std::string source = "6", std::string destination = "3", std::string amount = " +17credits") {
        set("s_accno_value -1 -1", source); set("t_ip_value 0 0", Test::companyInternal);
        set("t_accno_value 0 0", destination); set("amount_value 0 0", amount);
    }
    void click(std::string_view id) {
        auto b = button(id); const int x = b->bounds.x + 2, y = b->bounds.y + 2;
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
            if (!messages.visible() || !messages.pointer(action, x, y)) buttons.pointer(action, x, y);
        }
        step();
    }
    void submit() { click(std::string("transfer 10 -1 ") + Test::companyInternal); }
    void capture(std::string_view name) {
        check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255)); check(SDL_RenderClear(&renderer)); page->draw();
        if (const auto folder = std::getenv("HE_TRANSFER_CAPTURE")) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            check(bool(image)); check(SDL_SaveBMP(image.get(), path(fs::path(folder) / (std::string(name) + ".bmp")).c_str()));
        }
    }
};
void success(Fixture &f, Harness &h) {
    auto expected = *f.game.state(); auto &bank = expected.financial->banks.front().accounts; auto entries = bank.entries();
    for (auto &entry : entries) {
        auto &a = std::get<OwnedFinancialAccount>(entry.value);
        if (entry.number == 6) { a.balance -= 17; a.logs.append({expected.date, Test::companyInternal, "PLAYER", 6, 0,
            {std::string(Test::companyInternal) + " 3", std::string("17"), std::string("Other owner")}}); }
        if (entry.number == 3) { a.balance += 17; a.logs.append({expected.date, Test::companyInternal, "PLAYER", 7, 0,
            {std::string(Test::companyInternal) + " 6", std::string("17"), std::string("Saved owner é")}}); }
    }
    bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    h.fill();
    const auto submit = std::string("transfer 10 -1 ") + Test::companyInternal;
    h.buttons.activate(submit);
    h.buttons.activate(submit);
    bool rejected = false;
    try { h.page->reload(*f.shared->content, h.now); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected, "Reload dropped a pending transfer");
    h.step();
    require(!h.error && h.button("messagescreen_subtitle")->caption == "Transfer completed" &&
        f.record() == encodeSessionRecord(expected, *f.shared->content), "Form changed the source, amount, evidence or unrelated world values");
    h.step(900);
    const auto partial = h.button("messagescreen_message")->caption;
    h.page->reload(*f.shared->content, h.now);
    require(!partial.empty() && h.button("messagescreen_message")->caption == partial && h.page->animating(),
            "Reload restarted or completed the result reveal");
    h.step(1100);
    require(h.button("messagescreen_message")->caption == "The transfer was completed successfully." &&
                f.record() == encodeSessionRecord(expected, *f.shared->content),
            "Result reload moved the reveal deadline or replayed settlement");
    h.capture("success"); h.key(SDLK_RETURN); require(h.page->takeMenuRequest(), "Result Return did not request management menu");
}
void repayment(SDL_Renderer &renderer, Fixture &f) {
    const auto &content = *f.shared->content;
    const auto current = f.game.remoteLoanRepaymentAccount(content);
    require(current && current->balance == 1000 && current->loan == 300, "Repayment lost the canonical Player account");
    {
        ButtonManager buttons;
        MessageBox messages(f.shared->data, buttons, f.shared->assets->fonts, content.catalogs(), "en", 640, 480);
        BankAccountPage account(renderer, ViewSource(*f.shared, content), buttons, messages, f.game, 0, current->reference);
        const auto open = buttons.get("loan-repayment-open");
        require(bool(open), "Authorized account page has no repayment entry");
        buttons.activate(open->id());
        require(account.takeRequest() == BankAction::Repay, "Repayment entry did not request the form");
    }
    auto pending = f.game.prepareLoanRepayment(*current, 100, content);
    require(pending.outcome() == SessionBankTransferOutcome::Repaid, "Legal repayment failed to stage");
    --f.game.state()->creditRating;
    const auto stale = f.record();
    bool rejected = false;
    try { f.game.commitBankTransfer(pending, content); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected && f.record() == stale, "Stale repayment changed the live world");
    ++f.game.state()->creditRating;

    const auto before = f.record();
    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    auto cancelled = f.game.prepareLoanRepayment(*current, 100, content, cancellation);
    cancellation->store(true);
    rejected = false;
    try { f.game.commitBankTransfer(cancelled, content); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected && f.record() == before, "Cancelled repayment changed the live world");

    Harness h(renderer, f);
    h.reopen(true);
    h.set("loan-repayment-amount", "301");
    h.click("loan-repayment-submit");
    require(h.messages.visible() && f.record() == before, "Repayment exceeding principal changed the live world");
    h.messages.close();
    h.set("loan-repayment-amount", "100");
    ++f.game.state()->creditRating;
    const auto changedRating = f.record();
    h.page->reload(content, h.now);
    require(h.button("loan-repayment-amount")->caption == "100", "Reload lost the payment amount");
    h.click("loan-repayment-submit");
    require(h.messages.visible() && f.record() == changedRating, "Open repayment accepted a changed credit rating");
    --f.game.state()->creditRating;
    h.messages.close();
    h.click("loan-repayment-submit");
    const auto &after = *f.game.state();
    require(!h.error && h.button("loan-repayment-result")->caption.find("200") != std::string::npos &&
            after.account.balance == 900 && after.account.loan == 200 && after.creditRating == 31,
            "Repayment form did not publish cash, principal and receipt together");
    const auto &receipt = after.account.logs.entries().back();
    require(receipt.visible && receipt.original == receipt.visible &&
            formatSessionText(content, "en", std::get<SessionAccountLog>(*receipt.original).description) ==
                "Loan repayment of 100 credits",
            "Repayment lost the paired statement receipt");
    f.game.save(*f.shared->sessions, content);
    const auto stored = f.shared->sessions->load(after.profile, content);
    require(stored && stored->state.sameWorld(after), "Saved repayment lost its balances or receipt");
    f.game.state()->account.balance = 0;
    f.game.state()->account.loan = 101;
    auto remainder = f.game.remoteLoanAccount(content, LoanOperation::Repay);
    require(remainder.has_value(), "Missing account for the remaining-principal payment");
    auto payment = f.game.prepareLoanRepayment(*remainder, 101, content);
    f.game.commitBankTransfer(payment, content);
    require(after.account.balance == -101 && after.account.loan == 0 && after.creditRating == 32,
            "Full remaining principal did not allow negative cash and truncated credit recovery");
    f.game.state()->account.loan = 100;
    f.game.state()->account.balance = INT32_MIN;
    remainder = f.game.remoteLoanAccount(content, LoanOperation::Repay);
    require(remainder.has_value(), "Missing account for cash underflow guard");
    const auto underflow = f.record();
    rejected = false;
    try { (void)f.game.prepareLoanRepayment(*remainder, 100, content); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected && f.record() == underflow, "Repayment underflow mutated the account");
    f.game.state()->account.balance = 100;
    f.game.state()->creditRating = UINT16_MAX;
    remainder = f.game.remoteLoanAccount(content, LoanOperation::Repay);
    require(remainder.has_value(), "Missing account for credit rating overflow guard");
    const auto ratingOverflow = f.record();
    rejected = false;
    try { (void)f.game.prepareLoanRepayment(*remainder, 100, content); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected && f.record() == ratingOverflow, "Repayment wrapped the saved credit rating");
}
void borrowing(Fixture &f, bool restore) {
    const auto &content = *f.shared->content;
    auto current = f.game.remoteLoanAccount(content, LoanOperation::Borrow);
    require(current && current->loan == (restore ? 3300 : 300), "Borrowing lost the current principal");
    if (restore) {
        require(current->balance == 4000 && f.game.state()->creditRating == 0 && f.game.availableLoanCredit(*current, content) == 0,
                "Restored advances lost cash, principal or borrowing cap");
        const auto &receipt = f.game.state()->account.logs.entries().back();
        require(receipt.original && receipt.visible == receipt.original &&
                formatSessionText(content, "en", std::get<SessionAccountLog>(*receipt.original).description) ==
                    "Loan advance of 2900 credits",
                "Restored borrowing lost its paired receipt");
        return;
    }
    auto &model = *f.game.state();
    const auto schedule = model.worldSchedule;
    require(f.game.availableLoanCredit(*current, content) == 3000, "Default borrowing cap changed");
    const auto before = f.record();
    auto denied = f.game.prepareLoanBorrowing(*current, 3100, content);
    require(denied.outcome() == SessionBankTransferOutcome::Refused && !denied.state() && f.record() == before,
            "Borrowing above the cap changed world state");
    auto odd = f.game.prepareLoanBorrowing(*current, 101, content);
    require(odd.outcome() == SessionBankTransferOutcome::Refused && f.record() == before,
            "Borrowing accepted a non-step amount");
    for (const std::int32_t amount : {100, 2900}) {
        auto loan = f.game.prepareLoanBorrowing(*current, amount, content);
        require(loan.outcome() == SessionBankTransferOutcome::Borrowed, "Available advance failed to stage");
        f.game.commitBankTransfer(loan, content);
        current = f.game.remoteLoanAccount(content, LoanOperation::Borrow);
        require(current.has_value(), "Advance retired its authenticated account");
    }
    require(current->balance == 4000 && current->loan == 3300 && model.worldSchedule == schedule && model.creditRating == 0 &&
                f.game.availableLoanCredit(*current, content) == 0,
            "Repeated advances changed the cap, cash, principal or interest schedule");
    f.game.save(*f.shared->sessions, content);
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool restore) {
    check(SDL_Init(SDL_INIT_VIDEO)); struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Transfer", 640, 480, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    if (restore) {
        {
            Fixture loan(root, data, base, font, "borrowing", {}, {.restore = true, .repayment = true});
            borrowing(loan, true);
        }
        Fixture f(root, data, base, font, "persist", "deny", {.restore = true}); Harness h(*renderer, f);
        const auto before = f.record(); require(f.game.state()->financialAccount({Test::companyInternal, 6})->balance == 483, "Saved UI transfer lost money");
        h.fill(); h.submit(); h.step(5000); require(h.messages.visible() && h.messages.text() == "Access denied" && f.record() == before, "Restored UI ignored current permission or changed facts"); return;
    }
    {
        Fixture f(root, data, base, font, "default"); Harness h(*renderer, f); const auto before = f.record();
        require(!f.game.remoteLoanRepaymentAccount(*f.shared->content), "NPC account granted Player repayment");
        require(h.button("s_accno_value -1 -1")->caption == "50", "Source did not initialize from numeric login");
        h.click("s_accno_value -1 -1");
        require(!h.buttons.highlighted(), "Passive source acquired mouse callbacks");
        h.capture("initial-form"); h.key(SDLK_RETURN); require(!h.buttons.get("messagescreen_message"), "Unfocused Return submitted the form");
        h.key(SDLK_TAB); require(h.buttons.highlighted() == h.button("s_accno_value -1 -1"), "Tab skipped editable source");
        h.type("1"); require(h.button("s_accno_value -1 -1")->caption == "501", "Source typing replaced its initial caption");
        h.key(SDLK_ESCAPE); h.type("6"); h.key(SDLK_RETURN);
        require(h.button("s_accno_value -1 -1")->caption == "6\n" && f.record() == before, "Form Return navigated or failed to append newline");
        h.capture("form");
        success(f, h);
        const auto unchanged = f.record();
        for (const auto &[source, destination] : std::array{std::pair{"06", "3"}, std::pair{"6", "+3"}, std::pair{"6\n", "3"}}) {
            h.reopen();
            h.fill(source, destination);
            h.submit();
            require(!h.error && h.button("messagescreen_subtitle")->caption == "Transfer failed" &&
                        f.record() == unchanged, "A noncanonical key transferred money");
        }
        h.step(2000);
        h.capture("failure");
        h.reopen();
        h.fill();
        h.set("t_ip_value 0 0", std::string(22, 'b') + "é");
        h.submit();
        require(h.error && h.button("t_ip_value 0 0")->caption == std::string(22, 'b') &&
                    !h.buttons.get("messagescreen_message") && f.record() == unchanged,
                "A split bank key was repaired for lookup or displayed incomplete UTF-8");
        h.error.reset();
        h.reopen();
        h.submit();
        require(!h.error && !h.messages.visible() && f.record() == unchanged, "Placeholder attempted settlement");
        h.fill("6", "3", "invalid");
        h.submit();
        require(h.messages.visible() && h.buttons.get("amount_value 0 0") && f.record() == unchanged, "Invalid amount replaced form or changed world");
        h.messages.close();
        h.fill();
        h.buttons.activate(std::string("transfer 10 -1 ") + Test::companyInternal);
        auto reconnect = f.game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *f.shared->content);
        f.game.commitConnection(reconnect);
        const auto reconnected = f.record();
        h.step();
        bool rejected = false;
        try { h.page->reload(*f.shared->content, h.now); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && !h.error && !f.game.remotePrincipal() && f.record() == reconnected,
                "A queued transfer survived the loss of its customer grant");
    }
    {
        Fixture f(root, data, base, font, "repayment", {}, {.repayment = true});
        repayment(*renderer, f);
    }
    for (const std::string name : {"repayment-decline", "repayment-invalid", "repayment-error"}) {
        Fixture f(root, data, base, font, name, name, {.repayment = true});
        const auto &content = *f.shared->content;
        const auto account = f.game.remoteLoanRepaymentAccount(content);
        require(account.has_value(), "Selected repayment provider hid the authorized repayment account");
        const auto before = f.record();
        if (name == "repayment-decline") {
            auto declined = f.game.prepareLoanRepayment(*account, 120, content);
            require(declined.outcome() == SessionBankTransferOutcome::Refused && !declined.state(),
                    "Custom refusal fell back to the default repayment rule");
            f.game.commitBankTransfer(declined, content);
            bool rejected = false;
            try { f.game.commitBankTransfer(declined, content); }
            catch (const std::logic_error &) { rejected = true; }
            require(rejected, "A consumed refusal could be committed again");
        } else {
            bool failed = false;
            try {
                (void)f.game.prepareLoanRepayment(*account, name == "repayment-invalid" ? 1001 : 120, content);
            } catch (const std::exception &) { failed = true; }
            require(failed, "Failed or unsafe custom provider produced a repayment candidate");
        }
        require(f.record() == before, "Custom repayment refusal or failure changed the live world");
    }
    {
        Fixture f(root, data, base, font, "borrowing", {}, {.repayment = true});
        borrowing(f, false);
    }
    for (const std::string name : {"borrowing-limit", "borrowing-error"}) {
        Fixture f(root, data, base, font, name, name, {.repayment = true});
        const auto &content = *f.shared->content;
        auto &model = *f.game.state();
        if (name == "borrowing-limit") {
            const auto selected = f.game.remoteLoanAccount(content, LoanOperation::Borrow);
            require(selected && f.game.availableLoanCredit(*selected, content) == 300,
                    "Borrowing quote bypassed the selected custom limit");
        }
        model.account.balance = INT32_MAX - 150;
        auto account = f.game.remoteLoanAccount(content, LoanOperation::Borrow);
        require(account.has_value(), "Custom borrowing provider hid the account");
        const auto before = f.record();
        if (name == "borrowing-limit") {
            require(f.game.availableLoanCredit(*account, content) == 100,
                    "Borrowing quote allowed overflow past signed cash headroom");
            auto denied = f.game.prepareLoanBorrowing(*account, 200, content);
            require(denied.outcome() == SessionBankTransferOutcome::Refused && f.record() == before,
                    "Custom credit bypassed the overflow guard");
            model.account.loan = -1;
            account = f.game.remoteLoanAccount(content, LoanOperation::Borrow);
            require(account && f.game.availableLoanCredit(*account, content) == 100,
                    "Negative principal lost representable borrowing capacity");
            auto advance = f.game.prepareLoanBorrowing(*account, 100, content);
            f.game.commitBankTransfer(advance, content);
            require(model.account.loan == 99 && model.creditRating == 28 &&
                        model.account.balance == INT32_MAX - 50,
                    "Selected credit adjustment or negative starting principal was lost");
        } else {
            bool failed = false;
            try { (void)f.game.prepareLoanBorrowing(*account, 100, content); }
            catch (const std::exception &) { failed = true; }
            require(failed && f.record() == before, "Failed borrowing provider changed the world");
        }
    }
    for (const auto amount : {"17","9999"}) {
        Fixture f(root,data,base,font,std::string("current-")+amount); Harness h(*renderer,f);
        const auto before=*f.game.state();
        h.fill("6",std::to_string(before.account.number),amount);
        h.set("t_ip_value 0 0",before.account.bank);h.submit();
        const bool success=std::string_view(amount)=="17";
        const auto &after=*f.game.state();
        require(!h.error && h.button("messagescreen_subtitle")->caption==(success?"Transfer completed":"Transfer failed"),
            "Current-account transfer did not present its native result");
        require(after.account.balance==before.account.balance+(success?17:0) &&
            after.financialAccount({Test::companyInternal,6})->balance==(success?483:500) &&
            after.account.logs.size()==before.account.logs.size()+(success?1:0),"Current-account values or raw receipt count differ");
        require(after.worldSchedule->events.size()==before.worldSchedule->events.size()+1,"Successful/refused attempt lost its investigation");
        const auto event=std::ranges::find(after.worldSchedule->events,before.worldSchedule->nextSequence,&WorldEvent::sequence);
        require(event!=after.worldSchedule->events.end() && event->robbery && event->date==before.date+120 &&
            event->robbery->transfer.source.account=="6" && event->robbery->transfer.destination.account==std::to_string(before.account.number) &&
            event->robbery->transfer.amount==(success?17:9999),"Controller normalized or lost the captured attempt");
        f.game.save(*f.shared->sessions,*f.shared->content);
        const auto stored=f.shared->sessions->load(after.profile,*f.shared->content);
        require(stored && stored->state.sameWorld(after),"Controller transfer/attempt did not survive its slot");
    }
    for (const auto name : {"proxy", "allow", "deny", "missing", "bad-success", "bad-failure"}) {
        Fixture f(root, data, base, font, name, std::string_view(name) == "proxy" ? "" : name,
                  {.proxy = std::string_view(name) == "proxy" || std::string_view(name) == "allow"}); Harness h(*renderer, f);
        if (std::string_view(name) == "allow") { success(f, h); continue; }
        h.fill(std::string_view(name) == "missing" ? "06" : "6", "3", std::string_view(name) == "bad-failure" ? "9999" : "17");
        if (std::string_view(name).starts_with("bad-")) {
            h.set("t_ip_value 0 0",f.game.state()->account.bank);
            h.set("t_accno_value 0 0",std::to_string(f.game.state()->account.number));
        }
        if (std::string_view(name) == "proxy") {
            h.set("amount_value 0 0", "17" + std::string(20, ' '));
            h.set("t_ip_value 0 0", std::string(22, 'b') + "é");
        }
        const auto before = f.record(); auto field = h.button("amount_value 0 0"); h.submit(); h.step(5000);
        require(f.record() == before, "Denied or failed presentation published a transfer");
        if (std::string_view(name).starts_with("bad-")) {
            require(h.error && h.button("amount_value 0 0") == field && !h.buttons.get("messagescreen_message"), "Failed result preflight lost the form or committed money");
            h.key(SDLK_TAB); require(h.buttons.highlighted() == h.button("s_accno_value -1 -1"), "Failed result preflight lost Tab order");
            h.click(std::string("cancel 3 -1 ") + Test::companyInternal);
            require(h.page->takeMenuRequest(), "Failed result preflight left unusable callbacks");
        } else require(h.messages.visible() && h.button("amount_value 0 0") == field, "Denied transfer retired form controls");
        if (std::string_view(name) == "proxy") require(h.messages.text() == "Denied access by Proxy server" &&
            h.button("amount_value 0 0")->caption == "17" + std::string(13, ' ') &&
            h.button("t_ip_value 0 0")->caption == std::string(22, 'b'), "Proxy denial lost native text or complete caption prefixes");
        if (std::string_view(name) == "missing") require(h.messages.text() == "This transfer is not available.", "Missing account bypassed the selected settlement rule");
    }
    Fixture persisted(root, data, base, font, "persist"); Harness h(*renderer, persisted); success(persisted, h);
    persisted.game.save(*persisted.shared->sessions, *persisted.shared->content);
    std::cout << "Transfer form parsing, native keyboard, default/custom outcomes, result preflight and saved Player evidence passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try { if (argc != 5 && argc != 6) return 2; run(argv[1], argv[2], argv[3], argv[4], argc == 6); return 0; }
    catch (const std::exception &why) { std::cerr << "Transfer UI " << stage << ": " << why.what() << '\n'; return 1; }
}
