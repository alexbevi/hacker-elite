// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Outcome = SessionBankTransferOutcome;
std::string stage = "permission vectors";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F &&operation) {
    bool failed = false;
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("transfer-access-private") == std::string_view::npos,
                "Private permission error escaped");
        failed = true;
    }
    require(failed, "Invalid or stale transfer succeeded");
}
struct Setup { std::int32_t level = 3; bool proxy = false, ownerAlias = false; };
struct Fixture {
    const ContentSet &content;
    SessionStorage storage;
    OnboardingProfile profile;
    GameSession game;
    Fixture(const ContentSet &c, const fs::path &home, Setup setup = {})
        : content(c), storage(home), profile{{"Agent", "transfer-session-private-key"}, {3, true},
              OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(c)} {
        stage = home.filename().string() + " creation";
        fs::create_directory(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(storage, content, profile, [&](auto) {
            auto state = createSession(content, profile,
                {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345));
            state.account.number = 50; state.codes.clear(); Test::addFinancialWorld(state);
            if (setup.ownerAlias) state.population->people.front().name = profile.registration.name;
            auto &computer = state.companyWorld->computers[1];
            computer.security.systems = {{1, 5, setup.proxy, false}};
            state.companyWorld->computers.back().security.systems = computer.security.systems;
            require(computer.records.setField(computer.records.first("Name", "50")->id, "Security",
                                              std::to_string(setup.level)), "Cannot set security");
            auto &bank = state.financial->banks.front().accounts;
            auto accounts = bank.entries();
            for (auto &account : accounts) {
                auto &owned = std::get<OwnedFinancialAccount>(account.value);
                if (account.number == 50) owned.balance = 1000;
                if (account.number == 6) owned.balance = 500;
            }
            bank = FinancialBank::restore(std::move(accounts), bank.previousNumber());
            return state;
        });
        game.publish(opening, content); game.state()->bootComplete = true;
        stage = home.filename().string() + " operations";
    }
    void connect(std::string bank = Test::companyInternal) {
        auto connection = game.prepareConnection({"127.0.0.1", std::move(bank)}, true, content);
        game.commitConnection(connection);
    }
    void login() {
        auto authentication = game.prepareAuthentication("50", "private-bank-password-50");
        require(authentication.has_value(), "Cannot authenticate customer");
        game.commitAuthentication(*authentication);
    }
};
const BankTransferRequest request{{Test::companyInternal, 6}, {Test::companyInternal, 3}, 17};
std::vector<std::uint8_t> record(const Fixture &fixture) {
    return encodeSessionRecord(*fixture.game.state(), fixture.content);
}
void outcome(Fixture &fixture, const BankTransferRequest &input, Outcome expected) {
    const auto before = record(fixture);
    auto change = fixture.game.prepareBankTransfer(input, fixture.content);
    require(change.outcome() == expected && (change.state() != nullptr) == (expected == Outcome::Transferred),
            "Incorrect permission or settlement outcome");
    require(record(fixture) == before, "Preparation changed the accepted world");
    const auto after = change.state() ? encodeSessionRecord(*change.state(), fixture.content) : before;
    fixture.game.commitBankTransfer(change, fixture.content);
    require(!change.state() && record(fixture) == after, "Publication differs from the preflight candidate");
    rejects([&] { fixture.game.commitBankTransfer(change, fixture.content); });
    require(record(fixture) == after, "Consumed publication changed accepted state");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restore) {
    IcuData icu(data);
    const auto content = ContentSet::load({base, root / "no-offers"}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / "no-offers", root / name}, &icu); };
    if (restore) {
        const auto changed = selected("deny");
        const OnboardingProfile profile{{"Agent", "transfer-session-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
        const SessionStorage storage(root / "persisted");
        const auto saved = storage.load(profile, changed);
        require(saved.has_value(), "Missing saved transfer");
        auto disconnected = saved->state;
        disconnected.connected = false;
        disconnected.route = {"127.0.0.1"};
        const auto expectedOpening = encodeSessionRecord(disconnected, changed);
        const auto unavailable = selected("module");
        auto inspection = prepareSession(storage, unavailable, profile, {});
        require(encodeSessionRecord(*inspection.state(), unavailable) == expectedOpening,
                "Inspection activated transfer permission or changed saved facts");
        const auto &state = saved->state;
        require(state.financialAccount(request.source)->balance == 483 &&
                    state.financialAccount(request.destination)->balance == INT32_MIN + 16,
                "Restart lost transferred balances");
        const auto &entry = state.findFinancialBank(request.source.bank)->find(request.source.number)->value;
        const auto &logs = std::get<OwnedFinancialAccount>(entry).logs.entries();
        require(logs.size() == 1 && logs.back().original && logs.back().original->owner == "PLAYER" &&
                    logs.back().original == logs.back().visible,
                "Restart lost the actual Player's original evidence");
        auto opening = prepareSession(storage, changed, profile, {});
        require(encodeSessionRecord(*opening.state(), changed) == expectedOpening, "Opening replayed a transfer or rule");
        GameSession game; game.publish(opening, changed);
        require(!game.remotePrincipal() && !game.remoteBankTransferSource() && !game.state()->connected,
                "Restart recreated transient transfer authority");
        auto connection = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, changed);
        game.commitConnection(connection);
        auto authentication = game.prepareAuthentication("50", "private-bank-password-50");
        require(authentication.has_value(), "Changed permission lost numeric login");
        game.commitAuthentication(*authentication);
        const auto before = encodeSessionRecord(*game.state(), changed);
        auto denied = game.prepareBankTransfer(request, changed);
        require(denied.outcome() == Outcome::AccessDenied, "Restart ignored the current permission provider");
        game.commitBankTransfer(denied, changed);
        require(encodeSessionRecord(*game.state(), changed) == before && storage.load(profile, changed)->record == saved->record,
                "Changed permission or read-only continuation changed saved money");
        return;
    }
    for (const auto level : {0, 10, 11, INT32_MAX})
        for (const bool source : {false, true}) for (const bool proxy : {false, true}) {
            const auto expected = level > 10 ? BankTransferAccess::AccessDenied :
                !source && proxy ? BankTransferAccess::ProxyDenied : BankTransferAccess::Allowed;
            require(bankTransferAccess(content, {.security = level, .sourcePlayer = source, .proxyRunning = proxy}) == expected, "Native permission branch differs");
        }
    rejects([&] { bankTransferAccess(content, {.security = -1}); });
    for (const auto *name : {"error", "module", "invalid", "budget", "feature"}) {
        const auto broken = selected(name);
        const auto cancelled = std::make_shared<std::atomic_bool>(std::string_view(name) == "module");
        rejects([&] { bankTransferAccess(broken, {.security = 3}); });
        if (std::string_view(name) == "budget") {
            try { bankTransferAccess(broken, {.security = 3}); }
            catch (const ScriptError &error) { require(error.reason == ScriptFailure::Instructions, "Lost script failure category"); }
        }
        rejects([&] { bankTransferAccess(broken, {.security = 3}, cancelled); });
    }
    for (const auto *name : {"signature", "schema"})
        rejects([&] { bankTransferAccess(selected(name), {.security = 3}); });
    const auto fresh = selected("fresh");
    require(bankTransferAccess(fresh, {.security = 3}) == BankTransferAccess::Allowed &&
                bankTransferAccess(fresh, {.security = 3}) == BankTransferAccess::Allowed,
            "Permission invocation reused a VM");
    Fixture ordinary(content, root / "ordinary");
    ordinary.connect();
    outcome(ordinary, request, Outcome::AccessDenied);
    ordinary.login();
    require(ordinary.game.remoteBankTransferSource()->reference.number == 50, "Wrong initial source account");
    { auto dropped = ordinary.game.prepareBankTransfer(request, content); require(dropped.state(), "Missing private candidate"); }
    require(ordinary.game.state()->financialAccount(request.source)->balance == 500, "Dropped preflight published money");
    auto first = ordinary.game.prepareBankTransfer(request, content);
    auto second = ordinary.game.prepareBankTransfer(request, content);
    auto moved = std::move(first);
    require(!first.state(), "Move retained a usable command");
    const auto expected = encodeSessionRecord(*moved.state(), content);
    ordinary.game.commitBankTransfer(moved, content);
    require(record(ordinary) == expected && ordinary.game.state()->financialAccount({Test::companyInternal, 50})->balance == 1000 &&
                ordinary.game.remoteBankTransferSource()->reference.number == 50,
            "Transfer replaced the edited source with the login or revoked customer authority");
    rejects([&] { ordinary.game.commitBankTransfer(second, content); });
    require(record(ordinary) == expected, "Stale duplicate published money");
    auto bad = request; bad.source.bank = ordinary.game.state()->account.bank;
    rejects([&] { ordinary.game.prepareBankTransfer(bad, content); });
    auto refused = request; refused.amount = 1000;
    outcome(ordinary, refused, Outcome::Refused);
    auto missing = request; missing.source.number = 999;
    outcome(ordinary, missing, Outcome::Refused);
    const FinancialAccountReference current{ordinary.game.state()->account.bank, 50};
    outcome(ordinary, {request.source, current, 1}, Outcome::Transferred);

    Fixture proxy(content, root / "proxy", {3, true, false}); proxy.connect(); proxy.login();
    outcome(proxy, request, Outcome::ProxyDenied);
    const auto bypassed = selected("bypass");
    Fixture bypass(bypassed, root / "bypass-world", {.proxy = true}); bypass.connect(); bypass.login();
    outcome(bypass, request, Outcome::Transferred);
    Fixture alias(content, root / "alias", {.proxy = true, .ownerAlias = true}); alias.connect(); alias.login();
    outcome(alias, request, Outcome::ProxyDenied);
    Fixture playerSource(content, root / "player-source", {.proxy = true});
    playerSource.connect(playerSource.game.state()->account.bank);
    auto playerLogin = playerSource.game.prepareAuthentication("50", playerSource.profile.registration.password);
    require(playerLogin.has_value(), "Cannot authenticate registered account");
    playerSource.game.commitAuthentication(*playerLogin);
    outcome(playerSource, {current, request.source, 1}, Outcome::Transferred);
    const auto allow = selected("allow");
    Fixture custom(allow, root / "custom", {3, true, false}); custom.connect(); custom.login();
    outcome(custom, request, Outcome::Transferred);
    const auto deny = selected("deny");
    Fixture denied(deny, root / "denied"); denied.connect(); denied.login();
    outcome(denied, request, Outcome::AccessDenied);
    const auto noManage = selected("no-manage");
    Fixture managed(noManage, root / "managed"); managed.connect(); managed.login();
    require(managed.game.remoteBankAccount().has_value() && !managed.game.remoteBankTransferSource(), "Read grant bypassed management permission");
    outcome(managed, request, Outcome::AccessDenied);
    for (const auto *name : {"error", "settlement-error"}) {
        const auto broken = selected(name);
        Fixture fixture(broken, root / (std::string(name) + "-world")); fixture.connect(); fixture.login();
        const auto before = record(fixture);
        rejects([&] { fixture.game.prepareBankTransfer(request, broken); });
        require(record(fixture) == before, "Provider failure published state or fell back");
    }
    for (const auto *reason : {"world", "login", "disconnect", "security", "cancel", "tasks", "reset", "owner", "selection"}) {
        Fixture fixture(content, root / reason); fixture.connect(); fixture.login();
        const auto cancellation = std::make_shared<std::atomic_bool>(false);
        auto change = fixture.game.prepareBankTransfer(request, content, cancellation);
        const std::string_view name(reason);
        if (name == "world") ++fixture.game.state()->date;
        if (name == "login") fixture.login();
        if (name == "disconnect") {
            auto connection = fixture.game.prepareConnection({"127.0.0.1"}, false, content);
            fixture.game.commitConnection(connection);
        }
        if (name == "security") {
            auto update = fixture.game.prepareSecurity(SecurityEvent::EndTrace); fixture.game.commitSecurity(update);
        }
        if (name == "cancel") cancellation->store(true);
        if (name == "tasks") fixture.game.tasks()->cancel();
        if (name == "reset") fixture.game.reset();
        const auto before = fixture.game.state() ? record(fixture) : std::vector<std::uint8_t>{};
        if (name == "owner") {
            const auto other = record(ordinary);
            rejects([&] { ordinary.game.commitBankTransfer(change, content); });
            require(record(ordinary) == other, "Foreign command changed the other session");
        }
        else rejects([&] { fixture.game.commitBankTransfer(change, name == "selection" ? allow : content); });
        require(!fixture.game.state() || record(fixture) == before, "Stale/cancelled publication changed state");
    }
    const auto brokenSecurity = selected("security-error");
    Fixture failedOwner(brokenSecurity, root / "security-owner"); failedOwner.connect(); failedOwner.login();
    auto pending = failedOwner.game.prepareBankTransfer(request, brokenSecurity);
    const auto beforeFailure = record(failedOwner);
    rejects([&] { (void)failedOwner.game.prepareSecurity(SecurityEvent::EndTrace); });
    rejects([&] { failedOwner.game.commitBankTransfer(pending, brokenSecurity); });
    require(record(failedOwner) == beforeFailure, "Failed security owner published money or evidence");
    Fixture persisted(content, root / "persisted"); persisted.connect(); persisted.login();
    outcome(persisted, request, Outcome::Transferred);
    persisted.game.save(persisted.storage, content);
    std::cout << "Selected transfer permissions, edited source, Proxy, atomic publication, stale guards and saved Player evidence passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try { if (argc != 4 && argc != 5) return 2; run(argv[1], argv[2], argv[3], argc == 5); return 0; }
    catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
