// SPDX-License-Identifier: GPL-3.0-or-later
#include "administrator_world_fixture.h"
#include "game/game_session.h"
#include "game/person_legal.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
#include "profiles/onboarding_identity.h"
#include "resources/resources.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string stage = "initialization";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
SessionActorReference actor(std::string_view name) {
    if (name == "player") return PlayerActor{};
    if (name == "mailbox") return MailboxActor{"Fixture Company"};
    return PersonActor{7};
}
SessionState fixture(const ContentSet &content, const Json &test) {
    OnboardingProfile profile{{"Agent", "legal-private-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addAdministratorWorld(state);
    for (auto &company : state.companyWorld->companies) if (!company.administrator) company.administrator = "";
    for (auto &person : state.population->people) person.targetable = person.name == "Zed" && !test.value("fallback", false);
    state.actorWorld->mailboxes[0].status = 0;
    const auto kind = test.value("actor", "agent");
    const auto reference = actor(kind);
    const auto rank = test.value("rank", 3);
    if (kind == "player") state.uplinkRating = rank;
    else if (kind == "mailbox") state.actorWorld->mailboxes[0].ratings.uplink = rank;
    else {
        state.population->people[0].ratings.uplink = test.value("unknown_rank", false) ? std::nullopt : std::optional(rank);
        if (kind == "agent" && !test.value("unknown_alias", false)) state.population->people[0].agent = SessionAgentFacts{"CapturedAlias"};
        else state.population->people[0].agent.reset();
    }
    const auto name = std::string(state.actorFacts(reference)->name);
    const auto status = test.value("status", 0);
    if (kind == "player") state.npcWorld->playerStatus = status;
    else if (kind == "mailbox") state.actorWorld->mailboxes[0].status = status;
    else state.npcWorld->people[0].status = status;
    if (test.value("replace", false)) state.companyWorld->companies[0].administrator = name;
    state.news = std::vector<SessionNews>{{state.date-1, 77, "old", "", std::string("Old headline"), SessionNewsText{std::string("Old details")}}};
    if (test.value("unknown_news", false)) state.news.reset();
    if (test.value("full", false)) state.news->resize(4096, state.news->front());
    state.randomSeed = test.value("seed", 12345u);
    state.worldSchedule.emplace(); state.loanInterestNext = state.date + 100;
    state.worldSchedule->insert(WorldEventKind::LoanInterest, *state.loanInterestNext);
    state.validate(content); return state;
}
WorldEventKind event(std::string_view name) {
    if (name == "arrest") return WorldEventKind::Arrest;
    if (name == "arrest-warning") return WorldEventKind::ArrestWarning;
    if (name == "shot-by-feds") return WorldEventKind::ShotByFeds;
    if (name == "shot-by-feds-warning") return WorldEventKind::ShotByFedsWarning;
    return WorldEventKind::LoanInterest;
}
Json observe(const ContentSet &content, const SessionState &before, const SessionState &after, const Json &test) {
    require(after.worldSchedule == before.worldSchedule && after.date == before.date && after.generation == before.generation,
            "Legal candidate changed queue ownership, clock or storage generation");
    require(after.gateway == before.gateway && after.account == before.account && after.financial == before.financial &&
            after.missions == before.missions && after.messages == before.messages && after.hosts == before.hosts,
            "Legal candidate changed unrelated money, gateway, mission, mail or host state");
    Json news = Json::array();
    if (after.news) for (const auto &item : *after.news) {
        const auto text = [&](const SessionNewsText &value) -> std::string {
            if (const auto *literal = std::get_if<std::string>(&value)) return *literal;
            require(std::get<SessionText>(value).behavior == personLegalTarget, "News producer was not engine stamped");
            return formatSessionText(content, "en", std::get<SessionText>(value));
        };
        news.push_back({{"type", item.type}, {"data1", item.data1}, {"data2", item.data2},
            {"headline", text(item.headline)}, {"details", item.details ? Json(text(*item.details)) : Json(nullptr)}});
        require(item.date == (item.type == 77 ? before.date-1 : before.date), "News did not capture its processing date");
    }
    return {{"after", std::get<std::uint32_t>(after.randomSeed.value())}, {"status", *after.actorFacts(actor(test.value("actor", "agent")))->status},
        {"administrator", *after.companyWorld->companies[0].administrator},
        {"people", after.population->people.size()}, {"news", after.news ? news : Json(nullptr)}};
}
struct PlotStatusCase {
    bool failing = false;
    bool administratorBirth = false;
    bool randomTarget = false;
};
void plotStatus(const ContentSet &content, const fs::path &home, Resources::Reader resources, PlotStatusCase test) {
    auto initial = fixture(content, {{"replace", true}, {"fallback", test.administratorBirth}});
    if (test.randomTarget) {
        for (auto &person : initial.population->people) {
            person.ratings.uplink = person.id == 7 ? 3 : 0;
            if (person.id == 7) {
                person.targetable = true;
                person.agent.reset();
            }
        }
    }
    initial.companyWorld->companies.back().administrator = "";
    for (auto &computer : initial.companyWorld->computers)
        if (computer.address == initial.criminal->host) computer.cypherDifficulty = 300;
    initial.setCampaignProgramVersion("revelation", 0.1f);
    initial.worldSchedule->insertPlotScene(initial.date - 1, {8, 1});
    initial.generation = 0;
    auto checkpoint = initial.profile;
    checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    fs::create_directory(home);
    const OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create plot status checkpoint");
    const SessionStorage storage(home);
    storage.save(initial, content);
    GameSession game;
    auto opening = prepareSession(storage, content, initial.profile, {}, {}, nullptr, resources);
    game.publish(opening, content);
    auto &world = *game.state();
    world.bootComplete = true;
    world.worldNextUpdate = world.date - 1;
    const auto before = world;
    const auto *const people = world.population->people.data();
    const auto *const company = world.companyWorld->companies.data();
    if (test.failing) {
        bool rejected = false;
        try { (void)game.prepareWorldUpdate(); }
        catch (const std::exception &error) {
            require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos,
                    "Plot status exposed the private callback error");
            rejected = true;
        }
        require(rejected && world.sameWorld(before), "Late scene failure published status, administrators or queue");
        return;
    }
    auto update = game.prepareWorldUpdate();
    require(world.sameWorld(before), "Plot status published during preparation");
    auto stale = game.prepareWorldUpdate();
    game.commitSecurity(update);
    bool rejected = false;
    try { game.commitSecurity(stale); }
    catch (const std::exception &) { rejected = true; }
    require(rejected, "Plot status accepted a stale publication");
    const auto expectedAdministrator = test.administratorBirth ? "Fallback Lua" : "Zed";
    const auto births = test.administratorBirth || test.randomTarget ? 1 : 0;
    require(world.actorFacts(PersonActor{7})->status == 2 && *company->administrator == expectedAdministrator &&
                people == world.population->people.data() && company == world.companyWorld->companies.data() &&
                world.population->people.size() == before.population->people.size() + births &&
                world.npcWorld->people.size() == world.population->people.size(),
            "Plot status lost its administrator replacement, birth or stable owners");
    SessionRandom expected(before.randomSeed);
    expected.draw(7, 7);
    if (test.randomTarget) expected.draw(1, 1);
    expected.draw(1, 1);
    if (test.randomTarget) {
        const auto &born = world.population->people.back();
        require(born.name == "Fallback Lua" && born.agent && world.actorFacts(PersonActor{born.id})->status == 2,
                "Second selection did not create and update an Agent after the eligible pool emptied");
        expected.draw(7, 7);
    }
    expected.draw(8, 8);
    const auto scene = std::ranges::find(world.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
    require(world.randomSeed == expected.state() && scene != world.worldSchedule->events.end() &&
                scene->plot == PlotScene{8, 2} && scene->date == before.date + 60 &&
                world.news == before.news && world.messages == before.messages,
            "Plot status drew out of order, lost its successor, or sent unrelated notifications");
    game.save(storage, content);
    auto restored = prepareSession(storage, content, initial.profile, {}, {}, nullptr, resources);
    require(restored.state()->sameWorld(world), "Plot status, successor or administrator changed on reopen");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data);
    const auto load = [&](const std::string &name) {
        std::vector<fs::path> packs{base};
        if (name != "default") packs.emplace_back(root/name);
        return ContentSet::load(packs, &icu);
    };
    const CompanyWorldSource unavailable{
        []() -> Image { throw std::runtime_error("Unexpected legal mask access"); },
        [](std::string_view) -> std::vector<std::uint8_t> { throw std::runtime_error("Unexpected legal resource access"); }};
    const CompanyWorldSource factorySource{
        [] { return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}; }, unavailable.read};
    const auto content = load("default");
    if (restart) {
        const auto changed = load("module-error");
        for (const auto name : {"arrest", "shot", "fallback"}) {
            const auto home = root/name;
            OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Cannot restore legal checkpoint");
            const auto stored = SessionStorage(home).load(profile, changed);
            require(stored && stored->state.news && !stored->state.news->empty(), "Legal restart lost its captured news");
            require(prepareLegalNews(changed, stored->state, false).sameWorld(stored->state),
                    "Known news activated a changed/erroring preparation rule");
            require(decodeSessionRecord(stored->record, profile, content).sameWorld(stored->state),
                    "Changed-provider restart reinterpreted captured legal facts");
        }
        return;
    }
    stage = "preparation fixture";
    auto initial = fixture(content, Json::object()); initial.news.reset();
    require(!prepareLegalNews(content, initial, false).news, "Old unknown news history was fabricated");
    auto born = prepareLegalNews(content, initial, true);
    require(born.news && born.news->empty() && born.randomSeed == initial.randomSeed, "New news initialization changed RNG or omitted empty capture");
    const auto bad = load("module-error");
    require(prepareLegalNews(bad, born, true).sameWorld(born), "Known empty news activated a provider");
    const auto prepared = load("prepare-old");
    require(prepareLegalNews(prepared, initial, false).news.has_value(), "Selected missing-history preparation was ignored");
    for (const auto name : {"prepare-double", "prepare-error", "prepare-instructions"}) {
        bool failed = false;
        try { (void)prepareLegalNews(load(name), initial, true); }
        catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos,
                    "Preparation exposed private script text");
            if (std::string_view(name) == "prepare-instructions") require(error.reason == ScriptFailure::Instructions,
                    "Preparation lost its instruction limit category");
            failed = true;
        }
        require(failed && !initial.news && initial.randomSeed == 12345, "Failed preparation published captured news or RNG");
    }
    Json cases; std::ifstream(root/"cases.json") >> cases;
    Json output = Json::array();
    for (const auto &test : cases) {
        stage = "case " + std::to_string(output.size());
        const auto selected = load(test.value("provider", "default"));
        auto state = fixture(selected, test); const auto before = state;
        const auto name = test.value("missing_actor", false) ? "Missing actor" : std::string(state.actorFacts(actor(test.value("actor", "agent")))->name);
        const auto capturedName = test.value("raw_player", false) ? state.profile.registration.name : name;
        PersonLegalEventData payload{capturedName, {std::string(personLegalTarget), "org.hackerelite.base:session.mail.welcome.from", {}}};
        if (test.value("newline", false)) payload.reason.key = "org.example.legal:reason";
        if (test.contains("address") && !test["address"].is_null()) payload.address = test["address"].get<std::string>();
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        const auto provider = test.value("provider", "default");
        const auto &source = provider == "factory" || provider == "factory-limit" || provider == "birth-late-error" ? factorySource : unavailable;
        try {
            auto after = preparePersonLegal(selected, state, source, event(test.value("event", "arrest")), payload, token);
            require(state.sameWorld(before), "Successful legal preparation mutated its input");
            auto again = preparePersonLegal(selected, state, source, event(test.value("event", "arrest")), payload, token);
            require(after.sameWorld(again), "Legal query retained VM state between calls");
            output.push_back(observe(selected, before, after, test));
            if (test.contains("save")) {
                const auto home = root/test["save"].get<std::string>(); fs::create_directory(home);
                auto checkpoint = after.profile; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
                OnboardingProfiles profiles(home);
                require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Cannot create legal checkpoint");
                after.generation = 0; SessionStorage(home).save(after, selected);
            }
        } catch (const ScriptError &error) {
            require(state.sameWorld(before), "Script failure published an earlier legal effect");
            require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos, "Private legal error escaped");
            output.push_back({{"error", true}, {"failure", int(error.reason)}});
        } catch (const std::exception &error) {
            require(state.sameWorld(before), "Legal failure changed its input");
            require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos, "Private legal error escaped");
            output.push_back({{"error", true}});
        }
    }
    Resources sceneResources;
    sceneResources.load(root / "scene-resources", ResourceVariant::MacOS);
    for (const std::string name : {"plot-status", "plot-status-error", "plot-status-fallback",
                                  "plot-random-status", "plot-random-status-error"}) {
        stage = name;
        plotStatus(load(name), root / (name + "-session"), sceneResources.reader(),
                   {.failing = name.ends_with("-error"), .administratorBirth = name == "plot-status-fallback",
                    .randomTarget = name.starts_with("plot-random-")});
    }
    std::cout << output.dump() << '\n';
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { require(argc == 4 || argc == 5, "Expected DATA BASE ROOT [RESTART]");
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), argc == 5); return 0;
    } catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
