// SPDX-License-Identifier: GPL-3.0-or-later
#include "session_account_fixture.h"
#include "software_market_world_fixture.h"
#include "content/sha256.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected purchase rejection");
}
struct Fixture {
    const ContentSet &content;
    std::filesystem::path home;
    OnboardingProfile profile;
    GameSession session;
    Fixture(const ContentSet &selected, std::filesystem::path directory, ScriptCancellation cancellation = {})
        : content(selected), home(std::move(directory)), profile{{"Agent", "market-private-key"},
                                                                 {3, true},
                                                                 OnboardingProfile::Stage::GatewaySelected,
                                                                 captureOnboardingIdentity(content)} {
        std::filesystem::create_directory(home);
        const OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                "Cannot create profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(
            SessionStorage(home), content, profile,
            [&](ScriptCancellation token) {
                return createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                     SessionRandom(12345), token);
            },
            cancellation);
        session.publish(opening, content);
        session.state()->bootComplete = true;
    }
    void login() {
        auto route = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, content);
        session.commitConnection(route);
        auto login = session.prepareAuthentication("Agent", "market-private-key");
        require(bool(login), "Cannot authenticate market fixture");
        session.commitAuthentication(*login);
    }
    SessionSoftwarePurchase prepare(std::string_view id, int version = 1) {
        return session.prepareSoftwarePurchase(id, version, content);
    }
    std::optional<FileId> buy(std::string_view id, int version = 1) {
        auto pending = prepare(id, version);
        require(pending.outcome() == SoftwarePurchaseOutcome::Purchased, "Expected successful purchase");
        const auto file = pending.file();
        session.commitSoftwarePurchase(pending, content);
        require(!pending.state(), "Consumed purchase retained preview state");
        rejects([&] { session.commitSoftwarePurchase(pending, content); });
        return file;
    }
};
void balanceChanges(const IcuData &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    for (const auto variant : {"default", "overdraft", "suppress-fine", "balance-error", "assignment-error"}) {
        const auto content = std::string_view(variant) == "default" ? ContentSet::load({base}, &data)
            : ContentSet::load({base, root / variant}, &data);
        Fixture live(content, root / (std::string(variant) + "-balance"));
        Test::addFinancialMarketWorld(*live.session.state());
        live.session.save(SessionStorage(live.home), content);
        auto ready = prepareSession(SessionStorage(live.home), content, live.profile, {});
        live.session.publish(ready, content);
        live.login();
        auto &state = *live.session.state();
        state.account.balance = 1000;
        const bool aggregate = std::string_view(variant) == "default";
        if (aggregate) {
            auto &bank = state.financial->banks.front().accounts;
            auto entries = bank.entries();
            for (auto &entry : entries) if (entry.number == 3) entry.value = PlayerFinancialAccount{5000,0,{}};
            bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
            auto &former = state.financial->people[1]; former.accounts.clear(); former.currentAccount.reset();
            state.financial->playerAccounts->push_back({Test::companyInternal,3});
        }
        state.validate(content);
        const auto original = encodeSessionRecord(state, content);
        if (std::string_view(variant).ends_with("error")) {
            rejects([&] { live.prepare("password-breaker"); });
            require(encodeSessionRecord(state, content) == original, "Late balance child failure installed software or charged money");
            continue;
        }
        auto pending = live.prepare("password-breaker");
        const bool suppressed = std::string_view(variant) == "suppress-fine";
        require(pending.outcome() == SoftwarePurchaseOutcome::Purchased && pending.state()->account.balance == -500 &&
                pending.state()->account.logs.size() == state.account.logs.size()+1 &&
                pending.state()->missions.size() == state.missions.size() + (suppressed ? 0 : 1) &&
                encodeSessionRecord(state, content) == original,
            "Purchase did not prepare the selected current-account debit and fine atomically");
        if (!suppressed) {
            const auto &fine = *pending.state()->missions.back().fine;
            require(fine.amount == 500 && fine.payer == "Agent" &&
                    fine.dueDate == ((std::uint64_t(state.date)+604800)/86400)*86400 &&
                    pending.state()->missionBoard->nextMissionId == state.missionBoard->nextMissionId+1 &&
                    pending.state()->randomSeed != state.randomSeed,
                "Live purchase lost the native overdraft fine, ID or RNG");
        }
        const auto prepared = *pending.state();
        const auto generation = state.generation;
        live.session.save(SessionStorage(live.home), content);
        live.session.commitSoftwarePurchase(pending, content);
        require(state.sameWorld(prepared) && state.generation == generation+1,
            "Purchase publication lost balance effects or rewound transport generation");
        require(!aggregate || std::get<PlayerFinancialAccount>(state.financial->banks.front().accounts.find(3)->value).balance == 5000,
            "Purchase debited the linked aggregate instead of the current account");
        live.session.save(SessionStorage(live.home), content);
        auto opened = prepareSession(SessionStorage(live.home), content, live.profile, {});
        GameSession replay; replay.publish(opened, content);
        require(replay.state()->account == state.account && replay.state()->financial == state.financial &&
                replay.state()->gateway == state.gateway && replay.state()->missions == state.missions &&
                replay.state()->randomSeed == state.randomSeed && replay.state()->worldSchedule == state.worldSchedule,
            "Saved software purchase changed linked accounts, money, software, fine, RNG or daily cursor");
        if (aggregate) for (int changed=0; changed<4; ++changed) {
            auto stale = live.prepare("file-copier");
            const auto before = state;
            if (changed == 0) {
                SessionRandom changedRandom(state.randomSeed);
                changedRandom.draw(0, 0);
                state.randomSeed = changedRandom.state();
            }
            if (changed==1) ++state.missionBoard->nextMissionId;
            if (changed==2) ++state.worldSchedule->nextSequence;
            if (changed==3) {
                auto &bank = state.financial->banks.front().accounts;
                auto entries = bank.entries();
                for (auto &entry : entries) if (entry.number == 3) ++std::get<PlayerFinancialAccount>(entry.value).balance;
                bank = FinancialBank::restore(std::move(entries), bank.previousNumber());
            }
            const auto bytes = encodeSessionRecord(state, content);
            rejects([&] { live.session.commitSoftwarePurchase(stale, content); });
            require(encodeSessionRecord(state, content) == bytes, "Stale whole-world purchase published partial effects");
            state = before;
        }
    }
}
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &evidence, const std::filesystem::path &example) {
    const auto content = ContentSet::load({base}, &data);
    balanceChanges(data, base, root);
    SoftwareMarket market(content);
    nlohmann::json native;
    std::ifstream(evidence) >> native;
    require(market.products().size() == 27, "Native products omitted");
    std::size_t total = 0;
    for (std::size_t i = 0; i < market.products().size(); ++i) {
        const auto &product = market.products()[i];
        const auto &expected = native.at("products").at(i);
        require(product.title == expected.at("title").get<std::string>() &&
                    product.category == expected.at("software_type") &&
                    product.versions.size() == expected.at("versions").size(),
                "Native product order/category differs");
        for (std::size_t j = 0; j < product.versions.size(); ++j) {
            const auto &version = product.versions[j];
            const auto &value = expected.at("versions").at(j);
            require(version.version == value.at("version") && version.cost == value.at("cost_credits") &&
                        version.size == value.at("size_gq"),
                    "Native version values differ");
            require(
                ContentDetail::sha256(content.lookup(softwareMarketTarget, "en", version.description).message.text) ==
                    value.at("description_sha256").get<std::string>(),
                "Native description bytes differ");
            ++total;
        }
    }
    require(total == 73, "Native versions omitted");
    const auto decision = [&](std::string_view id, int v, int balance, bool space, bool analysis, bool lan) {
        std::vector<std::string> upgrades;
        if (analysis) upgrades.emplace_back("HUD_ConnectionAnalysis");
        if (lan) upgrades.emplace_back("HUD_LANView");
        return market.quote(content, id, v, balance, space, upgrades).outcome;
    };
    using O = SoftwarePurchaseOutcome;
    require(decision("password-breaker", 1, 3000, true, false, false) == O::Purchased &&
                decision("password-breaker", 1, 0, false, false, false) == O::Memory &&
                decision("password-breaker", 1, 0, true, false, false) == O::Credits,
            "Ordinary failure precedence differs");
    for (const auto id : {"firewall-bypass", "lan-probe"}) {
        require(decision(id, 1, 0, false, false, false) == O::Memory &&
                    decision(id, 1, 0, true, false, false) == O::Credits,
                "Prerequisite preceded capacity/funds");
    }
    require(decision("firewall-bypass", 1, 100000, true, false, false) == O::ConnectionAnalysis &&
                decision("lan-probe", 1, 100000, true, false, false) == O::LanView &&
                decision("firewall-bypass", 1, 100000, true, true, false) == O::Purchased &&
                decision("lan-probe", 1, 100000, true, false, true) == O::Purchased,
            "HUD prerequisites differ");
    require(decision("hud-lanview", 1, 0, false, false, false) == O::Memory &&
                decision("hud-lanview", 1, 0, true, false, false) == O::Credits &&
                decision("hud-lanview", 1, 100000, false, false, false) == O::Purchased,
            "HUD placement quirk differs");

    Fixture live(content, root / "live");
    rejects([&] { live.prepare("password-breaker"); });
    live.login();
    const auto before = encodeSessionRecord(*live.session.state(), content);
    {
        auto abandoned = live.prepare("password-breaker");
        require(abandoned.state()->account.balance == 1500 &&
                    encodeSessionRecord(*live.session.state(), content) == before,
                "Preparation charged or installed before publication");
    }
    require(encodeSessionRecord(*live.session.state(), content) == before, "Abandoned UI preflight changed live state");
    auto breaker = live.prepare("password-breaker");
    auto moved = std::move(breaker);
    rejects([&] { live.session.commitSoftwarePurchase(breaker, content); });
    const auto breakerId = moved.file();
    live.session.commitSoftwarePurchase(moved, content);
    const auto trackerId = live.buy("trace-tracker", 2);
    require(breakerId && trackerId && breakerId != trackerId, "Distinct purchases reused identity");
    auto &state = *live.session.state();
    require(state.account.balance == 900 && state.account.loan == 3000 && state.account.logs.size() == 2 &&
                state.gateway.files.find(*breakerId)->data == FileData{"Password_Breaker", 2, 2, 0, 0, 1, 4} &&
                state.gateway.files.find(*trackerId)->data == FileData{"Trace_Tracker", 2, 1, 0, 0, 2, 3},
            "Tutorial purchase state differs");
    const auto &log = Test::catalogAccountLog(state.account.logs, 0);
    require(log.date == state.date && log.source == "unknown" && log.owner == "Agent" && log.type == 1 &&
                log.suspicious == 0 &&
                formatSessionText(content, "en", log.description) == "Uplink Corporation Software sales" &&
                formatSessionText(content, "fr", log.description) ==
                    formatSessionText(content, "en", log.description),
            "Purchase log lost native fields or deferred localization");
    const auto declinedBefore = encodeSessionRecord(state, content);
    auto decline = live.prepare("password-breaker");
    require(decline.outcome() == O::Credits, "Insufficient credits purchased an item");
    live.session.commitSoftwarePurchase(decline, content);
    require(encodeSessionRecord(state, content) == declinedBefore, "Declined purchase changed state");
    state.account.balance = 100000;
    const auto duplicate = live.buy("password-breaker");
    require(duplicate && duplicate != breakerId, "Duplicate title did not create a separate instance");
    const auto filesBeforeHud = state.gateway.files;
    require(!live.buy("hud-connectionanalysis") && !live.buy("hud-connectionanalysis") &&
                state.gateway.upgrades == std::vector<std::string>{"HUD_ConnectionAnalysis"} &&
                state.gateway.files == filesBeforeHud && state.account.balance == 58500,
            "Repeated HUD purchase consumed memory, skipped charge or duplicated ownership");
    live.buy("firewall-bypass");
    for (int mutation = 0; mutation != 6; ++mutation) {
        auto pending = live.prepare("file-copier");
        switch (mutation) {
        case 0:
            ++state.account.balance;
            break;
        case 1:
            state.gateway.files.erase(*duplicate);
            break;
        case 2:
            ++state.date;
            break;
        case 3:
            state.gateway.upgrades.push_back("changed");
            break;
        case 4:
            live.login();
            break;
        case 5: {
            auto disconnect = live.session.prepareConnection({"127.0.0.1"}, false, content);
            live.session.commitConnection(disconnect);
            break;
        }
        }
        const auto mutated = encodeSessionRecord(state, content);
        rejects([&] { live.session.commitSoftwarePurchase(pending, content); });
        require(encodeSessionRecord(state, content) == mutated, "Stale purchase changed state");
        if (mutation == 5) live.login();
    }
    auto cancelled = live.prepare("file-copier");
    const auto cancellation = std::make_shared<std::atomic_bool>(true);
    const auto unchanged = encodeSessionRecord(state, content);
    rejects([&] { live.session.commitSoftwarePurchase(cancelled, content, cancellation); });
    rejects([&] { live.session.commitSoftwarePurchase(cancelled, content); });
    require(encodeSessionRecord(state, content) == unchanged, "Cancellation mutated purchase state");
    auto afterSave = live.prepare("file-copier");
    live.session.save(SessionStorage(live.home), content);
    live.session.commitSoftwarePurchase(afterSave, content);
    live.session.save(SessionStorage(live.home), content);
    const auto bank = state.gateway.files;
    const auto account = state.account;
    auto reopening = prepareSession(SessionStorage(live.home), content, live.profile, {});
    GameSession replay;
    replay.publish(reopening, content);
    require(replay.state()->gateway.files == bank && replay.state()->account == account && !replay.remotePrincipal(),
            "Purchase state did not survive a rule-free decode/session restart");
    auto invalidLog = *replay.state();
    auto invalidEntries = invalidLog.account.logs.entries();
    std::get<SessionAccountLog>(*invalidEntries[0].visible).type = 2;
    rejects([&] { SessionAccountLogBank::restore(invalidEntries); });
    invalidEntries = invalidLog.account.logs.entries();
    std::get<SessionAccountLog>(*invalidEntries[0].visible).description.key = "unowned:missing";
    invalidLog.account.logs = SessionAccountLogBank::restore(std::move(invalidEntries));
    rejects([&] { encodeSessionRecord(invalidLog, content); });

    const auto custom = ContentSet::load({base, example}, &data);
    Fixture changed(custom, root / "custom");
    changed.login();
    changed.buy("password-breaker");
    changed.buy("trace-tracker", 2);
    require(changed.session.state()->account.balance == 2100 && changed.session.state()->account.logs.size() == 2,
            "Custom catalogue prices were ignored");
    changed.session.save(SessionStorage(changed.home), custom);
    auto customOpening = prepareSession(SessionStorage(changed.home), custom, changed.profile, {});
    GameSession customReload;
    customReload.publish(customOpening, custom);
    require(customReload.state()->account == changed.session.state()->account, "Custom debit/log did not persist");
    require(formatSessionText(custom, "en", Test::catalogAccountLog(customReload.state()->account.logs, 0).description) ==
                "Custom software purchase",
            "Custom producer-owned log text did not survive restart");
    const auto priorLogs = state.account.logs;
    state.account.logs = SessionAccountLogBank::restore(std::vector<SessionAccountLogPair>(SessionAccountLogBank::maxSlots, priorLogs.entries().front()));
    const auto fullLog = encodeSessionRecord(state, content);
    rejects([&] { live.prepare("file-copier"); });
    require(encodeSessionRecord(state, content) == fullLog, "Full log partially charged or installed");
    state.account.logs = priorLogs;
    auto foreign = changed.prepare("file-copier");
    rejects([&] { live.session.commitSoftwarePurchase(foreign, content); });
    auto wrongContent = live.prepare("file-copier");
    rejects([&] { live.session.commitSoftwarePurchase(wrongContent, custom); });
    auto retired = live.prepare("file-copier");
    live.session.reset();
    rejects([&] { live.session.commitSoftwarePurchase(retired, content); });
    for (const auto name : {"bad-size", "bad-upgrade", "duplicate", "missing-text", "module-host", "schema",
                            "signature", "feature", "empty"}) {
        rejects([&] {
            const auto invalid = ContentSet::load({base, root / name}, &data);
            SoftwareMarket broken(invalid);
        });
    }
    for (const auto name : {"error", "wrong-result", "budget", "purchase-host", "overdraft", "no-memory",
                            "missing-price", "negative-price", "duplicate-price", "large-price", "invalid-outcome"}) {
        const auto selected = ContentSet::load({base, root / name}, &data);
        Fixture bad(selected, root / (std::string(name) + "-session"));
        bad.login();
        if (std::string_view(name) == "overdraft") bad.session.state()->account.balance = 0;
        if (std::string_view(name) == "no-memory") {
            bad.session.state()->gateway.files.format();
            bad.session.state()->gateway.files.insert({"Full", 1, 24, 0, 0, 1, 0});
        }
        const auto original = encodeSessionRecord(*bad.session.state(), selected);
        rejects([&] { bad.prepare("password-breaker"); });
        require(encodeSessionRecord(*bad.session.state(), selected) == original, "Failed provider partially purchased");
    }
    const auto token = std::make_shared<std::atomic_bool>(false);
    Fixture cancelledSession(content, root / "cancelled", token);
    cancelledSession.login();
    auto pending = cancelledSession.prepare("file-copier");
    token->store(true);
    rejects([&] { cancelledSession.session.commitSoftwarePurchase(pending, content); });
    std::cout << "Native catalogue, purchase precedence, atomic default/custom transactions and persisted logs pass\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6) return 2;
        const IcuData data{std::filesystem::path(argv[2])};
        run(std::filesystem::path(argv[1]), data, std::filesystem::path(argv[3]), std::filesystem::path(argv[4]),
            std::filesystem::path(argv[5]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
