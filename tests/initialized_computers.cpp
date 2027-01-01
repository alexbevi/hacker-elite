// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/initialized_computers.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <tuple>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string_view phase = "setup";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); }
    catch (const std::exception &error) {
        const std::string_view message(error.what());
        require(message.find("initialized-private-marker") == message.npos && message.find("initialized-private-code") == message.npos,
                "Initializer exposed private rule errors");
        return;
    }
    throw std::runtime_error("Expected initialized-computer rejection");
}
std::vector<std::uint8_t> bytes(const fs::path &path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root); profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot save initialized checkpoint");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base, root / "opening-policy"}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / "opening-policy", root / name}, &icu); };
    OnboardingProfile profile{{"Agent", "initialized-private-code"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const InitializedComputerSource unavailable = [](auto) -> std::vector<std::uint8_t> { throw std::runtime_error("Known facts read resources"); };
    if (restart) {
        const auto changed = selected("module-error");
        const SessionStorage storage(root / "saved");
        const auto loaded = storage.load(profile, changed);
        require(loaded && loaded->state.initializedWorld && loaded->state.initializedWorld->roles.size() == 6,
                "Fresh process lost initialized roles");
        const auto prepared = prepareInitializedComputers(changed, loaded->state, unavailable, true);
        require(encodeSessionRecord(prepared, changed) == loaded->record,
                "Known restored initialization activated a changed provider or changed canonical facts");
        std::cout << "Fresh process retained initialized roles/banks/flags/RNG without provider/resource execution or writes\n";
        return;
    }
    auto state = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(12345));
    Test::addCompanyWorld(state); state.generation = 1; state.randomSeed = 12345;
    state.date = GameDate::fromFields({2011, 2, 30, 1, 2, 3})->seconds();
    state.companyWorld->companies.push_back({"Government", "", "", 1, 5, 10, -20, false});
    state.population.emplace(); state.socialSecurity.emplace(); state.criminal.emplace(); state.financial.emplace();
    std::vector<std::string> reads;
    const auto pool = bytes(root / "words.bin");
    const InitializedComputerSource source = [&](std::string_view key) {
        reads.emplace_back(key);
        require(key == "data/wordlist.txt" || key == "data/custom-words.txt", "Unexpected initialized resource path");
        return pool;
    };
    state.companyWorld->computers[0].revelationVersion = 2.0f;
    const auto original = encodeSessionRecord(state, content);
    phase = "default vectors";
    std::ifstream input(root / "vectors.json"); const auto vectors = Json::parse(input);
    for (const auto &v : vectors) {
        auto before = state; before.randomSeed = v.at("seed").get<std::uint32_t>();
        reads.clear();
        const auto result = prepareInitializedComputers(content, before, source, true);
        require(result.initializedWorld && result.initializedWorld->roles.size() == 6 &&
                    result.companyWorld->computers.size() == 8 && result.companyWorld->companies.size() == 4 &&
                    result.randomSeed == v.at("after").get<std::uint32_t>() && reads == std::vector<std::string>{"data/wordlist.txt"},
                "Default initialized roles/order/resource/RNG differ from independent vectors");
        const auto *internal = result.findComputer("128.185.0.8"), *bank = result.findComputer(state.account.bank);
        require(internal && bank && internal->name == "Uplink Internal Services System" && internal->company == "Uplink" &&
                    internal->security == SecurityComputer{0, 5, 9, {{1, 5, true, false}, {2, 5, true, false}, {4, 5, true, false}}} &&
                    internal->loginDifficulty == 300 && internal->accounts() == std::vector<SessionComputerAccount>{
                        {"admin", v.at("password").get<std::string>(), 1}, {"Agent", profile.registration.password, 5}} &&
                    *internal->records.entries()[1].field("Created") == "01:02.03, 30 February 2011" &&
                    *internal->records.entries()[1].field("Account Number") == std::to_string(state.account.number),
                "Native Internal admin/member fields/security/password mismatch");
        require(bank->security == SecurityComputer{8, 5, 9, {{1, 5, true, false}, {4, 5, true, false}}} &&
                    bank->loginDifficulty == 100 && bank->accounts() == std::vector<SessionComputerAccount>{
                        {std::to_string(state.account.number), profile.registration.password, 3}} &&
                    *bank->records.entries()[0].field("Account Number") == std::to_string(state.account.number),
                "Bank customer credentials/number/security differ or an admin was invented");
        const auto *test = result.findComputer("128.185.0.4");
        require(test->security == SecurityComputer{0, 30, 1, {{4, 1, true, false}}} && test->loginDifficulty == 30 &&
                    test->accounts() == std::vector<SessionComputerAccount>{{"admin", "rosebud", 1}}, "Native test facts differ");
        for (const auto &[address, speed, action] : std::vector<std::tuple<std::string, int, int>>{
            {"127.0.0.1", 0, 0}, {"458.615.48.651", 15, 3}, {"234.773.0.666", -1, 0}}) {
            const auto *computer = result.findComputer(address);
            require(computer && computer->security == SecurityComputer{0, speed, action, {}} && computer->accounts().empty(),
                    "Empty built-in bank/security acquired a Guest/admin or system");
        }
        for (const auto &c : result.companyWorld->computers)
            require(state.findComputer(c.address) ? c.revelationVersion == state.findComputer(c.address)->revelationVersion :
                        c.revelationVersion == 0.0f,
                    "Default initialized birth omitted clean state or rewrote an existing observation");
        auto retained = result;
        retained.companyWorld->computers.resize(state.companyWorld->computers.size());
        retained.companyWorld->companies.resize(state.companyWorld->companies.size());
        retained.initializedWorld.reset(); retained.randomSeed = state.randomSeed;
        for (std::size_t i = 0; i < retained.hosts.size(); ++i) {
            require(retained.hosts[i].targetable == (state.hosts[i].targetable ? state.hosts[i].targetable : std::optional(false)),
                    "Existing host targetability changed");
            retained.hosts[i].targetable = state.hosts[i].targetable;
        }
        require(encodeSessionRecord(retained, content) == original, "Initializer changed existing canonical/physical/financial/scheduled data");
    }
    phase = "administration cypher metadata";
    {
        const auto known = prepareInitializedComputers(content, state, source, false);
        const auto before = encodeSessionRecord(known, content);
        auto prepared = prepareAdministrationCypher(content, known);
        require(prepared.findComputer("128.185.0.8")->cypherDifficulty == 300 && prepared.randomSeed == known.randomSeed,
                "Default administration cypher did not preserve native difficulty/no-draw semantics");
        auto retained = prepared;
        std::ranges::find(retained.companyWorld->computers, "128.185.0.8", &SessionComputer::address)->cypherDifficulty.reset();
        require(encodeSessionRecord(retained, content) == before && encodeSessionRecord(known, content) == before,
                "Administration metadata preparation changed another fact or its source");
        require(prepareAdministrationCypher(selected("module-error"), prepared).sameWorld(prepared),
                "Known cypher metadata reran a changed provider");
        require(prepareAdministrationCypher(selected("module-error"), state).sameWorld(state),
                "Unknown initialized world inferred an administration role");
        auto noRole = known; noRole.initializedWorld->roles.erase(InitializedComputerRole::UplinkInternal);
        require(prepareAdministrationCypher(selected("module-error"), noRole).sameWorld(noRole),
                "Known absent role activated a cypher initializer");
        const auto custom = prepareAdministrationCypher(selected("cypher-custom"), known);
        require(custom.findComputer("128.185.0.8")->cypherDifficulty == 17 && custom.randomSeed == known.randomSeed,
                "Selected administration metadata was bypassed");
        for (const auto name : {"cypher-negative","cypher-overflow","cypher-float","cypher-string","cypher-host",
                                "cypher-budget","cypher-signature","module-error"})
            rejects([&] { prepareAdministrationCypher(selected(name), known); });
        auto cancelled = std::make_shared<std::atomic_bool>(true);
        rejects([&] { prepareAdministrationCypher(content, known, cancelled); });
        require(encodeSessionRecord(known, content) == before, "Rejected cypher metadata mutated its source");
    }
    phase = "maximum resource budget";
    const auto largePool = bytes(root / "large-words.bin");
    std::ifstream largeInput(root / "large-vector.json");
    const auto expectedLarge = Json::parse(largeInput);
    const auto large = prepareInitializedComputers(content, state, [&](auto) { return largePool; }, true);
    require(large.randomSeed == expectedLarge.at("after").get<std::uint32_t>() &&
                large.findComputer("128.185.0.8")->accounts()[0].password == expectedLarge.at("passwords")[0][2].get<std::string>(),
            "Maximum admitted password resource exhausted the VM or changed native draws");
    phase = "budget failure classification";
    try {
        prepareInitializedComputers(selected("budget"), state, source, true);
        throw std::runtime_error("Expected an instruction-budget failure");
    } catch (const ScriptError &error) {
        require(error.reason == ScriptFailure::Instructions, "Preparation lost the script budget failure reason");
    }
    const auto restored = prepareInitializedComputers(content, state, source, false);
    phase = "restored/date candidates";
    require(!restored.findComputer("128.185.0.8")->records.entries()[1].field("Created"), "Restore fabricated historical Created");
    for (int month = 1; month <= 12; ++month) {
        auto dated = state; dated.date = GameDate::fromFields({2011, month, 1, 0, 0, 0})->seconds();
        const std::array names{"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
        const auto result = prepareInitializedComputers(content, dated, source, true);
        require(*result.findComputer("128.185.0.8")->records.entries()[1].field("Created") ==
                    "00:00.00, 1 " + std::string(names[month - 1]) + " 2011", "Native month spelling mismatch");
    }
    auto known = restored;
    phase = "known and existing computer preservation";
    // Retain an older saved bank's placeholder instead of migrating known facts.
    std::ranges::find(known.companyWorld->computers,known.account.bank,&SessionComputer::address)->loginDifficulty=0;
    known.companyWorld->computers[5].security.systems[0].enabled = false;
    auto &records = known.companyWorld->computers[5].records;
    const auto retired = records.append({{"Name", "retired"}}); records.erase(retired);
    records.append({{"Name", "Raw Extra"}, {"Created", "historical bytes\r\n"}});
    const auto changed = selected("module-error");
    require(encodeSessionRecord(prepareInitializedComputers(changed, known, unavailable, true), changed) == encodeSessionRecord(known, changed),
            "Known initialized preparation reran selected code, changed IDs/flags or filled Created");
    auto partial = known; partial.initializedWorld.reset();
    // Older valid worlds cannot contain an unbound local computer or TYPE-0
    // public-host reference. Retain the other canonical facts independently.
    std::erase_if(partial.companyWorld->computers, [](const auto &value) {
        return value.address == "127.0.0.1" || value.address == "234.773.0.666";
    });
    partial.companyWorld->companies.back().publicHost.clear();
    reads.clear();
    const auto completed = prepareInitializedComputers(content, partial, unavailable, true);
    require(std::equal(partial.companyWorld->computers.begin(), partial.companyWorld->computers.end(), completed.companyWorld->computers.begin()) &&
                completed.companyWorld->companies == partial.companyWorld->companies && completed.randomSeed == known.randomSeed &&
                completed.initializedWorld == known.initializedWorld, "Missing phase rerolled existing computers/accounts/IDs or RNG");
    for (const auto name : {"paths", "cached"}) {
        phase = name;
        reads.clear(); const auto result = prepareInitializedComputers(selected(name), state, source, false);
        require(result.companyWorld == restored.companyWorld && result.randomSeed == restored.randomSeed &&
                    reads == std::vector<std::string>{name == std::string_view("paths") ? "data/custom-words.txt" : "data/wordlist.txt"},
                "Lua password source selection or per-invocation caching failed");
    }
    const auto custom = prepareInitializedComputers(selected("custom"), state, unavailable, false);
    phase = "custom and empty candidates";
    const auto *computer = custom.findComputer("128.185.0.4");
    SessionRandom random(state.randomSeed); random.draw(7, 7); random.draw(0, INT32_MAX);
    require(custom.initializedWorld->roles.size() == 2 && computer->name == "Lua Server" && computer->company == "Lua Company" &&
                computer->security == SecurityComputer{12, 9, 3, {{19, 2, false, false}}} && !computer->running && !computer->externallyOpen &&
                computer->loginDifficulty == 17 &&
                computer->accounts() == std::vector<SessionComputerAccount>{{"Lua Member", "Lua Code", 7}} &&
                *computer->records.entries()[0].field("Tag") == "Lua field" && custom.randomSeed == random.state(),
            "Custom names/roles/metadata/fields/RNG did not replace the default");
    require(!computer->revelationVersion, "Legacy custom initializer invented a clean observation");
    const auto observed = prepareInitializedComputers(selected("revelation"), state, unavailable, false);
    require(observed.findComputer("128.185.0.4")->revelationVersion == 1.25f &&
                !observed.findComputer("127.0.0.1")->revelationVersion &&
                decodeSessionRecord(encodeSessionRecord(observed, content), profile, content).sameWorld(observed),
            "Selected birth observation was lost, spread to another computer or failed to persist");
    auto unknownWorld = state; unknownWorld.companyWorld.reset();
    const auto empty = prepareInitializedComputers(selected("empty"), unknownWorld, unavailable, false);
    require(empty.initializedWorld && empty.initializedWorld->roles.empty() && !empty.companyWorld && empty.randomSeed == state.randomSeed,
            "Custom empty initialization invented company facts or drew RNG");
    require(encodeSessionRecord(prepareInitializedComputers(changed, empty, unavailable, true), changed) == encodeSessionRecord(empty, changed),
            "Known-empty preparation reactivated a changed provider");
    rejects([&] { prepareInitializedComputers(content, unknownWorld, source, false); });
    auto conflict = state; conflict.hosts[0].targetable = true;
    phase = "failure and cancellation";
    rejects([&] { prepareInitializedComputers(content, conflict, source, false); });
    for (const auto name : {"module-error", "module-host", "late-error", "bad-resource", "outside-resource", "double-company",
         "old-computer", "old-account", "missing-host", "double-computer", "missing-owner", "double-role", "unknown-role",
         "duplicate-address", "bad-password", "bad-field", "missing-account", "budget", "return-type", "feature", "signature", "schema", "revelation-negative", "revelation-overflow",
         "revelation-inexact", "revelation-duplicate", "revelation-foreign", "revelation-no-feature"})
        rejects([&] { prepareInitializedComputers(selected(name), state, source, false); });
    for (const auto &invalid : {std::vector<std::uint8_t>{}, std::vector<std::uint8_t>{'a', 0, 'b'},
                              std::vector<std::uint8_t>(65537, 'x'), std::vector<std::uint8_t>(9, 'x')})
        rejects([&] { prepareInitializedComputers(content, state, [&](auto) { return invalid; }, false); });
    const auto cancel = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareInitializedComputers(content, state, source, false, cancel); });
    cancel->store(false);
    rejects([&] { prepareInitializedComputers(content, state, [&](auto) { cancel->store(true); return pool; }, false, cancel); });
    require(encodeSessionRecord(state, content) == original, "Failed/cancelled initializer published partial state");
    phase = "saved candidate";
    checkpoint(root / "saved", profile);
    known.generation = 0; SessionStorage(root / "saved").save(known, content);
    phase = "opening activation";
    checkpoint(root / "opening", profile); const SessionStorage storage(root / "opening");
    auto older = state; older.generation = 0; storage.save(older, content);
    const auto prior = storage.load(profile, content)->record;
    const CompanyWorldSource openingSource{
        []() -> Image { throw std::runtime_error("Known phases read a map"); }, source};
    auto opening = prepareSession(storage, content, profile, {}, {}, &openingSource);
    auto openedWorld = *opening.state()->companyWorld;
    require(opening.state()->findComputer("128.185.0.8")->cypherDifficulty == 300,
            "Opening omitted missing native Uplink cypher difficulty");
    for (auto &computer : openedWorld.computers) {
        require(computer.logs.has_value(), "Opening omitted missing access-log banks");
        computer.logs.reset();
        computer.passwordChallenge.reset();
        if (computer.address == state.account.bank) { computer.highSecurity.reset(); computer.cypherDifficulty.reset(); }
        if (computer.address == "128.185.0.8") computer.cypherDifficulty.reset();
    }
    for (auto &company : openedWorld.companies) { company.administrator.reset(); company.managingDirector.reset(); }
    require(opening.state()->initializedWorld == restored.initializedWorld &&
                openedWorld == restored.companyWorld &&
                storage.load(profile, content)->record == prior,
            "Restored opening omitted selected initialized facts, fabricated Created or saved implicitly");
    GameSession game; game.publish(opening, content);
    require(storage.load(profile, content)->record == prior, "Restored initialized publication saved implicitly");
    game.save(storage, content);
    const auto accepted = storage.load(profile, content)->record;
    const CompanyWorldSource noReads{openingSource.mask, unavailable};
    auto retained = prepareSession(storage, changed, profile, {}, {}, &noReads);
    require(encodeSessionRecord(*retained.state(), changed) == accepted,
            "Known opening reran a changed initializer or changed canonical state");

    phase = "saved fixed notice recovery";
    {
        constexpr auto address = "265.125.767.1";
        auto legacy = *game.state();
        auto host = *legacy.findHost(Test::companyPublic);
        host.address = address;
        host.files.reset();
        host.targetable = false;
        legacy.hosts.push_back(std::move(host));
        SessionComputer notice{address, "OCP remote monitoring system", "OCP", {0, 0, 0, {}}, 0, true, true, {}};
        notice.logs.emplace();
        legacy.companyWorld->computers.push_back(std::move(notice));
        legacy.generation = 0;
        checkpoint(root / "notice-recovery", profile);
        const SessionStorage saves(root / "notice-recovery");
        saves.save(legacy, content);
        const auto archived = saves.load(profile, content)->record;

        std::string role;
        bool sameState = false;
        bool saved = false;
        const auto script = bytes(root / "fixed_notice_recovery.lua");
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "fixed notice recovery", {
            {"restore", {String}, Boolean, [&](auto args) {
                const auto &name = std::get<std::string>(args[0]);
                std::optional<ContentSet> replacement;
                if (name != "default") replacement.emplace(selected(name));
                const auto &rules = replacement ? *replacement : content;
                role.clear();
                sameState = false;
                bool prepared = false;
                try {
                    auto restored = prepareSession(saves, rules, profile, {}, {}, &noReads);
                    auto after = *restored.state();
                    if (const auto claim = after.initializedWorld->role(address)) {
                        role = initializedComputerRoleName(*claim);
                        after.initializedWorld->roles.erase(*claim);
                    }
                    sameState = encodeSessionRecord(after, rules) == archived;
                    prepared = true;
                } catch (const std::exception &) {
                    // The Lua case checks failure and verifies the checkpoint below.
                }
                saved = saves.load(profile, rules)->record == archived;
                return prepared;
            }},
            {"role", {}, String, [&](auto) { return role; }},
            {"same_state", {}, Boolean, [&](auto) { return sameState; }},
            {"same_save", {}, Boolean, [&](auto) { return saved; }},
        });
        scenario.invoke("run");
    }

    checkpoint(root / "opening-failed", profile); const SessionStorage failed(root / "opening-failed");
    older.generation = 0; failed.save(older, content); const auto beforeFailure = failed.load(profile, content)->record;
    rejects([&] { prepareSession(failed, selected("late-error"), profile, {}, {}, &openingSource); });
    require(failed.load(profile, content)->record == beforeFailure, "Failed initialized opening published partial state");
    auto absentOpening = prepareSession(failed, selected("empty"), profile, {}, {}, &noReads);
    auto absentWorld = *absentOpening.state()->companyWorld;
    for (auto &computer : absentWorld.computers) computer.logs.reset();
    for (auto &company : absentWorld.companies) { company.administrator.reset(); company.managingDirector.reset(); }
    require(absentOpening.state()->initializedWorld && absentOpening.state()->initializedWorld->roles.empty() &&
                absentWorld == state.companyWorld,
            "Selected empty opening fell back to default initialized facts");
    checkpoint(root / "opening-new", profile); const SessionStorage fresh(root / "opening-new");
    auto createdOpening = prepareSession(fresh, content, profile, [&](ScriptCancellation) {
        auto initial = state; initial.generation = 0; return initial;
    }, {}, &openingSource);
    require(createdOpening.state()->findComputer("128.185.0.8")->records.entries()[1].field("Created"),
            "Genuine new opening omitted registration Created");
    GameSession createdGame; createdGame.publish(createdOpening, content);
    require(fresh.load(profile, content)->state.initializedWorld == createdGame.state()->initializedWorld,
            "First save omitted initialized preparation");
    std::cout << "104 independent password/RNG vectors, native fields/order, Lua replacement/scoping, preservation and rollback passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 4 && argc != 5) return 2; run(argv[1], argv[2], argv[3], argc == 5); return 0; }
    catch (const std::exception &error) { std::cerr << phase << ": " << error.what() << '\n'; return 1; }
}
