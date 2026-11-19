// SPDX-License-Identifier: GPL-3.0-or-later
#include "session_account_fixture.h"
#include "financial_world_fixture.h"
#include "password_child_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
struct Fixture {
    const ContentSet &content;
    SessionStorage storage;
    OnboardingProfile profile;
    GameSession game;
    Fixture(const ContentSet &c, const fs::path &home, int level = 3, int phase = 2, bool administrator = false,
            std::string_view name = {})
        : content(c), storage(home), profile{{"Agent", "bank-access-private-key"},
                                             {3, true},
                                             OnboardingProfile::Stage::GatewaySelected,
                                             captureOnboardingIdentity(c)} {
        fs::create_directory(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Cannot create account checkpoint");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.account.number = 50;
        state.codes.clear();
        Test::addFinancialWorld(state);
        state.missionBoard.emplace();
        for (const auto &mission : state.missions)
            state.missionBoard->nextMissionId = std::max(
                state.missionBoard->nextMissionId, std::uint64_t(mission.id) + 1);
        state.account.logs.append({state.date, "unknown", "Agent", 1, 0,
            {"org.hackerelite.base:software.market", "org.hackerelite.base:software.market.charge.description", {}}});
        auto &computer = state.companyWorld->computers[1];
        if (administrator) {
            computer.cypherDifficulty = 300;
            computer.highSecurity = std::vector<SessionSecurityChallenge>{
                {SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}};
            computer.passwordChallenge = SessionPasswordChallenge{"captured-bank-admin", 300};
        }
        require(computer.records.setField(computer.records.first("Name", "50")->id, "Security",
                                          std::to_string(level)),
                "Cannot set fixture security");
        if (!name.empty()) {
            for (const auto number : {"50", "6"}) {
                const auto id = computer.records.first("Account Number", number)->id;
                require(computer.records.setField(id, "Name", std::string(name)), "Cannot rename bank fixture");
                if (std::string_view(number) == "6")
                    require(computer.records.setField(id, "Security", "7"), "Cannot set named account security");
            }
        }
        if (phase == 0)
            state.financial.reset();
        else if (phase == 1)
            state.financial.emplace();
        storage.save(state, content);
        auto opening = prepareSession(storage, content, profile, {});
        game.publish(opening, content);
        game.state()->bootComplete = true;
    }
    void connect(std::string address = Test::companyInternal) {
        auto connection = game.prepareConnection({"127.0.0.1", std::move(address)}, true, content);
        game.commitConnection(connection);
        require(!game.remoteBankAccount() && !game.remoteBankStatement(),
                "Connection alone granted account or statement access");
    }
    void login(std::string_view password = "private-bank-password-50") {
        auto prepared = game.prepareAuthentication("50", password);
        require(prepared.has_value(), "Canonical numeric credentials failed");
        require(!game.remoteBankAccount() && !game.remoteBankStatement(),
                "Unpublished authentication exposed account or statement data");
        game.commitAuthentication(*prepared);
    }
};
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    if (restart) {
        const auto changed = selected("deny");
        const OnboardingProfile profile{{"Agent", "bank-access-private-key"},
                                        {3, true},
                                        OnboardingProfile::Stage::GatewayConnected,
                                        captureOnboardingIdentity(content)};
        const SessionStorage storage(root / "persisted");
        const auto saved = storage.load(profile, changed);
        require(saved.has_value(), "Missing saved account checkpoint");
        auto opening = prepareSession(storage, changed, profile, {});
        require(encodeSessionRecord(*opening.state(), changed) == saved->record,
                "Read-only restore altered the complete record");
        GameSession game;
        game.publish(opening, changed);
        require(!game.remoteBankAccount() && !game.remoteBankStatement() &&
                    !game.remotePrincipal() && !game.state()->connected,
                "Restore recreated a transient bank grant");
        auto connection = game.prepareConnection({"127.0.0.1", Test::companyInternal}, true, changed);
        game.commitConnection(connection);
        auto login = game.prepareAuthentication("50", "private-bank-password-50");
        require(login.has_value(), "Changed permission provider lost canonical login");
        game.commitAuthentication(*login);
        require(!game.remoteBankAccount() && !game.remoteBankStatement() &&
                    storage.load(profile, changed)->record == saved->record,
                "Changed live permission was ignored or wrote saved accounts");
        for (const auto *rules : {&content, &changed}) {
            const SessionStorage namedStorage(root / "named-persisted");
            const auto captured = namedStorage.load(profile, *rules);
            require(captured.has_value(), "Missing named-account checkpoint");
            auto restored = prepareSession(namedStorage, *rules, profile, {});
            require(encodeSessionRecord(*restored.state(), *rules) == captured->record,
                    "Restore changed named credentials or account order");
            GameSession named;
            named.publish(restored, *rules);
            auto connection = named.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *rules);
            named.commitConnection(connection);
            auto login = named.prepareAuthentication("Shared.name", "private-bank-password-6");
            require(login && login->principal() == RemotePrincipal{"Shared.name", 7},
                    "Restore lost the joint named-credential match");
            named.commitAuthentication(*login);
            const auto account = named.remoteBankAccount();
            require(account.has_value() == (rules == &content) &&
                        (!account || account->reference.number == 50) &&
                        namedStorage.load(profile, *rules)->record == captured->record,
                    "Restored named lookup ignored bank order, selected permission or storage integrity");
        }
        std::cout
            << "Fresh bank restore retained exact financial facts and required new selected authorization\n";
        return;
    }
    {
        Fixture protectedBank(content, root / "bank-with-parent", 3, 2, true);
        protectedBank.connect();
        const auto before = encodeSessionRecord(*protectedBank.game.state(), content);
        const auto requirements = protectedBank.game.state()->findComputer(Test::companyInternal)->highSecurity;
        const auto score = protectedBank.game.state()->highSecurityHacks;
        const auto page = std::make_shared<Test::PasswordChildView>(&protectedBank.game);
        bool rejected = false;
        try { protectedBank.game.prepareAuthentication("50", "private-bank-password-50", page); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && encodeSessionRecord(*protectedBank.game.state(), content) == before,
                "Customer UserID could impersonate the separate administrator password child");
        auto customer = protectedBank.game.prepareAuthentication("50", "private-bank-password-50");
        require(customer && protectedBank.game.permitsRemote(*customer, RemoteOperation::ReadBankAccount) &&
                    !protectedBank.game.permitsRemote(*customer, RemoteOperation::ReadLogs) &&
                    encodeSessionRecord(*protectedBank.game.state(), content) == before,
                "Captured administrator requirements changed customer admission or granted bank Logs");
        protectedBank.game.commitAuthentication(*customer);
        require(protectedBank.game.remotePrincipal() && protectedBank.game.remoteBankAccount() &&
                    protectedBank.game.state()->findComputer(Test::companyInternal)->highSecurity == requirements &&
                    protectedBank.game.state()->highSecurityHacks == score,
                "Customer login became partial or completed an administrator requirement");
    }
    {
        Fixture named(content, root / "named-persisted", 3, 2, false, "Shared.name");
        named.connect();
        require(!named.game.prepareAuthentication("50", "private-bank-password-50"),
                "Renamed bank login still used its account number");
        auto login = named.game.prepareAuthentication("Shared;name", "private-bank-password-6");
        require(login && login->principal() == RemotePrincipal{"Shared;name", 7},
                "Named bank login did not select the matching password row");
        named.game.commitAuthentication(*login);
        const auto before = encodeSessionRecord(*named.game.state(), content);
        const auto account = named.game.remoteBankAccount();
        const auto statement = named.game.remoteBankStatement();
        require(account && statement && account->reference == FinancialAccountReference{Test::companyInternal, 50} &&
                    account->balance == -200 && statement->reference == account->reference &&
                    encodeSessionRecord(*named.game.state(), content) == before,
                "Bank read did not use the first normalized Name match independently of the accepted password row");
        auto home = named.game.prepareConnection({"127.0.0.1"}, false, content);
        named.game.commitConnection(home);
        named.game.save(named.storage, content);
    }
    Fixture ordinary(content, root / "ordinary");
    require(ordinary.game.state()->findComputer(Test::companyInternal)->highSecurity ==
                std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10},
                    {SecurityChallengeKind::Voice, 10}, {SecurityChallengeKind::Cypher, 10}} &&
                ordinary.game.state()->findComputer(Test::companyInternal)->cypherDifficulty == 300,
            "Normal opening did not prepare the bank's separate three-child administrator setup");
    const auto finance = ordinary.game.state()->account;
    ordinary.connect();
    require(!ordinary.game.prepareAuthentication("Saved owner é", "private-bank-password-50") &&
                !ordinary.game.prepareAuthentication("50", "wrong"),
            "Owner text or wrong password authenticated");
    ordinary.login();
    const auto before = encodeSessionRecord(*ordinary.game.state(), content);
    const auto read = ordinary.game.remoteBankAccount();
    const auto statement = ordinary.game.remoteBankStatement();
    const auto &rawLogs = std::get<OwnedFinancialAccount>(
        ordinary.game.state()->findFinancialBank(Test::companyInternal)->find(50)->value).logs;
    require(statement == std::optional(RemoteBankStatement{
                {Test::companyInternal, 50}, "Fixture Company", rawLogs}),
            "Statement lost sparse originals, raw data or canonical bank/account identity");
    require(read == std::optional(RemoteBankAccount{
                        {Test::companyInternal, 50}, "Saved owner é", "Fixture Company", -200, 3000}) &&
                ordinary.game.bankLoanRate(read->loan) == 20 && ordinary.game.state()->account == finance &&
                encodeSessionRecord(*ordinary.game.state(), content) == before,
            "Remote numeric account read changed Finance, world/RNG, or returned the wrong owner/terms");
    auto &bank = ordinary.game.state()->financial->banks[0].accounts;
    auto entries = bank.entries();
    std::get<OwnedFinancialAccount>(entries[0].value).balance = -900;
    std::get<OwnedFinancialAccount>(entries[0].value).logs.append(
        {ordinary.game.state()->date, Test::companyInternal, "Later actor", 7, 0,
         {std::string("77.8.9.12 700"), std::string("500"), std::nullopt}});
    bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
    require(ordinary.game.remoteBankAccount()->balance == -900 && read->balance == -200,
            "Account read cached stale money or returned borrowed storage");
    require(std::get<AccessLogBank>(ordinary.game.remoteBankStatement()->logs).entries().size() == 4 &&
                std::get<AccessLogBank>(statement->logs).entries().size() == 3,
            "Statement cached stale logs or returned borrowed storage");
    ordinary.connect(finance.bank);
    ordinary.login("bank-access-private-key");
    const auto current = ordinary.game.remoteBankAccount();
    const auto currentStatement = ordinary.game.remoteBankStatement();
    require(current && current->reference == FinancialAccountReference{finance.bank, 50} &&
                current->owner == "Agent" && current->balance == finance.balance &&
                current->loan == finance.loan && ordinary.game.state()->account == finance,
            "Equal numbers at different banks aliased, or remote access retargeted Finance");
    require(currentStatement == std::optional(RemoteBankStatement{
                {finance.bank, 50}, "Fixture Company", finance.logs}),
            "Current statement duplicated raw log storage or discarded catalog recipes");
    ordinary.game.state()->account.balance += 123;
    auto changedLogs = ordinary.game.state()->account.logs.entries();
    std::get<SessionAccountLog>(*changedLogs.front().visible).owner = "changed";
    ordinary.game.state()->account.logs = SessionAccountLogBank::restore(std::move(changedLogs));
    require(ordinary.game.remoteBankAccount()->balance == finance.balance + 123,
            "Current account tag duplicated live money");
    require(Test::catalogAccountLog(std::get<SessionAccountLogBank>(ordinary.game.remoteBankStatement()->logs), 0).owner == "changed" &&
                Test::catalogAccountLog(std::get<SessionAccountLogBank>(currentStatement->logs), 0).owner == "Agent",
            "Current statement cached live recipes or returned a borrowed purchase-log entry");
    ordinary.game.state()->account.logs = {};
    const auto emptyCurrent = ordinary.game.remoteBankStatement();
    require(emptyCurrent && std::get<SessionAccountLogBank>(emptyCurrent->logs).empty(),
            "Known-empty current statement was confused with unavailable data");
    ordinary.game.state()->route.back() = Test::companyInternal;
    require(!ordinary.game.remoteBankAccount() && !ordinary.game.remoteBankStatement(),
            "Forged route retained a different bank's grant");
    for (const auto level : {10, 11}) {
        Fixture boundary(content, root / ("level-" + std::to_string(level)), level);
        boundary.connect();
        boundary.login();
        require(boundary.game.remoteBankAccount().has_value() == (level == 10),
                "Customer menu threshold is not inclusive 10");
        require(boundary.game.remoteBankStatement().has_value() == (level == 10),
                "Statement permission threshold is not inclusive 10");
    }
    for (const auto phase : {0, 1}) {
        Fixture missing(content, root / ("phase-" + std::to_string(phase)), 3, phase);
        missing.connect();
        missing.login();
        require(!missing.game.remoteBankAccount() && !missing.game.remoteBankStatement(),
                "TYPE-8 credentials fabricated unknown/empty financial data");
        missing.connect(missing.game.state()->account.bank);
        const auto before = encodeSessionRecord(*missing.game.state(), content);
        const auto page = std::make_shared<Test::PasswordChildView>(&missing.game);
        bool rejected = false;
        try { missing.game.prepareAuthentication("50", "bank-access-private-key", page); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && encodeSessionRecord(*missing.game.state(), content) == before,
                "Missing financial history turned Player-bank UserID into an administrator child");
        missing.login("bank-access-private-key");
        require(missing.game.remotePrincipal() && !missing.game.remoteBankAccount() && !missing.game.remoteBankStatement() &&
                    missing.game.state()->findComputer(missing.game.state()->account.bank)->highSecurity ==
                        std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 10},
                            {SecurityChallengeKind::Voice, 10}, {SecurityChallengeKind::Cypher, 10}},
                "Player-bank customer entry fabricated financial facts or completed a parent requirement");
    }
    Fixture empty(content, root / "empty");
    empty.connect();
    auto emptyLogin = empty.game.prepareAuthentication("3", "private-bank-password-3");
    require(emptyLogin.has_value(), "Known-empty account could not authenticate");
    empty.game.commitAuthentication(*emptyLogin);
    const auto emptyStatement = empty.game.remoteBankStatement();
    require(emptyStatement && emptyStatement->reference.number == 3 &&
                std::get<AccessLogBank>(emptyStatement->logs).entries().empty(),
            "Prepared-empty statement was confused with unavailable data");
    Fixture malformed(content, root / "malformed");
    malformed.connect();
    malformed.login();
    auto &malformedRecords = malformed.game.state()->companyWorld->computers[1].records;
    for (const auto *key : {"3", "050", "not-a-number"}) {
        malformedRecords.setField(malformedRecords.first("Name", "50")->id, "Account Number", key);
        require(!malformed.game.remoteBankStatement() && !malformed.game.remoteBankAccount(),
                "Changed/malformed account key selected a foreign account or current fallback");
    }
    Fixture stale(content, root / "stale");
    stale.connect();
    stale.login();
    const auto epoch = stale.game.remoteAccessEpoch();
    auto &records = stale.game.state()->companyWorld->computers[1].records;
    records.setField(records.first("Name", "50")->id, "Password", "changed");
    require(!stale.game.remoteBankStatement() && !stale.game.remoteBankAccount() &&
                stale.game.remoteAccessEpoch() > epoch,
            "Changed canonical credentials retained a bank read grant");
    const auto allowed = selected("allow");
    Fixture custom(allowed, root / "custom", 11);
    custom.connect();
    custom.login();
    require(custom.game.remoteBankAccount().has_value(), "C++ duplicated the default security threshold");
    require(custom.game.remoteBankStatement().has_value(), "C++ duplicated the statement security threshold");
    for (const auto *name : {"statement-only", "account-only"}) {
        const auto independent = selected(name);
        Fixture scope(independent, root / name, 11);
        scope.connect();
        scope.login();
        require(scope.game.remoteBankAccount().has_value() == (std::string_view(name) == "account-only") &&
                    scope.game.remoteBankStatement().has_value() == (std::string_view(name) == "statement-only"),
                "Account and statement permissions were coupled");
    }
    const auto alias = selected("alias");
    Fixture foreign(alias, root / "foreign");
    foreign.connect();
    foreign.login();
    require(!foreign.game.remoteBankAccount() && !foreign.game.remoteBankStatement(),
            "Custom principal without an Account Number resolved another account");
    const auto broken = selected("error");
    Fixture error(broken, root / "failed");
    error.connect();
    error.login();
    const auto unchanged = encodeSessionRecord(*error.game.state(), broken);
    bool failed = false;
    try {
        (void)error.game.remoteBankAccount();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("bank-access-private-marker") == std::string_view::npos,
                "Private permission payload escaped");
        failed = true;
    }
    require(failed && !error.game.remotePrincipal() &&
                encodeSessionRecord(*error.game.state(), broken) == unchanged,
            "Permission error fell back, retained a grant or changed canonical accounts");
    Fixture statementError(broken, root / "statement-failed");
    statementError.connect();
    statementError.login();
    const auto statementBefore = encodeSessionRecord(*statementError.game.state(), broken);
    failed = false;
    try {
        (void)statementError.game.remoteBankStatement();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("bank-access-private-marker") == std::string_view::npos,
                "Private statement permission payload escaped");
        failed = true;
    }
    require(failed && !statementError.game.remotePrincipal() &&
                encodeSessionRecord(*statementError.game.state(), broken) == statementBefore,
            "Statement failure fell back, retained a grant or changed world/RNG");
    Fixture saved(content, root / "persisted");
    saved.connect();
    saved.login();
    require(saved.game.remoteBankAccount().has_value(), "Cannot read account before saving");
    auto disconnected = saved.game.prepareConnection({"127.0.0.1"}, false, content);
    saved.game.commitConnection(disconnected);
    require(!saved.game.remoteBankAccount() && !saved.game.remoteBankStatement(),
            "Disconnect retained account authority");
    saved.game.save(saved.storage, content);
    std::cout << "Numeric customer principals, exact bank/account reads, Lua permissions, scope retirement "
                 "read-only money and raw/current statement snapshots passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4 && argc != 5)
            return 2;
        run(argv[1], argv[2], argv[3], argc == 5);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Financial access: " << e.what() << '\n';
        return 1;
    }
}
