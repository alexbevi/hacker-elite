// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "administrator_world_fixture.h"
#include "game/session_record.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F call) {
    bool rejected = false;
    try { call(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos,
                "Private provider error escaped");
        rejected = true;
    }
    require(rejected, "Expected checked legal publication rejection");
}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent", "scheduled-legal-private-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
}
void open(GameSession &game, const ContentSet &content, const fs::path &home, Resources::Reader read,
          bool fallback = false, ScriptCancellation cancellation = {}) {
    fs::create_directory(home);
    auto p = profile(content); auto checkpoint = p; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(), "Checkpoint failed");
    auto seed = createSession(content,p,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addAdministratorWorld(seed);
    for (auto &computer : seed.companyWorld->computers) if (computer.address == "criminal") computer.cypherDifficulty = 300;
    for (auto &company : seed.companyWorld->companies) company.administrator = "";
    for (auto &person : seed.population->people) person.targetable = !fallback && person.name == "Zed";
    seed.actorWorld->mailboxes[0].status = 0;
    seed.population->people[0].ratings.uplink = 0;
    seed.news.emplace(); seed.generation = 0; seed.bootComplete = false; seed.speed = 1;
    SessionStorage storage(home); storage.save(seed,content);
    auto opening = prepareSession(storage,content,p,{},cancellation,nullptr,read);
    game.publish(opening,content,cancellation);
    auto boot = game.prepareCompletion(content); game.complete(boot,storage,content,cancellation);
    auto &state = *game.state();
    state.companyWorld->companies[0].administrator = state.population->people[0].name;
    // Administrator changes must enter through captured opening authority.
    game.save(storage,content); game.reset();
    auto restored = prepareSession(storage,content,p,{},cancellation,nullptr,read);
    game.publish(restored,content,cancellation);
    auto &live = *game.state();
    auto deadline = live.date+10000;
    for (auto &event : live.worldSchedule->events) {
        event.date = deadline++;
        if (isLoanInterestEvent(event)) live.loanInterestNext = event.date;
    }
    live.worldNextUpdate = 0;
}
PersonLegalEventData payload(const SessionState &state, std::string name = {}) {
    return {name.empty() ? state.population->people[0].name : std::move(name),
        state.messages.front().from, std::nullopt, std::nullopt};
}
void exercise(const ContentSet &rules, const fs::path &home, Resources::Reader read,
              std::string_view variant, bool fallback) {
    stage = home.filename().string();
    GameSession game; open(game,rules,home,read,fallback);
    auto &state = *game.state();
    auto warning = payload(state,"Unresolved warning"); warning.wrappedDate = state.date+10;
    state.worldSchedule->insertLegal(shootingWarningEventName,state.date-3,warning);
    state.worldSchedule->insertLegal(shootingEventName,state.date-2,payload(state));
    state.worldSchedule->insertLegal(arrestEventName,state.date-1,payload(state));
    state.worldSchedule->insertLegal(arrestWarningEventName,state.date-1,warning);
    const auto before = state;
    const auto record = encodeSessionRecord(state,rules);
    auto &world = *state.companyWorld;
    const auto hosts = state.hosts.data(); const auto computers = world.computers.data();
    const auto companies = world.companies.data(); const auto people = state.population->people.data();
    const auto npc = state.npcWorld->people.data(); const auto cohort = state.actorWorld->order.data();
    auto *files = state.findHost(Test::companyInternal)->files ? &*state.findHost(Test::companyInternal)->files : nullptr;
    const auto *records = &state.findComputer("academic")->records;
    if (variant == "late-news" || variant == "factory-limit" || variant == "birth-late-error" || variant == "no-resource" || variant == "late-description") {
        rejects([&] { (void)game.prepareWorldUpdate(); });
        require(encodeSessionRecord(state,rules) == record, "Failed due legal evaluation published partial effects");
        return;
    }
    state.worldSchedule->insertLegal(arrestEventName,state.date-1,payload(state,"Missing legal target"));
    const auto missing = state;
    rejects([&] { (void)game.prepareWorldUpdate(); });
    require(state.sameWorld(missing), "Later missing person published earlier legal effects");
    state.worldSchedule = before.worldSchedule;
    auto change = game.prepareWorldUpdate(); const auto expected = change.state();
    require(state.sameWorld(before), "Legal preparation changed the live world");
    require(expected.worldSchedule->events.size() == before.worldSchedule->events.size()-4 &&
            std::ranges::none_of(expected.worldSchedule->events, [](const auto &event) { return event.legal.has_value(); }),
            "Legal dispatch did not remove exactly its due events");
    const auto status = expected.actorFacts(PersonActor{7})->status;
    require(status == (variant == "decline" ? 0 : variant == "custom" ? -7 : 1),
            "Shooting followed by arrest did not apply unconditional ordered status");
    require(expected.news && expected.news->size() == (variant == "decline" ? 0 : 1), "Legal news count differs");
    if (variant != "decline") require(expected.news->front().date == state.date, "News used the queued date instead of processing date");
    if (fallback && variant != "decline") {
        require(expected.population->people.size() > before.population->people.size() &&
            expected.companyWorld->companies[0].administrator != before.companyWorld->companies[0].administrator,
            "Legal administrator replacement omitted its selected birth");
        if (variant == "default") require(expected.hosts.size() == before.hosts.size()+2 &&
            expected.companyWorld->computers.size() == before.companyWorld->computers.size()+2 &&
            expected.financial->people.size() == before.financial->people.size()+1,
            "Default fallback omitted devices, records or finance");
    }
    state.news->push_back({state.date,1,"","",std::string("stale"),{}});
    rejects([&] { game.commitSecurity(change); }); state.news->pop_back();
    game.commitSecurity(change);
    require(state.sameWorld(expected), "Accepted legal candidate was incompletely published");
    require(state.hosts.data() == hosts && world.computers.data() == computers && world.companies.data() == companies &&
        state.population->people.data() == people && state.npcWorld->people.data() == npc && state.actorWorld->order.data() == cohort &&
        &state.findComputer("academic")->records == records &&
        (!files || &*state.findHost(Test::companyInternal)->files == files), "Legal publication invalidated a borrowed owner");
    state.validate(rules); rejects([&] { game.commitSecurity(change); });
    // Reuse the updated authentication/description authority on the next tick.
    state.worldNextUpdate = 0; auto next = game.prepareWorldUpdate(); game.commitSecurity(next);
    SessionStorage storage(home); game.save(storage,rules);
    require(storage.load(profile(rules),rules)->state.sameWorld(state), "Saved legal publication differs");
    const auto saved = state;
    game.reset(); auto opening = prepareSession(storage,rules,profile(rules),{}, {},nullptr,read); game.publish(opening,rules);
    require(game.state()->sameWorld(saved), "Legal restoration changed captured history");
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, bool restart) {
    IcuData icu(data);
    const auto load = [&](std::string_view key) {
        std::vector<fs::path> selected{base}; if (key != "default" && key != "no-resource") selected.emplace_back(root/key);
        return ContentSet::load(selected,&icu);
    };
    auto read = [&] { Resources resources; resources.load(root,ResourceVariant::MacOS); return resources.reader(); }();
    if (restart) {
        const auto rules = load("module-error");
        for (const auto name : {"default", "factory", "custom"}) {
            const auto saved = SessionStorage(root/(std::string("live-")+name)).load(profile(rules),rules);
            require(saved && saved->state.news && saved->state.news->size() == 1, "Fresh process lost saved legal news");
            GameSession game; auto opening = prepareSession(SessionStorage(root/(std::string("live-")+name)),rules,
                profile(rules),{}, {},nullptr,read); game.publish(opening,rules);
            require(game.state()->sameWorld(saved->state), "Changed legal provider reinterpreted captured history on restore");
        }
        stage = "saved pending legal events";
        SessionStorage storage(root / "pending");
        const auto late = load("late-warning");
        const auto archived = storage.load(profile(late), late);
        require(archived && archived->state.worldSchedule, "Pending legal checkpoint is absent");
        GameSession game;
        auto failedOpening = prepareSession(storage, late, profile(late), {}, {}, nullptr, read);
        const auto &expectedQueue = *archived->state.worldSchedule;
        require(std::ranges::count_if(expectedQueue.events, isPersonLegalEvent) == 6,
                "Inspection lost a captured legal event");
        require(failedOpening.state()->worldSchedule == expectedQueue,
                "Restore reordered queued legal events or changed their deadlines");
        game.publish(failedOpening, late);
        const auto untouched = *game.state();
        bool warningRejected = false;
        try {
            (void)game.prepareWorldUpdate();
        } catch (const ScriptError &error) {
            warningRejected = error.reason == ScriptFailure::Instructions;
        }
        require(warningRejected, "Due arrest warning did not reach the selected rule's instruction limit");
        const auto rejected = storage.load(profile(late), late);
        require(game.state()->sameWorld(untouched) && rejected && rejected->record == archived->record,
                "Late warning failure published status, news or queue changes");
        bool worldUnchanged = false, saveUnchanged = false;
        struct LegalResult {
            std::int64_t status;
            std::int64_t playerStatus;
            std::int64_t newsCount;
            std::string newsSubject;
            std::string administrator;
            std::int64_t births;
            bool retainedQueue;
            std::int64_t newsType = -1;
            std::string newsProducer{}, newsHeadline{};
        };
        std::optional<LegalResult> result;
        const auto source = Detail::readFile(root / "scheduled_legal.lua", maxScriptSourceBytes);
        using enum ScriptKind;
        ScriptProgram dispatch(std::string(source.begin(), source.end()), "scheduled_legal.lua", {
            {"prepare", {String, Boolean}, Boolean, [&](auto args) -> ScriptValue {
                const auto &name = std::get<std::string>(args[0]);
                stage = name;
                const auto replacement = load(name);
                auto selected = prepareSession(storage, replacement, profile(replacement), {}, {}, nullptr, read);
                GameSession replay;
                replay.publish(selected, replacement);
                auto &state = *replay.state();
                if (std::get<bool>(args[1])) {
                    auto &events = state.worldSchedule->events;
                    const auto warning = std::ranges::find_if(events, isArrestWarningEvent);
                    require(warning != events.end(), "Missing saved warning to rename");
                    warning->pack.owner = "org.example.flow";
                    warning->pack.name = "copied-legal";
                    warning->legal.reset();
                }
                const auto original = state;
                result.reset();
                std::optional<SessionSecurityChange> candidate;
                try {
                    candidate.emplace(replay.prepareWorldUpdate());
                } catch (const std::exception &error) {
                    require(std::string_view(error.what()).find("legal-private-marker") == std::string_view::npos,
                            "Private provider error escaped");
                }
                if (candidate) {
                    const auto &after = candidate->state();
                    const auto actor = after.actorFacts(PersonActor{7});
                    const auto player = after.actorFacts(PlayerActor{});
                    require(actor && actor->status && player && player->status && after.news && after.worldSchedule,
                            "Prepared legal candidate lost actor, news or schedule facts");
                    auto retained = expectedQueue.events;
                    std::erase_if(retained, [&](const auto &event) { return event.date < original.date; });
                    result.emplace(*actor->status, *player->status, after.news->size(),
                                   after.news->empty() ? std::string{} : after.news->front().data1,
                                   after.companyWorld->companies.front().administrator.value(),
                                   std::int64_t(after.population->people.size() - original.population->people.size()),
                                   after.worldSchedule->events == retained);
                    if (!after.news->empty()) {
                        const auto &news = after.news->front();
                        result->newsType = news.type;
                        if (const auto *headline = std::get_if<SessionText>(&news.headline)) {
                            result->newsProducer = headline->behavior;
                            result->newsHeadline = formatSessionText(replacement, "en", *headline);
                        }
                    }
                }
                const auto saved = storage.load(profile(replacement), replacement);
                worldUnchanged = state.sameWorld(original);
                saveUnchanged = saved && saved->record == archived->record;
                return result.has_value();
            }},
            {"status", {}, Integer, [&](auto) { return result.value().status; }},
            {"player_status", {}, Integer, [&](auto) { return result.value().playerStatus; }},
            {"news_count", {}, Integer, [&](auto) { return result.value().newsCount; }},
            {"news_subject", {}, String, [&](auto) { return result.value().newsSubject; }},
            {"news_type", {}, Integer, [&](auto) { return result.value().newsType; }},
            {"news_producer", {}, String, [&](auto) { return result.value().newsProducer; }},
            {"news_headline", {}, String, [&](auto) { return result.value().newsHeadline; }},
            {"administrator", {}, String, [&](auto) { return result.value().administrator; }},
            {"births", {}, Integer, [&](auto) { return result.value().births; }},
            {"retained_queue", {}, Boolean, [&](auto) { return result.value().retainedQueue; }},
            {"world_unchanged", {}, Boolean, [&](auto) { return worldUnchanged; }},
            {"save_unchanged", {}, Boolean, [&](auto) { return saveUnchanged; }},
        });
        dispatch.invoke("run");
        stage = "saved pending legal events";
        game.reset();
        const auto changed = load("selected-rule");
        auto opening = prepareSession(storage, changed, profile(changed), {}, {}, nullptr, read);
        game.publish(opening, changed);
        auto change = game.prepareWorldUpdate(); const auto expected = change.state();
        for (const auto name : {"compat-apply", "compat-named"}) {
            stage = name;
            const auto replacement = load(name);
            auto restored = prepareSession(storage, replacement, profile(replacement), {}, {}, nullptr, read);
            GameSession replay;
            replay.publish(restored, replacement);
            auto candidate = replay.prepareWorldUpdate();
            replay.commitSecurity(candidate);
            require(replay.state()->sameWorld(expected), "Legacy legal selection diverged from the named rule");
            const auto saved = storage.load(profile(replacement), replacement);
            require(saved && saved->record == archived->record, "Legacy legal selection wrote the checkpoint");
        }
        game.commitSecurity(change);
        require(game.state()->sameWorld(expected), "Fresh-process legal continuation published an incomplete candidate");
        game.save(storage, changed);
        require(storage.load(profile(changed),changed)->state.sameWorld(expected), "Fresh-process legal result was not saved intact");
        return;
    }
    for (const auto name : {"default", "factory", "custom", "decline", "late-news", "factory-limit", "birth-late-error", "no-resource", "late-description"}) {
        const auto rules = load(name);
        exercise(rules,root/(std::string("live-")+name), std::string_view(name)=="no-resource" ? Resources::Reader{} : read,
            name,std::string_view(name)!="custom" && std::string_view(name)!="decline" && std::string_view(name)!="late-news");
    }
    const auto rules = load("default");
    {
        stage = "strict deadlines and warning independence";
        GameSession game; open(game,rules,root/"strict",read);
        auto &state = *game.state();
        auto warning = payload(state,"Unresolved warning"); warning.address = ""; warning.wrappedDate = state.date+100;
        state.worldSchedule->insertLegal(arrestWarningEventName,state.date-1,warning);
        state.worldSchedule->insertLegal(shootingEventName,state.date,payload(state));
        auto change = game.prepareWorldUpdate();
        require(change.state().worldSchedule->events.size() == state.worldSchedule->events.size()-1 && change.state().actorFacts(PersonActor{7})->status == 0 &&
            change.state().news == state.news && change.state().randomSeed == state.randomSeed,
            "Exact deadline executed early or independent warning resolved its copied target");
        game.commitSecurity(change); state.date++; state.worldNextUpdate = 0;
        auto shot = game.prepareWorldUpdate(); game.commitSecurity(shot);
        require(state.actorFacts(PersonActor{7})->status == 2 && state.news->empty(), "Due shooting omitted status or invented news");
    }
    for (const auto player : {false,true}) {
        stage = player ? "Player legal status" : "mailbox legal status";
        GameSession game; open(game,rules,root/(player ? "player" : "mailbox"),read);
        auto &state = *game.state();
        const auto actor = player ? SessionActorReference(PlayerActor{}) : SessionActorReference(MailboxActor{"Fixture Company"});
        state.worldSchedule->insertLegal(shootingEventName,state.date-1,
            payload(state,std::string(state.actorFacts(actor)->name)));
        auto change = game.prepareWorldUpdate(); const auto expected = change.state(); game.commitSecurity(change);
        require(state.sameWorld(expected) && state.actorFacts(actor)->status == 2 && state.news->empty(),
                "Legal publication omitted the canonical Player/mailbox status owner");
    }
    {
        stage = "publication cancellation";
        auto token = std::make_shared<std::atomic_bool>(false);
        GameSession game; open(game,rules,root/"cancelled",read,false,token);
        auto &state = *game.state(); state.worldSchedule->insertLegal(arrestEventName,state.date-1,payload(state));
        const auto before = state; auto change = game.prepareWorldUpdate(); token->store(true);
        rejects([&] { game.commitSecurity(change); }); require(state.sameWorld(before), "Cancellation published legal effects");
    }
    {
        stage = "saved pending legal events";
        GameSession game; open(game,rules,root/"pending",read,true);
        auto &state = *game.state();
        auto warning = payload(state, "Unresolved warning");
        warning.wrappedDate = state.date + 10;
        state.worldSchedule->insertLegal(shootingWarningEventName, state.date - 3, warning);
        state.worldSchedule->insertLegal(shootingEventName, state.date - 2, payload(state));
        state.worldSchedule->insertLegal(arrestEventName, state.date - 1, payload(state));
        state.worldSchedule->insertLegal(arrestWarningEventName, state.date - 1, warning);
        state.worldSchedule->insertLegal(shootingEventName, state.date, payload(state));
        state.worldSchedule->insertLegal(arrestEventName, *warning.wrappedDate, payload(state));
        const auto home = root / "pending";
        SessionStorage storage(home);
        game.save(storage, rules);
        const auto saved = storage.load(state.profile, rules);
        require(saved.has_value(), "Could not write the historical legal fixture");
        Test::writeLegacyAttachedRows(home / ("Agent.state" + std::to_string(saved->slot)), saved->record, "legal");
    }
    std::cout << "Scheduled legal order, full births, stable owners, checked rollback and saved continuation passed\n";
}
}
int main(int argc, char **argv) {
    try { require(argc == 4 || argc == 5,"Expected ROOT DATA BASE [restart]"); run(argv[1],argv[2],argv[3],argc==5); return 0; }
    catch (const std::exception &error) { std::cerr << stage << ": " << error.what() << '\n'; return 1; }
}
