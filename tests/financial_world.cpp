// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "debug/log.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
#include "game/world_population.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("financial-private-marker") == std::string_view::npos,
                "Financial failure exposed private script errors");
        return;
    }
    throw std::runtime_error("Expected financial preparation rejection");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
Json observation(const SessionState &state, std::size_t firstComputer, std::size_t firstCompany) {
    Json banks = Json::array(), people = Json::array(), computers = Json::array(), companies = Json::array();
    for (const auto &bank : state.financial->banks) {
        Json accounts = Json::array();
        for (const auto &account : bank.accounts.entries()) {
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&account.value)) {
                Json logs = Json::array();
                for (const auto &pair : owned->logs.entries()) {
                    require(pair.visible == pair.original && pair.visible.has_value(),
                            "Seeded log copies differ");
                    const auto &log = *pair.visible;
                    logs.push_back({log.date,
                                    log.source,
                                    log.owner,
                                    log.type,
                                    log.suspicious,
                                    {*log.data[0], *log.data[1], *log.data[2]}});
                }
                accounts.push_back({account.number, owned->person, owned->balance, owned->loan, logs});
            } else
                accounts.push_back({account.number, "current"});
        }
        const auto previous = bank.accounts.previousNumber();
        banks.push_back({bank.host, previous ? Json(*previous) : Json(nullptr), accounts});
    }
    for (const auto &person : state.financial->people) {
        Json references = Json::array();
        for (const auto &ref : person.accounts)
            references.push_back({ref.bank, ref.number});
        people.push_back({person.person, *state.findPerson(person.person)->ratings.credit,
                          person.currentAccount ? Json(*person.currentAccount) : Json(nullptr), references});
    }
    for (std::size_t i = firstComputer; i < state.companyWorld->computers.size(); ++i) {
        const auto &computer = state.companyWorld->computers[i];
        const auto &host = *state.findHost(computer.address);
        Json systems = Json::array(), records = Json::array();
        for (const auto &system : computer.security.systems)
            systems.push_back({system.type, system.level, system.enabled, system.bypassed});
        for (const auto &record : computer.records.entries())
            records.push_back({record.id, record.fields});
        computers.push_back({computer.address, computer.name, computer.company, host.location.x,
                             host.location.y, computer.security.type, computer.security.speed,
                             computer.security.action, computer.loginDifficulty, systems,
                             host.files ? Json(host.files->memory().size()) : Json(nullptr), records});
    }
    for (std::size_t i = firstCompany; i < state.companyWorld->companies.size(); ++i) {
        const auto &c = state.companyWorld->companies[i];
        require(c.stock.has_value(), "Bank company omitted stock initialization");
        companies.push_back(
            {c.name, c.mailbox, c.publicHost, c.type, c.size, c.growth, c.alignment, c.mailboxTargetable,
             c.stock->month, c.stock->prices});
    }
    return {{"after", std::get<std::uint32_t>(state.randomSeed.value())},
            {"banks", banks},
            {"people", people},
            {"computers", computers},
            {"companies", companies}};
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    const OnboardingProfile profile{{"Agent", "financial-private-key"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []() -> Image { throw std::runtime_error("Unexpected financial mask access"); },
        [](std::string_view) -> std::vector<std::uint8_t> {
            throw std::runtime_error("Unexpected financial resource access");
        }};
    if (restart) {
        const auto changed = selected("module-error");
        for (const auto name : {"default", "custom", "empty", "record", "custom-record"}) {
            SessionStorage storage(root / "saved" / name);
            const auto saved = storage.load(profile, changed);
            require(saved && saved->state.financial, "Fresh process lost financial preparation");
            require(encodeSessionRecord(prepareFinancialWorld(changed, saved->state, unavailable, true),
                                        changed) == saved->record,
                    "Known financial world activated changed provider or altered complete record");
        }
        std::cout << "Fresh process retained known financial worlds without sources or writes\n";
        return;
    }
    auto state = createSession(content, profile, mask(), SessionRandom(12345));
    Test::addFinancialWorld(state);
    state.financial.reset();
    state.date = GameDate::fromFields({2010, 4, 1, 0, 0, 0})->seconds();
    state.randomSeed = 12345;
    state.generation = 1;
    state.validate(content);
    auto initialHosts = Json::array();
    for (const auto &host : state.hosts) initialHosts.push_back(host.address);
    std::ofstream(root / "baseline.json")
        << Json{{"bank", state.account.bank}, {"number", state.account.number}, {"hosts", initialHosts},
                {"date", state.date}}.dump();
    std::vector<std::string> reads;
    int masks = 0;
    const CompanyWorldSource source{[&] {
                                        ++masks;
                                        return mask();
                                    },
                                    [&](std::string_view key) {
                                        reads.emplace_back(key);
                                        std::string bytes;
                                        if (key.ends_with("a.txt"))
                                            bytes = "Alpha Beta Gamma Delta Epsilon Zeta Eta Theta Iota "
                                                    "Kappa Lambda Mu Nu Xi Omicron Pi discarded\n";
                                        else if (key.ends_with("b.txt"))
                                            bytes = "Net Systems Labs discarded\n";
                                        else if (key.ends_with("words.txt") || key == "data/wordlist.txt")
                                            bytes = "alpha bravo charlie\n";
                                        else
                                            throw std::runtime_error("Unexpected financial resource");
                                        return std::vector<std::uint8_t>(bytes.begin(), bytes.end());
                                    }};
    const auto retains = [&](const SessionState &before, SessionState after, const ContentSet &rules) {
        after.hosts.resize(before.hosts.size());
        after.companyWorld->computers.resize(before.companyWorld->computers.size());
        after.companyWorld->companies.resize(before.companyWorld->companies.size());
        after.financial = before.financial;
        after.randomSeed = before.randomSeed;
        for (const auto &person : before.population->people) after.findPerson(person.id)->ratings.credit = person.ratings.credit;
        require(encodeSessionRecord(after, rules) == encodeSessionRecord(before, rules),
                "Financial candidate altered original people, player money, credentials or world facts");
    };
    Json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    const auto appendPerson = [](SessionState value) {
        auto person = value.population->people.front();
        person.id = value.population->nextPersonId++;
        person.name = "New owner é";
        value.population->people.push_back(std::move(person));
        return value;
    };
    const auto retainsRecord = [&](const SessionState &before, SessionState after, const ContentSet &rules) {
        for (const auto &bank : before.financial->banks) {
            auto target = std::ranges::find(after.companyWorld->computers, bank.host, &SessionComputer::address);
            require(target != after.companyWorld->computers.end(), "Financial record removed a captured bank");
            target->records = before.findComputer(bank.host)->records;
        }
        after.financial = before.financial; after.randomSeed = before.randomSeed;
        for (const auto &person : before.population->people) after.findPerson(person.id)->ratings.credit = person.ratings.credit;
        require(encodeSessionRecord(after, rules) == encodeSessionRecord(before, rules),
                "Per-person financial generation changed facts outside banks, credentials and RNG");
    };
    Json results = Json::array(), records = Json::array();
    for (const auto &vector : vectors) {
        auto input = state;
        input.randomSeed = vector.at("seed").get<std::uint32_t>();
        for (auto &host : input.hosts)
            host.location = {12, 13};
        reads.clear();
        masks = 0;
        const auto result = prepareFinancialWorld(content, input, source, vector.at("initial").get<bool>());
        require(masks == 1 && reads == std::vector<std::string>{"data/companya.txt", "data/companyb.txt",
                                                                "data/wordlist.txt"},
                "Default source paths/cache or lazy map differs");
        const auto dialUps = std::ranges::count_if(result.hosts, [](const auto &host) { return host.lanDialUp.has_value(); });
        require(result.hosts.size() == state.hosts.size() + 35 + dialUps && result.financial->banks.size() == 8,
                "Default financial bank/company cohort differs");
        const auto &computers = result.companyWorld->computers;
        require(computers.size() == input.companyWorld->computers.size() + 35,
                "Bank company preparation omitted a physical computer");
        for (std::size_t i = input.companyWorld->computers.size(); i < computers.size(); ++i) {
            const auto &computer = computers[i];
            require(computer.revelationVersion == 0.0f,
                    "Default financial computer omitted clean Revelation state");
            if (computer.security.type == 4) require(computer.highSecurity && computer.logs && !computer.externallyOpen,
                                                    "Bank company mainframe omitted its access requirements or logs");
            if (computer.security.type == 0x40) require(computer.lanTopology && computer.logs && computer.externallyOpen,
                                                       "Bank company LAN omitted its topology or logs");
        }
        retains(input, result, content);
        results.push_back(
            observation(result, state.companyWorld->computers.size(), state.companyWorld->companies.size()));
        const auto pending = appendPerson(result);
        const auto before = encodeSessionRecord(pending, content);
        reads.clear(); masks = 0;
        const auto generated = prepareFinancialRecord(content, pending, source, 10, vector.at("initial").get<bool>());
        require(masks == 0 && reads == std::vector<std::string>{"data/wordlist.txt"} &&
                    generated.companyWorld->computers.size() == result.companyWorld->computers.size() &&
                    generated.companyWorld->companies == result.companyWorld->companies &&
                    generated.hosts == result.hosts && encodeSessionRecord(pending, content) == before,
                "Per-person generation accessed bank-name/map sources, regenerated banks or changed its input");
        retainsRecord(pending, generated, content);
        records.push_back(observation(generated, state.companyWorld->computers.size(), state.companyWorld->companies.size()));
    }
    std::ofstream(root / "actual.json") << results.dump();
    std::ofstream(root / "records.json") << records.dump();
    const auto mainframeContent = selected("bank-mainframe");
    const auto mainframes = prepareFinancialWorld(mainframeContent, state, source, false);
    require(std::ranges::count_if(mainframes.companyWorld->computers, [](const auto &computer) {
                return computer.address.starts_with("bank-frame-") &&
                    computer.highSecurity == std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Voice, 7}};
            }) == 7 && mainframes.financial->banks.size() == 8,
            "Financial initialization bypassed the selected mainframe provider");
    const auto pendingRecord = appendPerson(prepareFinancialWorld(content, state, source, false));
    const auto pendingBytes = encodeSessionRecord(pendingRecord, content);
    const auto recordContent = selected("record-custom");
    const auto customRecord = prepareFinancialRecord(recordContent, pendingRecord, unavailable, 10, false);
    const auto &newFacts = customRecord.financial->people.back();
    SessionRandom recordRandom(pendingRecord.randomSeed); recordRandom.draw(7, 7);
    require(newFacts.person == 10 && customRecord.findPerson(10)->ratings.credit == 47 && newFacts.currentAccount == 0 &&
                newFacts.accounts.size() == 1 && newFacts.accounts.front().number == 13 &&
                customRecord.financialAccount(newFacts.accounts.front())->balance == -200 &&
                customRecord.financialAccount(newFacts.accounts.front())->loan == 3000 &&
                customRecord.randomSeed == recordRandom.state(),
            "Custom per-person provider was bypassed or mixed with default account/RNG policy");
    retainsRecord(pendingRecord, customRecord, recordContent);
    const auto delegated = prepareFinancialWorld(recordContent, state, source, false);
    require(delegated.financial->people.size() == 2 &&
                std::ranges::all_of(delegated.financial->people, [&](const auto &person) {
                    return delegated.findPerson(person.person)->ratings.credit == 47 && person.accounts.size() == 1 &&
                        delegated.financialAccount(person.accounts.front())->balance == -200;
                }), "World initialization bypassed the selected per-person financial provider");
    const auto originalWorld = encodeSessionRecord(state, content);
    rejects([&] { prepareFinancialWorld(selected("record-late-error"), state, source, false); });
    require(encodeSessionRecord(state, content) == originalWorld, "Nested per-person failure changed the caller");
    for (const auto name : {"record-module", "record-missing-world", "record-double-world", "record-wrong-person",
                           "record-no-terms", "record-double-terms", "record-new-company", "record-new-bank",
                           "record-current", "record-recursive", "record-current-log", "record-late-error",
                           "record-budget", "record-signature"}) {
        rejects([&] { prepareFinancialRecord(selected(name), pendingRecord, source, 10, false); });
        require(encodeSessionRecord(pendingRecord, content) == pendingBytes, "Failed per-person rule changed input or RNG");
    }
    rejects([&] { prepareFinancialRecord(content, pendingRecord, source, 7, false); });
    rejects([&] { prepareFinancialRecord(content, pendingRecord, source, 999, false); });
    auto unknownRecord = pendingRecord; unknownRecord.financial.reset();
    rejects([&] { prepareFinancialRecord(content, unknownRecord, source, 10, false); });
    auto noBanks = pendingRecord; noBanks.financial.emplace();
    const auto noBankBytes = encodeSessionRecord(noBanks, content);
    rejects([&] { prepareFinancialRecord(content, noBanks, source, 10, false); });
    require(encodeSessionRecord(noBanks, content) == noBankBytes, "Missing eligible banks fabricated a computer or changed RNG");
    auto stoppedRecord = std::make_shared<std::atomic_bool>(false);
    const CompanyWorldSource stopRecord{{}, [&](std::string_view key) { stoppedRecord->store(true); return source.read(key); }};
    rejects([&] { prepareFinancialRecord(selected("record-source"), pendingRecord, stopRecord, 10, false, stoppedRecord); });
    require(encodeSessionRecord(pendingRecord, content) == pendingBytes, "Cancelled per-person rule changed input or RNG");
    const auto customContent = selected("custom");
    const auto custom = prepareFinancialWorld(customContent, state, unavailable, false);
    retains(state, custom, customContent);
    const auto &bank = custom.financial->banks.at(1).accounts;
    require(bank.entries()[0].number == 50 && bank.entries()[1].number == 3 &&
                bank.entries()[2].number == 6 && bank.previousNumber() == 6 &&
                custom.financial->people.at(0).currentAccount == 1 &&
                custom.findPerson(custom.financial->people.at(0).person)->ratings.credit == -4 &&
                custom.findComputer("lua-bank")->records.entries().at(0).fields.at("Name") == "3" &&
                custom.financialAccount({"lua-bank", 50})->balance == -200,
            "Custom account preorder, decimal credentials, selection or raw negative values differ");
    const auto &logs = std::get<OwnedFinancialAccount>(bank.find(50)->value).logs.entries();
    require(logs.size() == 1 && logs[0].visible == logs[0].original &&
                logs[0].visible->data[2] == "Lua actor",
            "Custom log pair lost raw fields");
    SessionRandom random(state.randomSeed);
    random.draw(7, 7);
    require(custom.randomSeed == random.state(), "Custom RNG was not staged");
    reads.clear();
    const auto paths = prepareFinancialWorld(selected("paths"), state, source, false);
    require(reads == std::vector<std::string>{"data/lua-a.txt", "data/lua-b.txt", "data/lua-words.txt", "data/wordlist.txt"} &&
                paths.financial == prepareFinancialWorld(content, state, source, false).financial,
            "Lua-selected token/password paths were overridden");
    const auto empty = prepareFinancialWorld(selected("empty"), state, unavailable, false);
    require(empty.financial && empty.financial->banks.empty() && empty.randomSeed == state.randomSeed,
            "Explicit empty provider fabricated financial facts");
    auto noRole = state;
    noRole.initializedWorld->roles.clear();
    const auto absent = prepareFinancialWorld(content, noRole, unavailable, true);
    require(absent.financial && absent.financial->banks.empty() && absent.randomSeed == noRole.randomSeed,
            "Missing current-bank role consumed RNG/resources or fabricated a bank");
    auto unknown = state;
    unknown.population.reset();
    rejects([&] { prepareFinancialWorld(content, unknown, unavailable, false); });
    unknown.financial.emplace();
    require(prepareFinancialWorld(selected("module-error"), unknown, unavailable, false).financial ==
                unknown.financial,
            "Known empty facts required unrelated missing phases");
    unknown = state;
    unknown.initializedWorld.reset();
    rejects([&] { prepareFinancialWorld(content, unknown, unavailable, false); });
    unknown = state;
    unknown.companyWorld.reset();
    rejects([&] { prepareFinancialWorld(content, unknown, unavailable, false); });
    const auto original = encodeSessionRecord(state, content);
    for (const auto name : {"module-error",    "module-host",     "missing-world",  "double-world",
                            "old-bank",        "wrong-type",      "unknown-person", "duplicate-account",
                            "missing-terms",   "duplicate-terms", "bad-selection",  "overflow-credit",
                            "current-account", "current-log",     "unknown-date",   "bad-key",
                            "late-error",      "budget",          "feature",        "signature",
                            "schema",          "missing-export",  "names-exhausted", "old-company-factory"}) {
        rejects([&] { prepareFinancialWorld(selected(name), state, source, false); });
        require(encodeSessionRecord(state, content) == original,
                "Failed candidate changed original state/RNG");
    }
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareFinancialWorld(content, state, source, false, cancellation); });
    cancellation->store(false);
    const CompanyWorldSource cancelSource{source.mask, [&](std::string_view key) {
                                              cancellation->store(true);
                                              return source.read(key);
                                          }};
    rejects([&] { prepareFinancialWorld(content, state, cancelSource, false, cancellation); });
    require(encodeSessionRecord(state, content) == original, "Cancelled candidate changed state");
    auto cohort = state;
    cohort.population->people.clear();
    cohort.population->nextPersonId = 81;
    const auto person = state.population->people.front();
    for (PersonId i = 1; i <= 80; ++i) {
        auto value = person;
        value.id = i;
        value.name = "Person " + std::to_string(i);
        cohort.population->people.push_back(std::move(value));
    }
    Debug::configure({1, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Scripts)});
    const auto full = prepareFinancialWorld(content, cohort, source, true);
    Debug::configure({});
    require(full.financial->people.size() == 80, "Default budgets rejected native-size person cohort");
    fs::create_directory(root / "saved");
    for (const auto &[name, value] : std::vector<std::pair<std::string, SessionState>>{
             {"default", prepareFinancialWorld(content, state, source, true)},
             {"custom", custom},
             {"empty", empty},
             {"record", prepareFinancialRecord(content, pendingRecord, source, 10, false)},
             {"custom-record", customRecord}}) {
        const auto path = root / "saved" / name;
        fs::create_directory(path);
        auto checkpoint = profile;
        checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(path);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Cannot create checkpoint");
        SessionStorage storage(path);
        auto saved = value;
        saved.generation = 0;
        storage.save(saved, name == "custom" ? customContent : name == "custom-record" ? recordContent : content);
    }
    std::cout << "Default/custom financial candidates, source selection, atomic failures and 80-person "
                 "initialization passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4 && argc != 5)
            throw std::runtime_error("Expected ICU, base, fixture root and optional restart");
        run(argv[1], argv[2], argv[3], argc == 5);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Financial world contract: " << error.what() << '\n';
        return 1;
    }
}
