// SPDX-License-Identifier: GPL-3.0-or-later
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include "game/company_administrators.h"
#include "game/game_date.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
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
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("administrator-private-marker") == std::string_view::npos,
                "Administrator failure exposed private provider error"); return;
    }
    throw std::runtime_error("Expected administrator preparation rejection");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
std::string pool(const char *prefix, int count) {
    std::string result;
    for (int i = 0; i < count; ++i) result += std::string(prefix) + std::to_string(i) + "\n";
    return result;
}
Json observation(const SessionState &state) {
    Json names = Json::array();
    for (const auto &company : state.companyWorld->companies) {
        require(company.administrator.has_value(), "Preparation left an administrator unknown");
        names.push_back({company.name, *company.administrator});
    }
    return {{"after", state.randomSeed}, {"administrators", names}};
}
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root); profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create checkpoint");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    const OnboardingProfile profile{{"Agent", "administrator-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []() -> Image { throw std::runtime_error("Unexpected administrator mask access"); },
        [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Unexpected administrator resource access"); }};
    const auto changed = selected("module-error");
    if (restart) {
        for (const auto name : {"default", "custom", "fallback", "nested-custom"}) {
            SessionStorage storage(root / "saved" / name); const auto saved = storage.load(profile, changed);
            require(saved.has_value(), "Fresh process lost administrator state");
            require(encodeSessionRecord(prepareCompanyAdministrators(changed, saved->state, unavailable), changed) == saved->record,
                    "Known names activated changed provider or altered saved state");
        }
        std::cout << "Fresh process retained captured administrators without rules, sources or writes\n"; return;
    }
    auto state = createSession(content, profile, mask(), SessionRandom(12345));
    Test::addFinancialWorld(state); Test::addActorWorld(state);
    state.actorWorld->mailboxes[0].status.reset();
    state.npcWorld = SessionNpcWorld{17, {{7, 0, {}, {}, {}}, {9, 0, {}, {}, {}}}};
    for (const auto &name : {"Zed", "Ada"}) {
        auto p = state.population->people.front(); p.id = state.population->nextPersonId++; p.name = name;
        state.population->people.push_back(p); state.npcWorld->people.push_back({p.id, 0, {}, {}, {}});
        state.actorWorld->order.push_back(PersonActor{p.id});
    }
    for (const auto &name : {"KCompany", "ACompany", "ZCompany", "Government", "Uplink", "Player", "ExistingCorp"})
        state.companyWorld->companies.push_back({name, "", "", 0, 0, 0, 0, false});
    state.companyWorld->companies[1].administrator = "";
    state.companyWorld->companies.back().administrator = "Unresolved captured name";
    for (const auto &address : {"academic", "social", "criminal"}) {
        auto c = state.companyWorld->computers.front(); c.address = address; c.name = address; c.records = {};
        state.companyWorld->computers.push_back(std::move(c));
        auto h = *state.findHost(Test::companyPublic); h.address = address; state.hosts.push_back(std::move(h));
    }
    state.population->academicHost = "academic"; state.socialSecurity = SessionSocialSecurity{"social"};
    state.criminal = SessionCriminalDatabase{"criminal"};
    state.personNames = SessionPersonNames{"Ada\nRobin", pool("Surname", 160), pool("Alias", 80)};
    state.date = GameDate::fromFields({2010, 4, 1, 0, 0, 0})->seconds(); state.generation = 1; state.randomSeed = 12345;
    for (auto &h : state.hosts) h.location = {12, 13};
    state.validate(content);
    const auto retains = [&](const SessionState &before, SessionState after, const ContentSet &rules) {
        require(after.companyWorld->companies.size() == before.companyWorld->companies.size(), "Selection created an unexpected company");
        for (std::size_t i = 0; i < before.companyWorld->companies.size(); ++i)
            after.companyWorld->companies[i].administrator = before.companyWorld->companies[i].administrator;
        after.randomSeed = before.randomSeed;
        require(encodeSessionRecord(after, rules) == encodeSessionRecord(before, rules), "Administrator selection altered unrelated facts");
    };
    Json vectors; std::ifstream(root / "vectors.json") >> vectors; Json actual = Json::array();
    for (const auto &v : vectors) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>();
        input.population->people[3].targetable = v.at("ada").get<bool>();
        input.npcWorld->people[1].status = v.at("other_status").get<std::int32_t>();
        input.companyWorld->companies[0].mailboxTargetable = v.at("mailbox").get<bool>();
        input.actorWorld->mailboxes[0].status = 0;
        const auto result = prepareCompanyAdministrators(content, input, unavailable);
        actual.push_back(observation(result)); retains(input, result, content);
        require(encodeSessionRecord(prepareCompanyAdministrators(changed, result, unavailable), changed) == encodeSessionRecord(result, changed),
                "Known administrator preparation reran or consumed RNG");
    }
    std::ofstream(root / "actual.json") << actual.dump();
    const auto baseline = encodeSessionRecord(state, content);
    const auto standard = prepareCompanyAdministrators(content, state, unavailable);
    const auto customRules = selected("custom"); const auto custom = prepareCompanyAdministrators(customRules, state, unavailable);
    require(custom.companyWorld->companies[0].administrator == "Lua unresolved 0" &&
            custom.companyWorld->companies[2].administrator == "Lua unresolved 2" && custom.randomSeed == state.randomSeed,
            "Custom administrator decisions were replaced");
    retains(state, custom, customRules);
    for (const auto name : {"module-error", "module-host", "missing", "double", "known", "outside", "negative",
             "large", "nul", "utf8", "status-index", "status-unknown", "late-error", "budget", "feature", "signature", "schema"}) {
        rejects([&] { const auto rules = selected(name); prepareCompanyAdministrators(rules, state, unavailable); });
        require(encodeSessionRecord(state, content) == baseline, "Rejected administrator rule changed input");
    }
    for (int domain = 0; domain < 4; ++domain) {
        auto input = state;
        if (domain == 0) input.actorWorld.reset();
        if (domain == 1) input.npcWorld.reset();
        if (domain == 2) input.socialSecurity.reset();
        if (domain == 3) input.criminal.reset();
        require(encodeSessionRecord(prepareCompanyAdministrators(changed, input, unavailable), changed) == encodeSessionRecord(input, changed),
                "Incomplete prerequisite domains activated administrator preparation");
    }
    int masks = 0; std::vector<std::string> reads; auto cancellation = std::make_shared<std::atomic<bool>>(false);
    const CompanyWorldSource source{[&] { ++masks; return mask(); }, [&](std::string_view key) {
        reads.emplace_back(key); require(key == "data/wordlist.txt", "Unexpected factory source");
        const std::string words = "alpha bravo charlie\n"; return std::vector<std::uint8_t>(words.begin(), words.end());
    }};
    auto fallbackInput = state;
    for (auto &person : fallbackInput.population->people) person.targetable = false;
    const auto fallbackRecord = encodeSessionRecord(fallbackInput, content);
    const auto fallback = prepareCompanyAdministrators(content, fallbackInput, source);
    const auto &person = fallback.population->people.back();
    require(fallback.population->people.size() == state.population->people.size() + 1 && person.id == 12 && !person.agent &&
            fallback.companyWorld->companies.size() == state.companyWorld->companies.size() + 1 &&
            fallback.npcWorld->people.back().person == person.id && fallback.npcWorld->people.back().status == 0 &&
            fallback.actorWorld->order.back() == SessionActorReference(PersonActor{person.id}) &&
            masks == 1 && reads == std::vector<std::string>{"data/wordlist.txt"},
            "Administrator fallback lost its created person or regenerated sources");
    std::ofstream(root / "fallback.json") << Json{{"name", person.name}, {"observation", observation(fallback)}}.dump();
    const auto nestedRules = selected("nested-custom"); masks = 0; reads.clear();
    const auto nested = prepareCompanyAdministrators(nestedRules, fallbackInput, source);
    require(nested.population->people.back().id == 12 && nested.population->people.back().name == "Fallback Lua" &&
            nested.financial == fallbackInput.financial && nested.companyWorld->companies.size() == state.companyWorld->companies.size() &&
            masks == 1 && reads.empty(), "Administrator fallback ignored selected factory");
    SessionRandom nestedRandom(fallbackInput.randomSeed); nestedRandom.draw(7, 7);
    // Three eligible unknown companies: the factory supplies the first boss;
    // five later selections each retain the sole new eligible person.
    for (int i = 0; i < 5; ++i) nestedRandom.draw(1, 1);
    require(nested.randomSeed == nestedRandom.state(), "Factory fallback reran selection or added a draw");
    for (const auto name : {"nested-error", "nested-unknown-company", "record-error"}) {
        rejects([&] { const auto rules = selected(name); prepareCompanyAdministrators(rules, fallbackInput, source); });
        require(encodeSessionRecord(fallbackInput, content) == fallbackRecord, "Nested failure published partial administrator/factory state");
    }
    cancellation->store(true);
    rejects([&] { prepareCompanyAdministrators(content, fallbackInput, source, cancellation); }); cancellation->store(false);
    const CompanyWorldSource cancelled{[&] { cancellation->store(true); return mask(); }, source.read};
    rejects([&] { prepareCompanyAdministrators(content, fallbackInput, cancelled, cancellation); });
    require(encodeSessionRecord(fallbackInput, content) == fallbackRecord, "Cancellation changed administrator input");

    auto maximum = state;
    while (maximum.population->people.size() < 256) {
        auto p = maximum.population->people.front(); p.id = maximum.population->nextPersonId++;
        p.name = "Person " + std::to_string(p.id); maximum.population->people.push_back(p);
        maximum.npcWorld->people.push_back({p.id, 0, {}, {}, {}}); maximum.actorWorld->order.push_back(PersonActor{p.id});
    }
    // Every company contributes a mailbox, including the synthetic owner-only companies.
    for (auto &company : maximum.companyWorld->companies) {
        company.administrator.reset();
        if (company.mailbox.empty()) {
            company.mailbox = "internal@" + company.name;
            maximum.actorWorld->mailboxes.push_back({company.name, {}, {}});
            maximum.actorWorld->order.push_back(MailboxActor{company.name});
        }
    }
    while (maximum.companyWorld->companies.size() < 256) {
        const auto name = "Company " + std::to_string(maximum.companyWorld->companies.size());
        maximum.companyWorld->companies.push_back({name, "internal@" + name, "", 0, 0, 0, 0, false});
        maximum.actorWorld->mailboxes.push_back({name, {}, {}}); maximum.actorWorld->order.push_back(MailboxActor{name});
    }
    const auto bounded = prepareCompanyAdministrators(content, maximum, unavailable);
    require(bounded.actorWorld->order.size() == 513 && bounded.population == maximum.population,
            "Default limits rejected or truncated the complete actor/company bounds");
    retains(maximum, bounded, content);
    fs::create_directory(root / "saved");
    for (const auto &[name, value] : std::vector<std::pair<std::string, SessionState>>{
            {"default", standard}, {"custom", custom}, {"fallback", fallback}, {"nested-custom", nested}}) {
        checkpoint(root / "saved" / name, profile); SessionStorage storage(root / "saved" / name);
        auto saved = value; saved.generation = 0;
        storage.save(saved, name == "custom" ? customRules : name == "nested-custom" ? nestedRules : content);
    }
    std::cout << "Default/custom administrator candidates, factory composition, rollback and full cohort bounds passed\n";
}
}
int main(int argc, char **argv) {
    try { if (argc != 4 && argc != 5) throw std::runtime_error("Expected data, base and fixtures");
        run(argv[1], argv[2], argv[3], argc == 5); return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
