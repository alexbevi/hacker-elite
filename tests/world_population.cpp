// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_population.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "company_world_fixture.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <source_location>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, std::string_view reason) { if (!ok) throw std::runtime_error(std::string(reason)); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("population-private-marker") == std::string_view::npos,
                "Population failure leaked script text");
        return;
    }
    throw std::runtime_error("Expected population rejection at line " + std::to_string(at.line()));
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
std::vector<std::uint8_t> bytes(const std::string &s) { return {s.begin(), s.end()}; }
std::string pool(std::string_view prefix, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += std::string(prefix) + std::to_string(i) + "\n";
    return result + "DiscardedFinalToken\n";
}
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root);
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot prepare profile");
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, bool restart) {
    IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &data); };
    const OnboardingProfile profile{{"Agent", "population-fixture-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []() -> Image { throw std::runtime_error("Known population read mask"); },
        [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Known population read resource"); }};
    SessionStorage storage(root / "state");
    if (restart) {
        const auto changed = selected("module-error");
        const auto saved = storage.load(profile, changed);
        require(saved && saved->state.population && saved->state.population->people.size() == 80,
                "Fresh process lost population");
        auto opening = prepareSession(storage, changed, profile, {}, {}, &unavailable);
        require(encodeSessionRecord(*opening.state(), changed) == encodeSessionRecord(saved->state, changed),
                "Fresh process regenerated known population or records");
        GameSession game; game.publish(opening, changed);
        require(game.state()->population == saved->state.population &&
                    game.state()->personNames == saved->state.personNames && saved->state.personNames &&
                    game.state()->companyWorld == saved->state.companyWorld &&
                    game.state()->randomSeed == saved->state.randomSeed, "Restore changed canonical population facts");
        std::cout << "Fresh process preserved population, devices, bank and RNG without script/resource access or writes\n";
        return;
    }
    auto state = createSession(content, profile, mask(), SessionRandom(12345));
    Test::addCompanyWorld(state);
    // Other world families have their own sources and opening checks.
    state.initializedWorld.emplace(); state.criminal.emplace(); state.financial.emplace();
    for (auto &host : state.hosts) host.location = {2, 2};
    state.generation = 1;
    state.randomSeed = 12345;
    const auto original = encodeSessionRecord(state, content);
    std::vector<std::string> reads;
    const CompanyWorldSource source{mask, [&](std::string_view key) {
        reads.emplace_back(key);
        if (key == "data/fornames.txt") return bytes("Ada\tRobin\nDiscardedFinalToken\n");
        if (key == "data/surnames.txt") return bytes(pool("Surname", 160));
        if (key == "data/agentaliases.txt") return bytes(pool("Alias", 80));
        if (key == "data/wordlist.txt") return bytes("alpha\nbravo\ncharlie\n");
        if (key == "data/custom-first.txt") return bytes("Lua\nDiscardedFinalToken\n");
        if (key == "data/custom-last.txt") return bytes(pool("Custom", 160));
        throw std::runtime_error("Unexpected population resource");
    }};
    nlohmann::json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    std::optional<SessionState> baseline;
    for (const auto &v : vectors) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>();
        const auto result = preparePopulation(content, input, source);
        require(result.population && result.population->people.size() == 80 && result.population->nextPersonId == 81 &&
                    result.population->academicHost == "443.65.765.2" &&
                    result.companyWorld->companies.size() == state.companyWorld->companies.size() + 81 &&
                    result.companyWorld->computers.size() == state.companyWorld->computers.size() + 163 &&
                    result.hosts.size() == state.hosts.size() + 163 && result.randomSeed == v.at("after").get<std::uint32_t>(),
                "Population counts, roles or RNG order differ");
        require(result.personNames == SessionPersonNames{v.at("pools").at("forenames").get<std::string>(),
                    v.at("pools").at("surnames").get<std::string>(), v.at("pools").at("aliases").get<std::string>()},
                "Captured naming pool order or consumption differs from the independent oracle");
        if (input.randomSeed == state.randomSeed) baseline = result;
        auto retained = result;
        retained.companyWorld = input.companyWorld;
        retained.hosts.resize(input.hosts.size());
        retained.population = input.population;
        retained.personNames = input.personNames;
        retained.randomSeed = input.randomSeed;
        require(encodeSessionRecord(retained, content) == encodeSessionRecord(input, content) &&
                    std::equal(input.companyWorld->companies.begin(), input.companyWorld->companies.end(), result.companyWorld->companies.begin()) &&
                    std::equal(input.companyWorld->computers.begin(), input.companyWorld->computers.end(), result.companyWorld->computers.begin()),
                "Generation modified existing facts");
        for (std::size_t i = 0; i < 80; ++i) {
            const auto &a = result.population->people[i]; const auto &e = v.at("people")[i];
            require(a.id == e.at("id") && a.name == e.at("name").get<std::string>() &&
                        a.localHost == e.at("home").get<std::string>() && a.remoteHost == a.localHost &&
                        a.phone == e.at("phone").get<std::string>() && a.age == e.at("age") &&
                        a.photo == e.at("photo") && a.voice == e.at("voice") && a.targetable &&
                        bool(a.agent) == !e.at("handle").is_null(), "Person identities, device references or numeric order differ");
            constexpr std::array<std::int32_t,17> scores{0,1,2,6,15,35,60,90,125,160,220,300,400,600,1000,1500,2500};
            const auto rating=a.agent?e.at("rank").get<std::int32_t>():0;
            require(a.ratings==SessionRatings{rating,0,rating,scores[rating],0},"Population constructor/setter facts differ from native initialization");
            require(a.connection == (a.agent ? SessionActorConnection{} : SessionActorConnection{0,0,{a.localHost}}),
                    "Population connection birth inferred the same route for Person and Agent");
            require(a.incomingMail == SessionIncomingMail{}, "New person did not capture an empty native message list");
            if (a.agent) require(a.agent->handle == e.at("handle").get<std::string>() &&
                                    a.ratings.uplink.value() == e.at("rank"), "Agent alias consumption/rank differ");
        }
        for (std::size_t i = 0; i < 163; ++i) {
            const auto &a = result.companyWorld->computers[state.companyWorld->computers.size() + i];
            const auto &e = v.at("computers")[i]; const auto *h = result.findHost(a.address);
            require(a.address == e.at("address").get<std::string>() && a.name == e.at("name").get<std::string>() &&
                        a.company == e.at("owner").get<std::string>() && a.security.type == e.at("kind") &&
                        a.security.speed == e.at("speed") && a.security.action == e.at("action") &&
                        a.loginDifficulty == e.at("difficulty") && a.running && a.externallyOpen && a.revelationVersion == 0.0f &&
                        h && h->location.x == e.at("x") && h->location.y == e.at("y") && h->display == 1 &&
                        h->listed == e.at("listed") && h->targetable == e.at("targetable") &&
                        formatSessionText(content, "en", h->name) == a.name && formatSessionText(content, "en", h->owner) == a.company,
                    "Generated host identity, placement or presentation differs");
            if (i == 1) require(h->files && h->files->memory().size() == e.at("capacity") &&
                                    a.accounts().at(0).password == e.at("password").get<std::string>(),
                                "Government capacity/password sequence differs");
        }
        const auto &bank = result.findComputer("443.65.765.2")->records;
        require(bank.entries().size() == 84 && bank.nextId() == 85, "Academic record identity counter differs");
        for (std::size_t i = 0; i < bank.entries().size(); ++i)
            require(bank.entries()[i].id == v.at("records")[i].at("id") &&
                        bank.entries()[i].fields == v.at("records")[i].at("fields").get<RecordFields>(),
                    "Academic field bytes, account order or sorted record identity differs");
        require(decodeSessionRecord(encodeSessionRecord(result, content), profile, content).population == result.population,
                "Generated population did not round trip");
    }
    require(encodeSessionRecord(state, content) == original, "Generation changed caller");
    require(baseline.has_value(), "Missing canonical naming vector");
    auto captured = state;
    const auto capturedPool = [](std::string_view prefix, int count) {
        auto result = pool(prefix, count);
        result.resize(result.find("DiscardedFinalToken")); return result;
    };
    captured.personNames = SessionPersonNames{"Ada\tRobin\n", capturedPool("Surname", 160), capturedPool("Alias", 80)};
    const auto capturedBytes = encodeSessionRecord(captured, content);
    reads.clear();
    require(preparePopulation(content, captured, source).sameWorld(*baseline) && reads == std::vector<std::string>{"data/wordlist.txt"},
            "Known naming pools read retail names, dropped their final token or changed the native RNG sequence");
    for (const auto &[field, path] : {std::pair{&SessionPersonNames::forenames, "data/fornames.txt"},
                                     std::pair{&SessionPersonNames::surnames, "data/surnames.txt"},
                                     std::pair{&SessionPersonNames::aliases, "data/agentaliases.txt"}}) {
        auto exhausted = captured; (exhausted.personNames.value().*field).clear(); reads.clear();
        require(preparePopulation(content, exhausted, source).sameWorld(*baseline) &&
                    reads == std::vector<std::string>{path, "data/wordlist.txt"},
                "Known exhaustion did not reload only the selected missing pool");
    }
    rejects([&] { preparePopulation(selected("naming-bad-kind"), captured, source); });
    require(encodeSessionRecord(captured, content) == capturedBytes, "Rejected naming lookup changed captured pools");
    reads.clear();
    const auto paths = preparePopulation(selected("paths"), state, source);
    require(std::ranges::all_of(paths.population->people, [](const auto &p) { return p.name.starts_with("Lua Custom"); }) &&
                std::ranges::find(reads, "data/fornames.txt") == reads.end() &&
                std::ranges::find(reads, "data/surnames.txt") == reads.end(), "Lua name paths fell back to retail pools");
    const auto customContent = selected("custom");
    const auto custom = preparePopulation(customContent, state, {mask, unavailable.read});
    const auto &p = custom.population->people.at(0);
    SessionRandom random(state.randomSeed); random.draw(7, 7); random.draw(7, 7);
    require(custom.population->people.size() == 1 && p.name == "Scripted Learner" && p.age == 88 &&
                p.agent == SessionAgentFacts{"LuaHandle"} && p.ratings.uplink == 42 && p.ratings.uplinkScore == 777 && custom.randomSeed == random.state() && !custom.personNames,
            "C++ overrode Lua cohort, attributes or selected qualification RNG");
    const auto &customBank = custom.findComputer("lua-1")->records;
    require(customBank.entries().size() == 2 && customBank.first("Name", "Agent")->fields ==
                RecordFields{{"Name","Agent"},{"IQ","314"},{"Other","Lua"}},
            "Nested academic production bypassed replacement or added native defaults");
    auto named = preparePopulation(selected("named-custom"), state, {mask, unavailable.read});
    require(named.personNames == SessionPersonNames{"Captured\nPool", "", "Alias Alias"},
            "Selected naming capture normalized, rejected exhaustion or invented pools");
    named.personNames.reset();
    require(named.sameWorld(custom), "Naming capture changed custom population facts or RNG");
    require(preparePopulation(customContent, captured, {mask, unavailable.read}).personNames == captured.personNames,
            "Existing v2 population providers lost captured input pools");
    const auto emptyContent = selected("empty");
    const auto empty = preparePopulation(emptyContent, state, {mask, unavailable.read});
    require(empty.population && empty.population->people.empty() && !empty.population->academicHost &&
                empty.randomSeed == state.randomSeed, "Lua empty population was rejected or populated implicitly");
    require(preparePopulation(selected("module-error"), empty, unavailable).population == empty.population,
            "Known empty population accessed provider or source");
    rejects([&] { prepareSocialSecurity(selected("naming-social"), empty, source); });
    for (const auto name : {"module-error","missing-world","double-world","module-host","double-role","social-host","old-computer",
                           "unknown-person","duplicate-agent","bad-age","dangling","late-error","bad-key","budget",
                           "feature","retired-feature","missing-export","schema","signature","nested-error",
                           "naming-missing","naming-module","naming-before-world","naming-unknown","naming-double",
                           "actor-failure","naming-large","naming-nul","naming-utf8","naming-late-error","naming-budget","naming-v2-host"}) {
        rejects([&] { preparePopulation(selected(name), state, source); });
        require(encodeSessionRecord(state, content) == original, "Failed population changed caller/RNG");
    }
    const CompanyWorldSource emptyPool{source.mask, [](std::string_view) { return bytes("OnlyFinalToken\n"); }};
    rejects([&] { preparePopulation(content, state, emptyPool); });
    auto token = std::make_shared<std::atomic_bool>(true);
    rejects([&] { preparePopulation(content, state, source, token); });
    token->store(false);
    const CompanyWorldSource cancelled{mask, [&](std::string_view) { token->store(true); return bytes("cancel"); }};
    rejects([&] { preparePopulation(selected("naming-cancel"), state, cancelled, token); });
    require(encodeSessionRecord(state, content) == original, "Cancelled naming capture changed caller/RNG");

    checkpoint(root / "state", profile);
    auto older = state; older.generation = 0;
    storage.save(older, content);
    const auto before = storage.load(profile, content)->record;
    auto opening = prepareSession(storage, content, profile, {}, {}, &source);
    require(opening.state()->population && opening.state()->population->people.size() == 80 &&
                opening.state()->socialSecurity && opening.state()->socialSecurity->host &&
                opening.state()->findComputer(*opening.state()->socialSecurity->host)->records.entries().size()==84 &&
                opening.state()->missions == state.missions && opening.state()->date == state.date &&
                opening.state()->links == state.links && storage.load(profile, content)->record == before,
            "Missing-population restore changed saved gameplay or wrote files");
    GameSession game; game.publish(opening, content);
    require(storage.load(profile, content)->record == before, "Restored publication saved without explicit request");
    game.save(storage, content);
    require(storage.load(profile, content)->state.population == game.state()->population, "Explicit save lost population");
    checkpoint(root / "created", profile);
    SessionStorage fresh(root / "created");
    auto newOpening = prepareSession(fresh, content, profile, [&](ScriptCancellation) { auto initial = older; initial.generation = 0; return initial; }, {}, &source);
    require(newOpening.state()->population && newOpening.state()->population->people.size() == 80,
            "New-session opening skipped population");
    GameSession created; created.publish(newOpening, content);
    require(fresh.load(profile, content)->state.population == created.state()->population, "First save omitted population");
    std::cout << "160 independent person/qualification vectors, 326 device vectors, custom content, rollback and opening checks passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && argc != 5) return 2;
        run(argv[1], argv[2], argv[3], argc == 5);
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
