// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include "game/access_codes.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
#include "game/world_population.h"
#include "game/world_limits.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("factory-private-marker") == std::string_view::npos,
                "Factory exposed private provider error"); return;
    }
    throw std::runtime_error("Expected person creation rejection");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
std::string pool(const char *prefix, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += std::string(prefix) + std::to_string(i) + "\n";
    return result;
}
Json observation(const SessionState &s, PersonId id) {
    const auto &p = s.population->people.back();
    require(p.id == id && p.localHost == p.remoteHost && p.targetable, "Factory returned wrong person or home");
    const auto &npc = s.npcWorld->people.back();
    require(npc.person == id && npc.status == 0 && npc.links.empty() && npc.missions.empty() &&
            s.actorWorld->order.back() == SessionActorReference(PersonActor{id}) && p.incomingMail == SessionIncomingMail{}, "New constructor facts differ");
    require(p.connection == (p.agent ? SessionActorConnection{} : SessionActorConnection{0,0,{p.localHost}}),
            "Native factory connection birth differs for Person and Agent");
    Json devices = Json::array();
    for (const auto &address : {p.localHost, p.phone}) {
        const auto &c = *s.findComputer(address); const auto &h = *s.findHost(address);
        require(c.logs && c.logs->entries().empty() && !h.listed && h.targetable == false && c.running &&
                c.security.systems.empty() && c.records.entries().empty() && c.revelationVersion == 0.0f, "New device constructor facts differ");
        devices.push_back({address, c.name, c.company, h.location.x, h.location.y, c.security.type,
                           c.security.speed, c.security.action, c.loginDifficulty});
    }
    const auto &company = s.companyWorld->companies.back();
    require(company.name == p.name && company.administrator == "Unlisted" && company.managingDirector == "Unlisted" && company.mailbox.empty() &&
            company.publicHost.empty(), "New personal company constructor facts differ");
    Json records = Json::array();
    for (const auto &role : {s.socialSecurity->host, s.criminal->host, s.population->academicHost}) {
        const auto &entries = s.findComputer(*role)->records.entries();
        const auto found = std::ranges::find_if(entries, [&](const auto &r) { return r.fields.at("Name") == p.name; });
        require(found != entries.end(), "Created record is missing"); records.push_back(found->fields);
    }
    const auto &finance = s.financial->people.back();
    require(finance.person == id && finance.accounts.size() == 1 && finance.currentAccount == 0,
            "Created financial references differ");
    const auto &ref = finance.accounts.front();
    const auto &entry = *s.findFinancialBank(ref.bank)->find(ref.number);
    const auto &account = std::get<OwnedFinancialAccount>(entry.value);
    require(account.person == id && account.logs.entries().empty(), "Unexpected live-date financial history");
    if (p.agent) {
        const auto logins = s.findComputer(ref.bank)->accounts();
        const auto login = std::ranges::find(logins, std::to_string(ref.number), &SessionComputerAccount::name);
        require(login != logins.end() && npc.codes == std::vector<SessionCode>{{ref.bank,
                    userIdAccessCode(login->name, login->password)}}, "New Agent did not remember its own bank code");
    } else require(npc.codes.empty(), "Ordinary person received an Agent bank code");
    return {{"after", std::get<std::uint32_t>(s.randomSeed.value())}, {"name", p.name}, {"age", p.age}, {"photo", p.photo}, {"voice", p.voice},
            {"handle", p.agent ? Json(p.agent->handle) : Json(nullptr)},
            {"rank", p.agent ? Json(p.ratings.uplink.value()) : Json(nullptr)}, {"devices", devices}, {"records", records},
            {"finance", {ref.bank, p.ratings.credit.value(), ref.number, account.balance, account.loan}},
            {"pools", {s.personNames->forenames, s.personNames->surnames, s.personNames->aliases}}};
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    const OnboardingProfile profile{{"Agent", "factory-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    std::vector<std::string> reads; int masks = 0;
    auto cancel = std::make_shared<std::atomic<bool>>(false);
    const CompanyWorldSource source{[&] { ++masks; return mask(); }, [&](std::string_view key) {
        reads.emplace_back(key); std::string bytes;
        if (key == "data/wordlist.txt") bytes = "alpha bravo charlie\n";
        else if (key == "data/fornames.txt") bytes = "Ada Robin discarded\n";
        else if (key == "data/surnames.txt") bytes = pool("Surname", 160) + "discarded\n";
        else if (key == "data/agentaliases.txt") bytes = pool("Alias", 80) + "discarded\n";
        else if (key == "data/cancel.txt") { cancel->store(true); bytes = "cancel"; }
        else throw std::runtime_error("Unexpected factory source");
        return std::vector<std::uint8_t>(bytes.begin(), bytes.end());
    }};
    if (restart) {
        for (const auto name : {"default", "custom"}) {
            const auto rules = std::string_view(name) == "custom" ? selected("custom") : content;
            SessionStorage storage(root / "saved" / name); const auto saved = storage.load(profile, rules);
            require(saved.has_value(), "Factory save missing");
            const auto continued = preparePersonCreation(rules, saved->state, source, PersonKind::Agent).state;
            Json expected; std::ifstream(root / (std::string(name) + "-continued.json")) >> expected;
            require(Json(encodeSessionRecord(continued, rules)) == expected, "Reloaded factory continuation differs");
            const auto changed = selected("module-error"); const auto restored = storage.load(profile, changed);
            require(restored && restored->state.population == saved->state.population &&
                    restored->state.personNames == saved->state.personNames, "Changed provider ran during restore");
            rejects([&] { preparePersonCreation(changed, restored->state, source, PersonKind::Agent); });
        }
        std::cout << "Fresh process retained factory facts and deterministic continuation\n"; return;
    }
    auto state = createSession(content, profile, mask(), SessionRandom(12345));
    Test::addFinancialWorld(state); Test::addActorWorld(state);
    state.npcWorld = SessionNpcWorld{17, {{7, 3, {}, {}, {}}, {9, -4, {}, {}, {}}}};
    for (const auto &address : {"academic", "social", "criminal"}) {
        auto c = state.companyWorld->computers.front(); c.address = address; c.name = address; c.records = {};
        state.companyWorld->computers.push_back(std::move(c));
        auto h = *state.findHost(Test::companyPublic); h.address = address; state.hosts.push_back(std::move(h));
    }
    state.population->academicHost = "academic";
    state.socialSecurity = SessionSocialSecurity{"social"}; state.criminal = SessionCriminalDatabase{"criminal"};
    state.personNames = SessionPersonNames{"Ada\nRobin", pool("Surname", 160), pool("Alias", 80)};
    state.date = GameDate::fromFields({2010, 4, 1, 0, 0, 0})->seconds(); state.generation = 1;
    state.validate(content);
    Json vectors; std::ifstream(root / "vectors.json") >> vectors; Json actual = Json::array();
    const auto retained = [&](const SessionState &before, SessionState after, const ContentSet &rules) {
        after.hosts.resize(before.hosts.size()); after.companyWorld = before.companyWorld;
        after.population = before.population; after.financial = before.financial;
        after.personNames = before.personNames; after.npcWorld = before.npcWorld; after.actorWorld = before.actorWorld;
        after.randomSeed = before.randomSeed;
        require(encodeSessionRecord(after, rules) == encodeSessionRecord(before, rules), "Factory altered unrelated state");
    };
    const auto makeBankUnavailable = [](SessionState &input) -> SessionComputer & {
        auto &computers = input.companyWorld->computers;
        auto &bank = *std::ranges::find(computers, Test::companyInternal, &SessionComputer::address);
        bank.running = false;
        return bank;
    };
    for (const auto &v : vectors) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>();
        const bool fallback = v.value("fallback", false);
        if (fallback) makeBankUnavailable(input);
        if (v.value("indexed", false)) {
            for (const auto label : {"Middle", "Zulu", "Alpha"}) {
                auto bank = *input.findComputer(Test::companyInternal);
                bank.address = std::string("bank-") + label;
                bank.name = std::string("~Fixture Bank ") + label;
                bank.records = {};
                auto host = *input.findHost(Test::companyInternal);
                host.address = bank.address;
                input.financial->banks.push_back({bank.address, FinancialBank(21)});
                input.hosts.push_back(std::move(host));
                input.companyWorld->computers.push_back(std::move(bank));
            }
        }
        for (auto &h : input.hosts) h.location = {12, 13};
        reads.clear(); masks = 0;
        const auto result = preparePersonCreation(content, input, source, v.at("agent").get<bool>() ? PersonKind::Agent : PersonKind::Ordinary);
        require(masks == 1 && reads == std::vector<std::string>{"data/wordlist.txt"}, "Known naming pools reread or source cache failed");
        actual.push_back(observation(result.state, result.person)); retained(input, result.state, content);
        if (fallback) {
            const auto &after = result.state;
            const auto &bankAddress = after.financial->people.back().accounts.front().bank;
            require(after.financial->banks.size() == input.financial->banks.size() + 1 &&
                        bankAddress != Test::companyInternal && after.findComputer(bankAddress)->running &&
                        *after.findFinancialBank(Test::companyInternal) == *input.findFinancialBank(Test::companyInternal),
                    "Fallback did not retain the new bank and account apart from the offline bank");
            const auto restored = decodeSessionRecord(encodeSessionRecord(after, content), profile, content);
            require(restored.sameWorld(after), "Fallback bank facts changed on reopening");
            const auto continued = preparePersonCreation(content, restored, source, PersonKind::Ordinary);
            require(continued.state.financial->banks.size() == after.financial->banks.size() &&
                        continued.state.financial->people.back().accounts.front().bank == bankAddress,
                    "Bank selection omitted the eligible bank after fallback and restore");
        }
    }
    std::ofstream(root / "actual.json") << actual.dump();
    const auto baseline = encodeSessionRecord(state, content);
    auto standard = preparePersonCreation(content, state, source, PersonKind::Ordinary).state;
    auto mixedRecords = state;
    auto &social = std::ranges::find(mixedRecords.companyWorld->computers, "social", &SessionComputer::address)->records;
    const auto lower = social.append({{"Name", "Zulu fixture"}, {"Social Security", "-1"}});
    const auto upper = social.append({{"Name", "Alpha fixture"}, {"Social Security", "~"}});
    const auto registered = social.append({{"Name", "Registered fixture"}, {"Social Security", "0"}});
    const auto next = preparePersonCreation(content, mixedRecords, source, PersonKind::Ordinary).state;
    const auto &inserted = next.findComputer("social")->records.entries();
    const auto &ordinary = standard.findComputer("social")->records.entries().front();
    require(inserted.size() == 4 && inserted[0].id == lower && inserted[1].fields == ordinary.fields &&
                inserted[2].id == upper && inserted[3].id == registered && next.randomSeed == standard.randomSeed,
            "Dynamic social record did not use the first greater Social Security key");
    for (int mode = 0; mode < 4; ++mode) {
        auto input = state;
        if (mode == 0) input.personNames.reset();
        else if (mode == 1) input.personNames->forenames.clear();
        else if (mode == 2) input.personNames->surnames.clear();
        else input.personNames->aliases.clear();
        const auto reloaded = preparePersonCreation(content, input, source, PersonKind::Ordinary).state;
        require(encodeSessionRecord(reloaded, content) == encodeSessionRecord(standard, content), "Pool reload dropped a retained token or changed RNG");
    }
    const auto customRules = selected("custom");
    const auto custom = preparePersonCreation(customRules, state, source, PersonKind::Ordinary).state;
    require(custom.population->people.back().name == "Lua person10" && custom.population->people.back().age == 88 &&
            custom.npcWorld->people.back().status == -7 && custom.financial == state.financial &&
            custom.personNames == SessionPersonNames{"Lua", "", ""}, "Custom factory outcomes were replaced");
    retained(state, custom, customRules);
    const auto directorRules = selected("director");
    const auto director = preparePersonCreation(directorRules, state, source, PersonKind::Ordinary).state;
    require(director.companyWorld->companies.back().name == "Lua firm" &&
            director.companyWorld->companies.back().managingDirector == "Lua director" &&
            !director.companyWorld->companies.back().administrator,
            "Custom factory director was replaced or inferred an administrator");
    retained(state, director, directorRules);
    const auto nestedRules = selected("nested-custom");
    const auto nested = preparePersonCreation(nestedRules, state, source, PersonKind::Agent).state;
    require(nested.population->people.back().ratings.credit == 99 &&
            nested.financial->people.back().accounts.front().number == 110 && nested.npcWorld->people.back().codes.empty(),
            "Factory ignored selected nested financial provider");
    retained(state, nested, nestedRules);
    for (const auto name : {"module-error", "module-host", "missing-world", "double-world", "wrong-id", "wrong-kind",
             "double-person", "foreign-person", "missing-status", "double-status", "missing-pools", "double-pools",
             "foreign-admin", "foreign-director", "double-director", "old-account", "academic-role", "registered", "late-error", "budget", "feature", "signature", "schema"}) {
        rejects([&] { const auto rules = selected(name); preparePersonCreation(rules, state, source, PersonKind::Ordinary); });
        require(encodeSessionRecord(state, content) == baseline, "Rejected factory changed input");
    }
    for (const auto &[name,reason]:std::array{std::pair{"rating-error",ScriptFailure::Runtime},
             std::pair{"rating-budget",ScriptFailure::Instructions},std::pair{"rating-calls",ScriptFailure::HostCalls}}) {
        const auto rules=selected(name);
        try { preparePersonCreation(rules,state,source,PersonKind::Ordinary);throw std::runtime_error("Expected nested actor rating failure"); }
        catch(const ScriptError &error){require(error.reason==reason,"Nested constructor failure lost its category");}
        require(encodeSessionRecord(state,content)==baseline,"Nested rating failure published names, actors, records or RNG");
    }
    for (const auto name : {"nested-error", "missing-role", "no-bank-owner", "bank-error", "bank-name-conflict", "duplicate-name"}) {
        auto input = state;
        if (std::string_view(name) == "missing-role") input.socialSecurity->host.reset();
        if (std::string_view(name) == "no-bank-owner") {
            makeBankUnavailable(input);
            input.companyWorld->companies.front().type = 0;
        }
        if (std::string_view(name) == "bank-error") makeBankUnavailable(input);
        if (std::string_view(name) == "bank-name-conflict")
            makeBankUnavailable(input).name = "Fixture Company International Bank";
        if (std::string_view(name) == "duplicate-name") {
            input.personNames = SessionPersonNames{"Other", "owner", "Alias"};
        }
        const auto original = encodeSessionRecord(input, content);
        rejects([&] { const auto rules = (std::string_view(name) == "nested-error" || std::string_view(name) == "bank-error") ? selected(name) : content;
            preparePersonCreation(rules, input, source, PersonKind::Ordinary); });
        require(encodeSessionRecord(input, content) == original, "Late domain error changed input");
    }
    rejects([&] { auto input = state; input.actorWorld.reset(); preparePersonCreation(content, input, source, PersonKind::Ordinary); });
    rejects([&] { auto input = state; input.npcWorld.reset(); preparePersonCreation(content, input, source, PersonKind::Ordinary); });
    auto full = state;
    while (full.hosts.size() < maxWorldHosts) {
        auto h = full.hosts.front(); h.address = "full-" + std::to_string(full.hosts.size()); full.hosts.push_back(std::move(h));
    }
    const auto fullRecord = encodeSessionRecord(full, content);
    rejects([&] { preparePersonCreation(content, full, source, PersonKind::Ordinary); });
    require(encodeSessionRecord(full, content) == fullRecord, "Capacity failure changed input");
    rejects([&] { preparePersonCreation(content, state, source, static_cast<PersonKind>(99)); });
    rejects([&] { const auto rules = selected("cancel"); preparePersonCreation(rules, state, source, PersonKind::Ordinary, cancel); });
    require(encodeSessionRecord(state, content) == baseline, "Cancellation changed input"); cancel->store(false);
    fs::create_directory(root / "saved");
    for (const auto name : {"default", "custom"}) {
        const auto rules = std::string_view(name) == "custom" ? customRules : content;
        auto value = std::string_view(name) == "custom" ? custom : standard;
        const auto path = root / "saved" / name; fs::create_directory(path);
        auto checkpoint = profile; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(path);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Cannot create factory checkpoint");
        SessionStorage storage(path);
        value.generation = 0; storage.save(value, rules); const auto saved = storage.load(profile, rules);
        const auto next = preparePersonCreation(rules, saved->state, source, PersonKind::Agent).state;
        std::ofstream(root / (std::string(name) + "-continued.json")) << Json(encodeSessionRecord(next, rules)).dump();
    }
    std::cout << "Factory candidates, scoped failures, rollback and saved continuation passed\n";
}
}
int main(int argc, char **argv) {
    try { if (argc != 4 && argc != 5) throw std::runtime_error("Expected data, base and fixtures");
        run(argv[1], argv[2], argv[3], argc == 5); return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
