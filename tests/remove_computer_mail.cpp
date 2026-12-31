// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "npc_trace_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "content/sha256.h"
#include "debug/log.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
std::string scenario;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
template<class F> void rejects(F operation) {
    try { operation(); }
    catch (const std::exception &e) {
        require(std::string_view(e.what()).find("remove-computer-private") == std::string_view::npos,
                "Destruction exposed private text");
        return;
    }
    throw std::runtime_error("Expected destruction rejection");
}
auto snapshot(const fs::path &home) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &entry : fs::recursive_directory_iterator(home))
        if (entry.is_regular_file())
            result.emplace(entry.path().lexically_relative(home), std::pair{
                Detail::readFile(entry.path(),maxSessionRecordBytes),entry.last_write_time()});
    return result;
}
void write(const fs::path &path, std::span<const std::uint8_t> bytes) {
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    require(bool(out),"Cannot retain destruction comparison");
}
void news(SessionState &state, const Json &types, const Json &test, std::string_view subject) {
    state.news.reset();
    if (types.is_null()) return;
    state.news.emplace();
    for (const auto &kind : types) {
        const auto date = state.date + (test.value("future_news",false) ? 1000u : 0u);
        if (kind.is_array()) {
            const auto primary = kind.at(1).get<std::string>();
            state.news->push_back({date, kind.at(0).get<std::int32_t>(), primary == "$person" ? std::string(subject) : primary,
                kind.at(2).get<std::string>(), std::string("Fixture news"), {}});
        } else {
            state.news->push_back({date, kind.get<std::int32_t>(),
                test.value("wrong_address",false) ? Test::companyPublic : std::string(subject),
                "", std::string("Fixture destruction"), {}});
        }
    }
}
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession game;
    SessionMission mission;
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    Fixture(const ContentSet &selected, const fs::path &folder, Resources::Reader reader, const Json &test)
        : content(selected),home(folder),profile{{"Agent","remove-computer-private-password"},{3,true},
          OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)} {
        fs::create_directories(home);
        OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create destruction profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addNpcTraceWorld(state,9);
        for(auto &person:state.npcWorld->people)person.missions.clear();
        Test::useCompanyMission(state);
        mission=state.missions.front();
        mission.type=8;mission.difficulty=7;mission.payment=test.value("amount",101);
        mission.paymentStatus=test.value("status",0);
        mission.data=Test::companyInternal;
        mission.target=Test::companyPublic;
        mission.displayFile="Unrelated display value";
        if (test.value("modem", false)) {
            Test::addNpcTraceModem(state);
            mission.data = Test::npcTraceModem;
        }
        if (test.value("remove_user", false)) {
            mission.type = 10;
            mission.data = state.population->people.front().name;
            state.population->people.front().ratings.uplink = 0;
            mission.target.clear();
            mission.displayFile.clear();
            mission.links.clear();
        }
        if (test.contains("frame_user")) {
            mission.type = 5;
            mission.data = state.population->people.front().name;
            mission.displayFile.clear();
            mission.codes.clear();
            mission.links = {Test::companyInternal};
            const auto crime = test.at("frame_user").get<std::string>();
            if (crime == "HACKING") {
                mission.frameUserCrime = FrameUserCrime::Hacking;
                mission.target.clear();
            } else {
                require(crime == "FINANCIAL" || crime == "DESTROYALL", "Unknown framing fixture crime");
                mission.frameUserCrime = crime == "FINANCIAL" ? FrameUserCrime::Financial : FrameUserCrime::Destruction;
                mission.target = Test::companyInternal;
            }
        }
        mission.description={std::string(mailRuleTarget),"hacker-elite:mail.authored",{{"value",std::string("Destruction fixture")}}};
        state.missions={mission};state.missionBoard->offers.clear();
        if(test.value("second",false)) {
            auto middle=mission;middle.id=state.missionBoard->nextMissionId++;
            middle.description.arguments["value"]=std::string("Unclaimed middle fixture");
            state.missions.push_back(std::move(middle));
            auto second=mission;second.id=state.missionBoard->nextMissionId++;
            second.data=Test::companyPublic;
            second.description.arguments["value"]=std::string("Second destruction fixture");
            state.missions.push_back(std::move(second));
        }
        state.progress=SessionProgress{17,test.value("initial",Json(0)).is_null()?0:test.value("initial",Json(0)).get<std::int32_t>(),-5};
        if(test.contains("initial") && test.at("initial").is_null())state.progress.reset();
        state.mail->uplinkScore=100;state.uplinkRating=7;state.creditRating=7;
        state.mail->neuromancerScore=0;state.neuromancerRating=5;
        state.worldSchedule=WorldSchedule{};state.worldSchedule->missionDueEnabled=false;
        state.loanInterestNext=state.date+100000;
        for(const auto kind:{WorldEventKind::LoanInterest,WorldEventKind::MissionGeneration,WorldEventKind::SecurityReset,
                            WorldEventKind::OfferExpiry,WorldEventKind::NpcMissionDispatch})
            state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
        news(state,test.at("news"),test,mission.data);
        if(test.value("offline",false))
            std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address)->running=false;
        if (test.contains("infected_recovery")) {
            const bool infected = test.at("infected_recovery").get<bool>();
            for (auto &computer : state.companyWorld->computers) computer.logs.emplace();
            auto &target = *std::ranges::find(state.companyWorld->computers, mission.data, &SessionComputer::address);
            target.running = false;
            target.revelationVersion = infected ? 2.0f : 0.0f;
            target.revelationDate = state.date - 60;
            state.setCampaignProgramVersion("revelation", 2.0f);
            state.plotInfections.emplace();
            if (infected) state.plotInfections->push_back(target.address);
            auto &bank = *std::ranges::find(state.hosts, target.address, &SessionHost::address)->files;
            bank.format();
            auto &schedule = *state.worldSchedule;
            std::erase_if(schedule.events, [](const WorldEvent &event) { return isStatelessPackEvent(event, "hacker-elite", "security-reset"); });
            schedule.insertPack(state.date - 1, Test::basePackEvent("security-reset"));
        }
        state.generation=0;
        SessionStorage(home).save(state,content);
        auto opening=prepareSession(SessionStorage(home),content,profile,{},cancellation,nullptr,reader);
        game.publish(opening,content);game.state()->bootComplete=true;
        if (test.value("scheduled_arrest", false)) {
            auto &world = *game.state();
            const auto due = world.date;
            world.worldSchedule->insertLegal(arrestEventName, due, {mission.data,
                {std::string(mailRuleTarget), "hacker-elite:mail.authored", {{"value", std::string("Fixture arrest")}}},
                Test::companyInternal});
            world.date = due + 1;
            world.worldNextUpdate = due - 1;
            auto arrest = game.prepareWorldUpdate();
            game.commitSecurity(arrest);
            require(world.news && world.news->front().type == 2 && world.news->front().data1 == mission.data,
                    "Scheduled arrest did not produce the captured person's news");
        }
    }
    auto record() const {return encodeSessionRecord(*game.state(),content);}
    void send(const Json &test) {
        const auto description=formatSessionText(content,"en",mission.description);
        SessionDraft draft{mission.contact,"Ignored",test.value("unmatched",false)?"Unrelated description":description,
            {},{{mission.id,description}}};
        if(test.value("second",false)) {
            const auto &second=game.state()->missions.back();
            const auto claim=formatSessionText(content,"en",second.description);
            draft.claims.push_back({second.id,claim});draft.body+='\n'+claim;
        }
        auto queued=game.prepareMailSend(std::move(draft),"en");
        require(queued.outcome()==MailAdmission::Queued,"Destruction claim was not deferred");
        game.commitMailSend(queued);
        if(test.contains("delivery_news"))news(*game.state(),test.at("delivery_news"),test,mission.data);
        game.state()->worldNextUpdate=game.state()->date-1;
    }
};
void checkResult(const Json &test,const Json &texts,const SessionState &before,const SessionState &after,const ContentSet &content) {
    const bool complete=test.value("complete",false);
    const bool removeUser = test.value("remove_user", false);
    const bool frameUser = test.contains("frame_user");
    const bool wrongCrime = test.value("wrong_crime", false);
    require(after.missions.size()==(complete?0u:1u) && after.mail->pending.empty(),"Destruction lost assignment or queue ownership");
    require(after.account.balance==before.account.balance+test.value("payment",0),"Destruction payment differs");
    const auto score = complete ? 107 : wrongCrime ? 86 : 100;
    const auto moral = complete ? (frameUser ? -20 : removeUser ? -60 : 30) : 0;
    require(after.mail->uplinkScore == score && after.mail->neuromancerScore == moral, "Mission lost native ratings");
    if(test.contains("counter") && test.at("counter").is_null())require(!after.progress,"Destruction invented unknown progress");
    else require(after.progress && after.progress->systemsDestroyed==test.value("counter",0) &&
                 after.progress->livesRuined==17+((removeUser||frameUser)&&complete?1:0) && after.progress->legacySpecialMask()==-5,"Mission counter differs");
    if (test.contains("infected_recovery")) {
        const bool infected = test.at("infected_recovery").get<bool>();
        auto expectedComputers = before.companyWorld;
        auto &target = *std::ranges::find(expectedComputers->computers, Test::companyInternal, &SessionComputer::address);
        target.running = true;
        target.revelationVersion = 0.0f;
        auto expectedBank = *before.findHost(Test::companyInternal)->files;
        expectedBank.acknowledgeDeletion();
        require(after.companyWorld == expectedComputers && after.findHost(Test::companyInternal)->files == expectedBank &&
                    after.plotInfections == std::vector<std::string>{} && after.financial == before.financial,
                "Offline recovery lost the restart, deletion acknowledgement or infection cleanup");
        SessionRandom expectedRandom(before.randomSeed);
        if (infected) {
            require(after.news == before.news, "Infected recovery published a destruction report");
        } else {
            require(after.news->size() == before.news->size() + 1 &&
                        after.news->front().date == before.date && after.news->front().type == 6 &&
                        after.news->front().data1 == Test::companyInternal &&
                        std::ranges::equal(std::span(*after.news).subspan(1), *before.news),
                    "Clean recovery did not publish the full destruction report");
            for (unsigned draw = 0; draw < 5; ++draw) (void)expectedRandom.draw(0, 2);
        }
        require(after.randomSeed == expectedRandom.state(), "Recovery consumed the wrong destruction report draws");
        require(Test::firstScheduledDeadline(*after.worldSchedule, WorldEventKind::SecurityReset) == before.date - 1 + 8 * 3600,
                "Recovery lost the recurring security deadline");
    } else {
        require(after.news==before.news && after.companyWorld==before.companyWorld && after.financial==before.financial &&
                after.randomSeed==before.randomSeed,"Claim changed source evidence, computer state, NPC money or RNG");
    }
    require(after.findHost(Test::companyInternal)->display==unsigned(removeUser||!complete),"Mission link visibility differs");
    if(test.value("retry",false)) {
        require(after.messages.size()==before.messages.size()+1 && after.missions==before.missions &&
            formatSessionText(content,"en",after.messages.back().body)==texts.at(frameUser?"frame_retry":removeUser?"user_retry":"retry").get<std::string>(),"No-news retry differs");
    }
    if (wrongCrime) {
        const auto &reply = after.messages.back();
        require(after.missions == before.missions && after.account == before.account && after.progress == before.progress &&
            after.uplinkRating == 6 && after.creditRating == 7 && reply.sender == "Fixture Company" &&
            reply.subject.key == "hacker-elite:mail.failed.subject" && reply.body.key == "hacker-elite:mail.failed.frame-user",
            "Wrong-crime penalty lost native assignment retention, score, sender or reply");
    }
    if(test.value("partial",false)) {
        const auto &notice=after.messages.at(before.messages.size());
        require(after.messages.size()==before.messages.size()+2 &&
            formatSessionText(content,"en",notice.subject)=="Problems with mission completion" &&
            formatSessionText(content,"en",notice.body)==texts.at("partial").get<std::string>(),"Partial notice lost its text or order");
    }
    if(test.value("unmatched",false))require(after.messages==before.messages,"Unmatched claim produced mail");
}
void retryAfterRecovery(GameSession &game, const ContentSet &content, const Json &test, const Json &texts) {
    auto &world = *game.state();
    require(world.missions.size() == 1, "The first claim consumed the assignment before the security sweep");
    const auto &mission = world.missions.front();
    const auto description = formatSessionText(content, "en", mission.description);
    auto queued = game.prepareMailSend({mission.contact, "Destruction report", description, {},
                                       {{mission.id, description}}}, "en");
    require(queued.outcome() == MailAdmission::Queued, "The recovery retry did not queue");
    game.commitMailSend(queued);
    world.date = world.worldNextUpdate + 1;
    const auto before = world;

    const bool infected = test.at("infected_recovery").get<bool>();
    Json outcome{{"complete", !infected}, {"payment", infected ? 0 : 101},
                 {"counter", infected ? 0 : 1}, {"retry", infected}};
    auto retry = game.prepareWorldUpdate();
    checkResult(outcome, texts, before, retry.state(), content);
    game.commitSecurity(retry);
}
void order(const ContentSet &content,const Fixture &f,bool partial) {
    MailRule rule(content);MailInput input;
    input.agent="Agent";input.date=f.game.state()->date;input.balance=1000;input.ratings={100,0,7,5,7};
    const auto description=formatSessionText(content,"en",f.mission.description);
    input.submission={"PLAYER",f.mission.contact,{f.mission.contact,"",description,{},{{f.mission.id,description}}}};
    MailMission facts;facts.mission=f.mission;facts.targetKnown=true;facts.employerName="Fixture Company";
    input.missions.push_back(std::move(facts));input.news=std::vector<MissionNews>{{partial?5:6,Test::companyInternal}};
    std::vector<std::string> operations;
    input.recordDestruction=[&](const MailEvaluation &effects,const SessionMission &) {
        require(!partial && effects.responses.empty() && effects.balance==1000 && effects.ratings==input.ratings,"Destruction counter ran after rewards");
        operations.push_back("counter");
    };
    input.changeBalance=[&](std::int32_t current,std::int32_t amount,const SessionText &) {
        require(operations==(partial?std::vector<std::string>{}:std::vector<std::string>{"counter"}),"Payment preceded destruction recording");
        operations.push_back("payment");return current+amount;
    };
    input.completion=[&](const MailEvaluation &effects,const SessionMission &, MailCompletionEffect effect) {
        require(effect == MailCompletionEffect::Settlement, "Remove-computer claim requested an ALL-file investigation");
        require(effects.ratings.uplinkScore==107 && effects.ratings.neuromancerScore==30 &&
                effects.responses.size()==(partial?2u:1u),"Completion preceded notices/ratings");
        operations.push_back("complete");return effects.balance;
    };
    const auto result=rule.process(MailEvent::Recipient,input);
    require(result && result->completed==std::vector{f.mission.id} &&
        operations==(partial?std::vector<std::string>{"payment","complete"}:std::vector<std::string>{"counter","payment","complete"}),"Native destruction operation order differs");
}
} // namespace
int main(int argc,char **argv) {
    try {
        if(argc!=5)return 2;
        const IcuData data{fs::path(argv[1])};const fs::path base=argv[2],root=argv[3];
        const std::string mode=argv[4];const bool logging=mode=="logging";
        if(logging)Debug::configure({3,
            (std::uint64_t{1} << static_cast<unsigned>(Debug::Component::World)) |
            (std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Mission)) |
            (std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing))});
        Json vectors;std::ifstream(root/"vectors.json")>>vectors;
        Resources resources;resources.load(root/"dataset",ResourceVariant::MacOS);
        const auto selected=[&](std::string_view name) {return fs::exists(root/name/"manifest.json")?
            ContentSet::load({base,root/name},&data):ContentSet::load({base},&data);};
        if(mode=="restart") {
            for(const auto &test:vectors.at("cases"))if(test.value("restart",false)) {
                scenario=test.at("name").get<std::string>();const auto content=selected(scenario);
                const auto failing=selected(test.contains("frame_user")?"frame-query-error":test.value("remove_user",false)?"user-query-error":"query-error");
                const auto home=root/(scenario+"-restart");OnboardingProfile profile;
                require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Cannot reopen destruction checkpoint");
                const auto disk=snapshot(home);
                auto inspect=prepareSession(SessionStorage(home),failing,profile,{}, {},nullptr,resources.reader());
                require(snapshot(home)==disk,"Failing-provider inspection executed or wrote storage");
                auto opening=prepareSession(SessionStorage(home),content,profile,{}, {},nullptr,resources.reader());
                GameSession game;game.publish(opening,content);auto pending=game.prepareWorldUpdate();game.commitSecurity(pending);
                require(encodeSessionRecord(*game.state(),content)==Detail::readFile(root/(scenario+"-expected.bin"),maxSessionRecordBytes),"Saved destruction continuation changed the world");
                if (test.contains("infected_recovery")) {
                    retryAfterRecovery(game, content, test, vectors);
                    require(encodeSessionRecord(*game.state(), content) ==
                                Detail::readFile(root / (scenario + "-retry.bin"), maxSessionRecordBytes),
                            "The recovery retry changed across a fresh-process restart");
                }
                require(snapshot(home)==disk,"Saved destruction continuation wrote storage");
                if (scenario == "full") {
                    const auto script = Detail::readFile(root / "mission_progress.lua", 65536);
                    std::optional<SessionProgress> progress;
                    bool unchanged = false;
                    using enum ScriptKind;
                    ScriptProgram check(std::string(script.begin(), script.end()), "mission_progress.lua", {
                        {"replay", {String}, Boolean, [&](auto args) {
                            const auto rules = selected(std::get<std::string>(args[0]));
                            auto checkpoint = prepareSession(SessionStorage(home), rules, profile, {}, {},
                                                             nullptr, resources.reader());
                            GameSession replay;
                            replay.publish(checkpoint, rules);
                            const auto before = encodeSessionRecord(*replay.state(), rules);
                            progress.reset();
                            unchanged = false;
                            try {
                                auto update = replay.prepareWorldUpdate();
                                replay.commitSecurity(update);
                            } catch (const std::exception &) {
                                unchanged = before == encodeSessionRecord(*replay.state(), rules);
                                return false;
                            }
                            const auto record = encodeSessionRecord(*replay.state(), rules);
                            progress = decodeSessionRecord(record, profile, rules).progress;
                            return true;
                        }},
                        {"systems", {}, Integer, [&](auto) { return std::int64_t(progress.value().systemsDestroyed); }},
                        {"lives", {}, Integer, [&](auto) { return std::int64_t(progress.value().livesRuined); }},
                        {"unchanged", {}, Boolean, [&](auto) { return unchanged; }},
                        {"save_unchanged", {}, Boolean, [&](auto) { return snapshot(home) == disk; }},
                    });
                    check.invoke("run");
                }
            }
            return 0;
        }
        for(const auto &test:vectors.at("cases")) {
            scenario=test.at("name").get<std::string>();const auto content=selected(scenario);
            Fixture f(content,root/(scenario+"-"+mode),resources.reader(),test);
            if(test.value("abandon",false)) {
                const auto before=*f.game.state();auto pending=f.game.prepareMissionAbandonment(f.mission.id);f.game.commitMailSend(pending);
                require(f.game.state()->missions.empty() && f.game.state()->progress==before.progress &&
                    f.game.state()->account==before.account && f.game.state()->news==before.news,"Abandonment ran destruction success effects");
                continue;
            }
            if(scenario=="full" || scenario=="partial")order(content,f,scenario=="partial");
            f.send(test);
            if(test.value("restart",false)) {
                f.game.save(SessionStorage(f.home),content);
                if(!logging) {
                    fs::create_directory(root/(scenario+"-restart"));
                    for(const auto &entry:fs::directory_iterator(f.home))if(entry.is_regular_file())
                        fs::copy_file(entry.path(),root/(scenario+"-restart")/entry.path().filename());
                }
            }
            const auto before=*f.game.state();const auto original=f.record();const auto disk=snapshot(f.home);
            if(test.value("cancel_before",false)) {
                f.cancellation->store(true);rejects([&]{(void)f.game.prepareWorldUpdate();});
                require(f.record()==original && snapshot(f.home)==disk,"Cancelled claim published effects");continue;
            }
            if(test.value("error",false)) {
                rejects([&]{(void)f.game.prepareWorldUpdate();});
                require(f.record()==original && snapshot(f.home)==disk,"Failed claim published partial effects");continue;
            }
            auto pending=f.game.prepareWorldUpdate();
            require(f.record()==original && snapshot(f.home)==disk,"Preparation changed accepted world/storage");
            checkResult(test,vectors,before,pending.state(),content);
            if(test.value("cancel_prepared",false)) {
                f.cancellation->store(true);rejects([&]{f.game.commitSecurity(pending);});
                require(f.record()==original && snapshot(f.home)==disk,"Cancelled publication changed the world");continue;
            }
            if(scenario=="stale") {
                ++f.game.state()->creditRating;const auto changed=f.record();rejects([&]{f.game.commitSecurity(pending);});
                require(f.record()==changed,"Stale claim changed accepted world");--f.game.state()->creditRating;
                pending=f.game.prepareWorldUpdate();
            }
            require(pending.completedMissions()==std::uint32_t(test.value("complete",false)),"Completion count differs");
            const auto expected=encodeSessionRecord(pending.state(),content);f.game.commitSecurity(pending);
            require(f.record()==expected,"Publication discarded prepared world fields");
            rejects([&]{f.game.commitSecurity(pending);});require(snapshot(f.home)==disk,"Publication wrote storage implicitly");
            if(!logging && test.value("restart",false))write(root/(scenario+"-expected.bin"),f.record());
            if (test.contains("infected_recovery")) {
                retryAfterRecovery(f.game, content, test, vectors);
                if (!logging) write(root / (scenario + "-retry.bin"), f.record());
            }
            if(scenario=="full") {
                const auto account=f.game.state()->account;
                const auto progress=f.game.state()->progress;
                f.send(test);auto duplicate=f.game.prepareWorldUpdate();f.game.commitSecurity(duplicate);
                require(f.game.state()->account==account && f.game.state()->progress==progress,"Duplicate claim repeated payment/counter");
            }
            const auto bytes=f.record();std::cout<<scenario<<' '<<ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()),bytes.size()})<<'\n';
        }
        return 0;
    } catch(const std::exception &e) {std::cerr<<scenario<<": "<<e.what()<<'\n';return 1;}
}
