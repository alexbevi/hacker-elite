// SPDX-License-Identifier: GPL-3.0-or-later
#include "administrator_world_fixture.h"
#include "game/company_administrators.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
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
        require(std::string_view(e.what()).find("replacement-private-marker") == std::string_view::npos,
                "Replacement exposed private provider error"); return;
    }
    throw std::runtime_error("Expected administrator replacement rejection");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
SessionActorReference actor(std::string_view kind) {
    if (kind == "person") return PersonActor{7};
    if (kind == "mailbox") return MailboxActor{"Fixture Company"};
    require(kind == "player", "Unknown fixture actor"); return PlayerActor{};
}
void status(SessionState &state, const SessionActorReference &who, std::optional<std::int32_t> value) {
    if (const auto *p = std::get_if<PersonActor>(&who)) {
        require(value.has_value(), "Population status cannot be unknown");
        std::ranges::find(state.npcWorld->people, p->person, &SessionNpcPerson::person)->status = *value;
    } else if (const auto *m = std::get_if<MailboxActor>(&who)) {
        std::ranges::find(state.actorWorld->mailboxes, m->company, &SessionMailboxPerson::company)->status = value;
    } else { require(value.has_value(), "Player status cannot be unknown"); state.npcWorld->playerStatus = *value; }
}
void administrators(SessionState &state, std::string_view name) {
    const std::array<std::string, 8> names{std::string(name), "", std::string(name), "Other owner",
        std::string(name), "Unknown admin", "", "Unresolved captured name"};
    for (std::size_t i = 0; i < names.size(); ++i) state.companyWorld->companies[i].administrator = names[i];
}
Json observation(const SessionState &state) {
    Json names = Json::array();
    for (const auto &company : state.companyWorld->companies) {
        require(company.administrator.has_value(), "Replacement lost administrator capture");
        names.push_back({company.name, *company.administrator});
    }
    return {{"after", std::get<std::uint32_t>(state.randomSeed.value())}, {"administrators", names}};
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    const OnboardingProfile profile{{"Agent", "replacement-fixture-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []() -> Image { throw std::runtime_error("Unexpected replacement mask"); },
        [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Unexpected replacement resource"); }};
    if (restart) {
        for (const auto name : {"status", "repair", "custom", "fallback", "nested-custom"}) {
            const auto rules = std::string_view(name) == "custom" ? selected("custom") : content;
            SessionStorage storage(root / "saved" / name); const auto saved = storage.load(profile, rules);
            require(saved.has_value(), "Fresh process lost replacement state");
            const auto continued = prepareCompanyAdministratorRepair(rules, saved->state, unavailable);
            Json expected; std::ifstream(root / (std::string(name) + "-continued.json")) >> expected;
            require(Json(encodeSessionRecord(continued, rules)) == expected, "Restored repair differs from uninterrupted policy");
            const auto changed = selected("module-error"); const auto inspected = storage.load(profile, changed);
            require(inspected && inspected->record == saved->record, "Slot inspection activated replacement policy");
            rejects([&] { prepareCompanyAdministratorRepair(changed, inspected->state, unavailable); });
            require(storage.load(profile, changed)->record == inspected->record, "Failed repair wrote storage");
        }
        std::cout << "Fresh process retained raw state and selected repair continuation without writes\n"; return;
    }
    auto state = createSession(content, profile, mask(), SessionRandom(12345)); Test::addAdministratorWorld(state);
    administrators(state, "Saved owner é"); state.validate(content);
    const auto retained = [&](const SessionState &before, SessionState after, const ContentSet &rules,
                              const std::optional<SessionActorReference> &changed = {}) {
        require(after.companyWorld->companies.size() == before.companyWorld->companies.size(), "Replacement unexpectedly created a company");
        for (std::size_t i = 0; i < before.companyWorld->companies.size(); ++i)
            after.companyWorld->companies[i].administrator = before.companyWorld->companies[i].administrator;
        if (changed) status(after, *changed, before.actorFacts(*changed)->status);
        after.randomSeed = before.randomSeed;
        require(encodeSessionRecord(after, rules) == encodeSessionRecord(before, rules),
                "Replacement changed facts outside names, requested status and RNG");
    };
    Json vectors; std::ifstream(root / "vectors.json") >> vectors; Json actual = Json::array();
    for (const auto &v : vectors) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>();
        const auto who = actor(v.at("actor").get<std::string>());
        status(input, MailboxActor{"Fixture Company"}, 0);
        input.companyWorld->companies[0].mailboxTargetable = v.at("mailbox").get<bool>();
        input.npcWorld->people[1].status = v.at("other_status").get<std::int32_t>();
        administrators(input, input.actorFacts(who)->name);
        const auto nextStatus = v.at("status").get<std::int32_t>();
        const auto result = preparePersonStatus(content, input, unavailable, who, nextStatus);
        require(result.actorFacts(who)->status == nextStatus, "Requested raw canonical status was not applied");
        actual.push_back(observation(result)); retained(input, result, content, who);
    }
    std::ofstream(root / "actual.json") << actual.dump();
    Json repairVectors; std::ifstream(root / "repair-vectors.json") >> repairVectors; Json repairs = Json::array();
    for (const auto &v : repairVectors) {
        auto input = state; input.randomSeed = v.at("seed").get<std::uint32_t>();
        status(input, PersonActor{7}, 1); status(input, PersonActor{9}, v.at("other_status").get<std::int32_t>());
        status(input, MailboxActor{"Fixture Company"}, v.at("mailbox_status").get<std::int32_t>());
        input.companyWorld->companies[0].mailboxTargetable = v.at("mailbox").get<bool>();
        input.companyWorld->companies[5].administrator = "internal@Fixture Company.net";
        const auto result = prepareCompanyAdministratorRepair(content, input, unavailable);
        repairs.push_back(observation(result)); retained(input, result, content);
    }
    std::ofstream(root / "repairs.json") << repairs.dump();
    const auto baseline = encodeSessionRecord(state, content);
    auto handleName = state; handleName.companyWorld->companies[0].administrator = profile.registration.name;
    require(prepareCompanyAdministratorRepair(content, handleName, unavailable).sameWorld(handleName),
            "Repair treated the registered handle as canonical PLAYER");
    auto caseName = state; administrators(caseName, "saved owner é");
    const auto caseResult = preparePersonStatus(content, caseName, unavailable, PersonActor{7}, 1);
    require(caseResult.randomSeed == caseName.randomSeed && caseResult.companyWorld == caseName.companyWorld,
            "Administrator replacement ignored exact name case");
    retained(caseName, caseResult, content, PersonActor{7});
    const auto normal = preparePersonStatus(content, state, unavailable, PersonActor{7}, 1);
    auto partial = state; partial.financial.reset(); partial.initializedWorld.reset();
    partial.socialSecurity.reset(); partial.criminal.reset();
    const auto partialStatus = preparePersonStatus(content, partial, unavailable, PersonActor{7}, 1);
    require(observation(partialStatus) == observation(normal), "Existing-person replacement required unrelated record domains");
    retained(partial, partialStatus, content, PersonActor{7});
    auto partialInvalid = partial; status(partialInvalid, PersonActor{7}, 1);
    require(prepareCompanyAdministratorRepair(content, partialInvalid, unavailable).sameWorld(partialStatus),
            "Repair populated or required unrelated record domains");
    for (auto &p : partial.population->people) p.targetable = p.id == 7;
    const auto partialRecord = encodeSessionRecord(partial, content);
    rejects([&] { preparePersonStatus(content, partial, unavailable, PersonActor{7}, 1); });
    require(encodeSessionRecord(partial, content) == partialRecord, "Missing factory prerequisites leaked a status change");
    const auto customRules = selected("custom"); const auto custom = preparePersonStatus(customRules, state, unavailable, PersonActor{7}, 0);
    require(custom.companyWorld->companies[0].administrator == "Lua replacement 0" && custom.npcWorld->people[0].status == 0 &&
            custom.randomSeed == state.randomSeed, "C++ imposed the default zero-status gate on a custom rule");
    retained(state, custom, customRules, PersonActor{7});
    const auto repairedCustom = prepareCompanyAdministratorRepair(customRules, state, unavailable);
    require(repairedCustom.companyWorld->companies[0].administrator == "Lua repair", "Custom repair decision was ignored");
    retained(state, repairedCustom, customRules);
    for (const auto name : {"module-error", "module-host", "double", "outside", "negative", "large", "embedded-nul", "utf8",
             "initializer-host", "status-write", "late-error", "budget", "feature", "signature", "schema"}) {
        rejects([&] { const auto rules = selected(name); preparePersonStatus(rules, state, unavailable, PersonActor{7}, 1); });
        rejects([&] { const auto rules = selected(name); prepareCompanyAdministratorRepair(rules, state, unavailable); });
        require(encodeSessionRecord(state, content) == baseline, "Rejected replacement changed accepted input");
    }
    auto unknown = state; unknown.companyWorld->companies[0].administrator.reset();
    require(encodeSessionRecord(prepareCompanyAdministratorRepair(selected("module-error"), unknown, unavailable), content) ==
            encodeSessionRecord(unknown, content), "Incomplete repair activated a provider");
    rejects([&] { preparePersonStatus(content, unknown, unavailable, PersonActor{7}, 1); });
    auto unknownStatus = state; unknownStatus.companyWorld->companies[0].administrator = "internal@Fixture Company.net";
    rejects([&] { prepareCompanyAdministratorRepair(content, unknownStatus, unavailable); });
    const auto setKnown = preparePersonStatus(content, unknownStatus, unavailable, MailboxActor{"Fixture Company"}, 0);
    require(setKnown.actorWorld->mailboxes[0].status == 0, "Explicit status did not replace unknown mailbox metadata");
    retained(unknownStatus, setKnown, content, MailboxActor{"Fixture Company"});
    rejects([&] { preparePersonStatus(content, state, unavailable, PersonActor{999}, 1); });
    rejects([&] { preparePersonStatus(content, state, unavailable, MailboxActor{"Government"}, 1); });

    auto fallbackInput = state;
    for (auto &p : fallbackInput.population->people) p.targetable = p.id == 7;
    int masks = 0; std::vector<std::string> reads;
    const CompanyWorldSource source{[&] { ++masks; return mask(); }, [&](std::string_view key) {
        reads.emplace_back(key); require(key == "data/wordlist.txt", "Unexpected replacement source");
        const std::string words = "alpha bravo charlie\n"; return std::vector<std::uint8_t>(words.begin(), words.end());
    }};
    const auto fallbackRecord = encodeSessionRecord(fallbackInput, content);
    const auto fallback = preparePersonStatus(content, fallbackInput, source, PersonActor{7}, 1);
    require(fallback.population->people.size() == 5 && fallback.population->people.back().id == 12 &&
            fallback.npcWorld->people[0].status == 1 && masks == 1 && reads == std::vector<std::string>{"data/wordlist.txt"},
            "Replacement lost status or its exact factory candidate");
    std::ofstream(root / "fallback.json") << Json{{"name", fallback.population->people.back().name}, {"observation", observation(fallback)}}.dump();
    auto invalid = fallbackInput; status(invalid, PersonActor{7}, 1); masks = 0; reads.clear();
    const auto repaired = prepareCompanyAdministratorRepair(content, invalid, source);
    require(repaired.sameWorld(fallback) && masks == 1 && reads.size() == 1, "Repair fallback differs from native status replacement");
    const auto nestedRules = selected("nested-custom"); masks = 0; reads.clear();
    const auto nested = preparePersonStatus(nestedRules, fallbackInput, source, PersonActor{7}, 1);
    SessionRandom expected(fallbackInput.randomSeed); expected.draw(7, 7); expected.draw(1, 1); expected.draw(1, 1);
    require(nested.population->people.back().name == "Replacement Lua" && nested.randomSeed == expected.state() &&
            nested.financial == fallbackInput.financial && masks == 1 && reads.empty(),
            "Replacement ignored selected factory or reran its first selection");
    for (const auto name : {"nested-error", "record-error"}) {
        rejects([&] { const auto rules = selected(name); preparePersonStatus(rules, fallbackInput, source, PersonActor{7}, 1); });
        require(encodeSessionRecord(fallbackInput, content) == fallbackRecord, "Nested failure leaked status or administrator/factory effects");
    }
    auto cancellation = std::make_shared<std::atomic<bool>>(true);
    rejects([&] { preparePersonStatus(content, state, unavailable, PlayerActor{}, 0, cancellation); });
    cancellation->store(false);
    const CompanyWorldSource cancelled{[&] { cancellation->store(true); return mask(); }, source.read};
    rejects([&] { preparePersonStatus(content, fallbackInput, cancelled, PersonActor{7}, 1, cancellation); });
    require(encodeSessionRecord(fallbackInput, content) == fallbackRecord, "Cancelled replacement changed input");
    fs::create_directory(root / "saved");
    for (const auto &[name, value] : std::vector<std::pair<std::string, SessionState>>{
            {"status", normal}, {"repair", repaired}, {"custom", custom}, {"fallback", fallback}, {"nested-custom", nested}}) {
        const auto rules = name == "custom" ? customRules : content;
        const auto home = root / "saved" / name; fs::create_directory(home);
        auto checkpoint = profile; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(home);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Cannot create replacement checkpoint");
        SessionStorage storage(home); auto saved = value; saved.generation = 0; storage.save(saved, rules);
        const auto loaded = storage.load(profile, rules);
        const auto next = prepareCompanyAdministratorRepair(rules, loaded->state, unavailable);
        std::ofstream(root / (name + "-continued.json")) << Json(encodeSessionRecord(next, rules)).dump();
    }
    std::cout << "Status/replacement candidates, custom repair, rollback and captured continuation passed\n";
}
}
int main(int argc, char **argv) {
    try { if (argc != 4 && argc != 5) throw std::runtime_error("Expected data, base and fixtures");
        run(argv[1], argv[2], argv[3], argc == 5); return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
