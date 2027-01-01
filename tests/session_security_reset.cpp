// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "company_world_fixture.h"
#include "game/all_deletion_news.h"
#include "game/computer_destruction_news.h"
#include "game/game_date.h"
#include "game/game_session.h"
#include "game/access_codes.h"
#include "debug/log.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <fstream>
#include <iostream>
#include <source_location>
#include <span>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
void require(bool value,std::string_view why) { if(!value)throw std::runtime_error(std::string(why)); }
template<class F> void rejects(F operation,std::source_location at=std::source_location::current()) {
    try { operation(); }
    catch(const std::exception &e) {
        require(std::string_view(e.what()).find("reset-publication-private-marker")==std::string_view::npos,"Private reset diagnostic escaped");
        return;
    }
    throw std::runtime_error("Expected reset-publication rejection at line "+std::to_string(at.line()));
}
Resources::Reader reader(const fs::path &root) {
    Resources resource;resource.load(root/"dataset",ResourceVariant::MacOS);return resource.reader();
}
SessionComputer &computer(SessionState &state) {
    return *std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
}
const SessionComputer &computer(const SessionState &state) { return *state.findComputer(Test::companyInternal); }
struct Commit final:PasswordPresentationCommit { void publish() noexcept override {} };
struct Field final:PasswordTargetPresentation {
    bool active()const noexcept override{return true;}
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view>,std::optional<std::string_view>)override {
        return std::make_unique<Commit>();
    }
};
struct Window final:PasswordTaskPresentation {
    bool active()const noexcept override{return true;}
    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &)override{return std::make_unique<Commit>();}
};
struct FixtureOptions {
    bool social=false, resources=true, disabled=false, peer=false;
    std::int32_t action=1;
    bool hackedNews=false;
    bool offline=false;
    std::optional<float> revelationVersion{};
};
struct Fixture {
    const ContentSet &content;fs::path home;OnboardingProfile profile;GameSession session;
    Fixture(const ContentSet &selected,fs::path path,const fs::path &root,FixtureOptions options={})
        :content(selected),home(std::move(path)),profile{{"Agent","reset-owner-key"},{3,true},
          OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)} {
        fs::create_directory(home);OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create reset profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        const auto fixture=[&] {
            auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            Test::addCompanyWorld(state);
            computer(state).security={options.social?0:2,15,options.action,{{1,1,!options.disabled},{4,1},{8,2,!options.disabled}}};
            computer(state).running=!options.offline;computer(state).revelationVersion=options.revelationVersion;
            if(options.hackedNews)computer(state).name="International Academic Database";
            computer(state).records.append({{"Name","Data Person"},{"Extra","Preserve é\r\n"}});
            state.companyWorld->computers[0].records.append({{"Name","reader"},{"Password","public-code"},{"Security","2"}});
            require(bool(state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,8})),"Cannot install fixture password tool");
            if(options.social) {
                state.socialSecurity=SessionSocialSecurity{Test::companyInternal};
                computer(state).records.append({{"Name","readwrite"},{"Password","rw"},{"Security","2"}});
                computer(state).records.append({{"Name","readonly"},{"Password","ro"},{"Security","3"}});
            }
            if(options.peer) {
                auto peer=computer(state);peer.address="10.20.30.42";peer.name="A Peer";peer.security.type=4;
                auto host=*state.findHost(Test::companyInternal);host.address=peer.address;state.hosts.push_back(std::move(host));
                state.companyWorld->computers.push_back(std::move(peer));
            }
            state.news.emplace();
            state.loanInterestNext=state.date+1000;
            state.worldSchedule.emplace();
            state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("security-reset"));
            state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
            return state;
        };
        // Reset scenarios retain captured history without generating initial offers.
        auto captured=fixture();SessionStorage storage(home);storage.save(captured,content);
        auto opening=prepareSession(storage,content,profile,{}, {},nullptr,
                                    options.resources?reader(root):Resources::Reader{});
        session.publish(opening,content);session.state()->bootComplete=true;session.state()->randomSeed=12345;
        auto &state=*session.state();state.worldSchedule=WorldSchedule{};state.worldSchedule->missionDueEnabled=false;
        state.worldSchedule->insertPack(state.date+1000, Test::basePackEvent("mission-generation"));
        state.worldSchedule->insertPack(state.date+1000, Test::basePackEvent("security-reset"));
        state.worldSchedule->insertPack(state.date+1000, Test::basePackEvent("offer-expiry"));
        state.worldSchedule->insertPack(state.date+1000, Test::basePackEvent("loan-interest"));
        state.loanInterestNext=state.date+1000;
        state.worldSchedule=prepareWorldSchedule(content,state,false).worldSchedule;
        state.codes.push_back({Test::companyInternal,userIdAccessCode("reader","read-code")});
    }
    void connect(std::vector<std::string> route={"127.0.0.1",Test::companyInternal}) {
        auto change=session.prepareConnection(std::move(route),true,content);session.commitConnection(change);
    }
    void login(std::string_view name="reader",std::string_view code="read-code") {
        auto value=session.prepareAuthentication(name,code);require(bool(value),"Reset login failed");session.commitAuthentication(*value);
    }
    void disable(bool trace=false) {
        const std::array<std::size_t,2> indices{0,2};auto change=session.prepareSystemDisable({indices,trace});session.commitSecurity(change);
    }
    auto record()const { return encodeSessionRecord(*session.state(),content); }
    void save() {session.save(SessionStorage(home),content);}
};
std::string password(const Json &expected,std::size_t index=0) {return expected.at("passwords")[index][2].get<std::string>();}
void expectedReset(SessionState &state,const Json &expected,bool social=false) {
    auto &value=computer(state);value.records.setField(1,"Password",password(expected));
    if(social) {value.records.setField(6,"Password",password(expected,1));value.records.setField(7,"Password",password(expected,2));}
    for(auto &s:value.security.systems)s.enabled=true;
    state.randomSeed=expected.at("after").get<std::uint32_t>();
}
const WorldEvent &resetEvent(const SessionState &state) {
    const auto &events=state.worldSchedule->events;
    const auto found=std::ranges::find_if(events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
    require(found!=events.end(),"Reset event is absent");return *found;
}
void resetCalendar(SessionState &state,std::uint32_t first) {
    state.worldSchedule=WorldSchedule{};state.worldSchedule->missionDueEnabled=false;
    state.worldSchedule->insertPack(first, Test::basePackEvent("security-reset"));
    for(const auto kind:{WorldEventKind::MissionGeneration,WorldEventKind::OfferExpiry,WorldEventKind::LoanInterest})
        state.worldSchedule->insertPack(first+100*28800, Test::basePackEvent(worldEventKindName(kind)));
    state.loanInterestNext=first+100*28800;state.worldNextUpdate=state.date;
}
void quietConnection(GameSession &session,const ContentSet &content) {
    auto connection=session.prepareConnection({"127.0.0.1","234.773.0.666",Test::companyPublic,Test::companyInternal},true,content);
    session.commitConnection(connection);auto stop=session.prepareSecurity(SecurityEvent::EndTrace);session.commitSecurity(stop);
}
std::string newsText(const ContentSet &content,const SessionNewsText &value) {
    if(const auto *literal=std::get_if<std::string>(&value))return *literal;
    return formatSessionText(content,"en",std::get<SessionText>(value));
}
void queryDeletionNews(const fs::path &dataPath,const fs::path &base,const fs::path &root) {
    const IcuData data(dataPath);const auto defaults=ContentSet::load({base},&data);
    Json cases;std::ifstream(root/"queries.json")>>cases;Json results=Json::array();
    for(const auto &test:cases) {
        std::optional<ContentSet> replacement;const ContentSet *content=&defaults;
        Json result;
        try {
            if(test.contains("provider")) {
                replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()},&data));content=&*replacement;
            }
            const auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
            const auto news=prepareAllDeletionNews(*content,{100,"10.20.30.41",test.value("company",std::string("Fixture Company")),
                test.value("category",std::string("SCIENTIFIC")),test.value("recent",0)},cancellation);
            result={{"type",news.type},{"target",news.data1},{"data2",news.data2},{"date",news.date},
                {"headline",newsText(*content,news.headline)},{"details",newsText(*content,*news.details)}};
        }catch(const ScriptError &error){result={{"error",true},{"reason",int(error.reason)}};}
        catch(const std::exception &error){
            require(std::string_view(error.what()).find("reset-publication-private-marker")==std::string_view::npos,"News error leaked private text");
            result={{"error",true},{"reason",-1}};
        }
        results.push_back(std::move(result));
    }
    std::cout<<results.dump()<<'\n';
}
void queryRecoveryNews(const fs::path &dataPath,const fs::path &base,const fs::path &root) {
    const IcuData data(dataPath);const auto defaults=ContentSet::load({base},&data);
    Json cases;std::ifstream(root/"recovery-queries.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        std::optional<ContentSet> replacement;const ContentSet *content=&defaults;
        if(test.contains("provider")) {replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()},&data));content=&*replacement;}
        Json actual;
        try {
            const auto result=prepareComputerDestructionNews(*content,
                {100,test.value("seed",12345u),test.value("address",std::string(Test::companyInternal)),
                 test.value("company",std::string("Fixture Company")),test.value("computer",std::string("Fixture Computer")),test.value("deleted",false)},
                 std::make_shared<std::atomic_bool>(test.value("cancelled",false)));
            actual={{"type",result.news.type},{"date",result.news.date},{"target",result.news.data1},{"data2",result.news.data2},
                {"headline",newsText(*content,result.news.headline)},{"details",newsText(*content,*result.news.details)},{"seed",std::get<std::uint32_t>(result.randomSeed.value())}};
        } catch(const ComputerDestructionNewsError &error) {
            require(error.provider==content->behavior(computerDestructionNewsTarget).provider&&!error.phase.empty(),"Recovery news lost safe error context");
            require(std::string_view(error.what()).find("reset-publication-private-marker")==std::string_view::npos,"Recovery query leaked private text");
            actual={{"error",true},{"reason",int(error.reason)}};
        } catch(const std::exception &) {actual={{"error",true},{"reason",-1}};}
        output.push_back(std::move(actual));
    }
    std::cout<<output.dump()<<'\n';
}
void runRecovery(const fs::path &dataPath,const fs::path &base,const fs::path &root,bool restart,bool logging) {
    const IcuData data(dataPath);
    if(logging)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    const auto readBytes=[](const fs::path &path) {
        std::ifstream input(path,std::ios::binary);return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(input),{});
    };
    const auto writeBytes=[](const fs::path &path,const std::vector<std::uint8_t> &value) {
        std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(value.data()),value.size());
    };
    for(const auto name:{"partial","full","recovery-news-custom","recovery-silent"}) {
        const bool full=std::string_view(name)!="partial",silent=std::string_view(name)=="recovery-silent";
        const bool custom=std::string_view(name)=="recovery-news-custom";
        const auto content=custom||silent?ContentSet::load({base,root/name},&data):ContentSet::load({base},&data);
        const auto stem=std::string("recovery-")+name;
        const auto home=root/(stem+"-saved"),pending=root/(stem+"-pending-saved");
        if(restart) {
            for(const bool offline:{true,false}) {
                const auto source=offline?pending:home;OnboardingProfile p;
                require(OnboardingProfiles(source).load("Agent",p).succeeded(),"Recovery saved profile missing");
                SessionStorage storage(source);const auto saved=storage.load(p,content);require(bool(saved),"Recovery saved state missing");
                auto opening=prepareSession(storage,content,p,{}, {},nullptr,reader(root));GameSession session;session.publish(opening,content);
                require(encodeSessionRecord(*session.state(),content)==encodeSessionRecord(saved->state,content),"Recovery restore executed gameplay");
                if(offline) {
                    auto change=session.prepareSecurityReset();session.commitSecurity(change);
                    require(encodeSessionRecord(*session.state(),content)==readBytes(root/(stem+"-recovered.bin")),"Saved offline recovery changed news, running state, flags or RNG");
                } else {
                    const auto due=resetEvent(*session.state()).date;session.state()->date=due+1;session.state()->worldNextUpdate=due-1;
                    auto change=session.prepareWorldUpdate();session.commitSecurity(change);
                    require(encodeSessionRecord(*session.state(),content)==readBytes(root/(stem+"-continued.bin")),"Saved online continuation changed logs, credentials, news or RNG");
                }
            }
            continue;
        }
        Fixture f(content,home,root,{.disabled=true,.offline=true,.revelationVersion=-0.0f});auto &state=*f.session.state();
        computer(state).logs->append({state.date,"LOCAL","PLAYER",2,1,{}});
        auto &files=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;
        if(full)files.format();require(files.insert({"retained",1,2}).has_value(),"Cannot refill recovery bank");
        state.news->push_back({state.date,5,Test::companyInternal,{},std::string("Retained history"),{}});
        resetCalendar(state,state.date+10);
        state.worldSchedule=prepareWorldSchedule(content,state,false).worldSchedule;
        f.save();fs::copy(home,pending,fs::copy_options::recursive);
        const auto before=state;const auto original=f.record();
        {auto dropped=f.session.prepareSecurityReset();}
        require(f.record()==original,"Dropped recovery published effects");
        auto stale=f.session.prepareSecurityReset();++state.account.balance;const auto changed=f.record();
        rejects([&]{f.session.commitSecurity(stale);});require(f.record()==changed,"Stale recovery published effects");--state.account.balance;
        auto token=std::make_shared<std::atomic_bool>(false);auto cancelled=f.session.prepareSecurityReset(token);token->store(true);
        rejects([&]{f.session.commitSecurity(cancelled);});require(f.record()==original,"Cancelled recovery published effects");
        auto change=f.session.prepareSecurityReset();const auto &after=change.state();
        require(computer(after).running&&computer(after).revelationVersion==0.0f&&!after.findHost(Test::companyInternal)->files->formatted(),"Recovery omitted running/version/flag publication");
        require(after.news->size()==before.news->size()+!silent&&after.news->back()==before.news->back(),"Recovery lost news prepend order or silent selection");
        if(!silent)require(after.news->front().type==(custom?42:full?6:5)&&after.news->front().data1==Test::companyInternal&&
            after.news->front().date==before.date&&after.news->front().data2==" ","Recovery news lost selected kind or captured metadata");
        auto retained=after;retained.randomSeed=before.randomSeed;retained.news=before.news;
        computer(retained).running=false;computer(retained).revelationVersion=computer(before).revelationVersion;
        std::ranges::find(retained.hosts,Test::companyInternal,&SessionHost::address)->files=before.findHost(Test::companyInternal)->files;
        require(retained.sameWorld(before),"Offline recovery changed logs, credentials, disabled systems, clock or unrelated state");
        if(silent)require(after.randomSeed==before.randomSeed,"Silent recovery drew news RNG");
        else {SessionRandom random(before.randomSeed);for(unsigned i=0;i<(custom?1u:5u);++i)random.draw(0,2);
            require(after.randomSeed==random.state(),"Recovery news did not use the selected ordered RNG");}
        const auto prepared=encodeSessionRecord(after,content);f.session.commitSecurity(change);require(f.record()==prepared,"Recovery commit differs from candidate");
        auto connection=f.session.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);
        require(connection.outcome()==ConnectionOutcome::Allowed,"Authentication retained offline state after recovery");
        writeBytes(root/(stem+"-recovered.bin"),f.record());f.save();
        const auto due=resetEvent(state).date;state.date=due+1;state.worldNextUpdate=due-1;
        auto next=f.session.prepareWorldUpdate();f.session.commitSecurity(next);
        require(state.news->size()==before.news->size()+!silent&&computer(state).logs->entries().front().visible->suspicious==2,
            "Running continuation repeated destruction news or skipped normal log processing");
        writeBytes(root/(stem+"-continued.bin"),f.record());
    }
    if(!restart) {
        const auto defaults=ContentSet::load({base},&data);
        for(const auto name:{"unknown-version","infected","unknown-files","unknown-news","full-news"}) {
            Fixture f(defaults,root/name,root,{.offline=true,.revelationVersion=0.0f});auto &state=*f.session.state();
            auto host=std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address);
            if(std::string_view(name)=="unknown-version")computer(state).revelationVersion.reset();
            if(std::string_view(name)=="infected")computer(state).revelationVersion=1.25f;
            if(std::string_view(name)=="unknown-files")host->files.reset();
            if(std::string_view(name)=="unknown-news")state.news.reset();
            if(std::string_view(name)=="full-news")state.news=std::vector<SessionNews>(4096,{state.date,0,{},{},std::string("retained"),{}});
            const auto before=f.record();rejects([&]{f.session.prepareSecurityReset();});require(f.record()==before,"Unsupported recovery invented history or published effects");
        }
        for(const bool scheduled:{false,true})for(const auto name:{"recovery-news-late","recovery-news-budget","recovery-news-invalid","recovery-news-module","recovery-parent-late","later-error"}) {
            const auto content=ContentSet::load({base,root/name},&data);Fixture f(content,root/(std::string(name)+(scheduled?"-scheduled":"-failed")),root,{.offline=true,.revelationVersion=0.0f});
            auto &state=*f.session.state();
            if(scheduled){resetCalendar(state,state.date-1);state.worldNextUpdate=0;}
            if(std::string_view(name)=="later-error") {
                if(!scheduled)continue;
                std::erase_if(state.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "offer-expiry");});
                state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("offer-expiry"));
            }
            const auto before=f.record();const auto prepare=[&]{return scheduled?f.session.prepareWorldUpdate():f.session.prepareSecurityReset();};
            rejects([&]{(void)prepare();});require(f.record()==before,"Failed recovery published partial running state, news, flags, RNG or schedule");
            rejects([&]{(void)prepare();});require(f.record()==before,"Failed recovery provider fell back on retry");
        }
    }
    std::cout<<"Selected offline recovery, destruction news, rollback and two saved phases passed\n";
}
void runSceneLaunch(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    const IcuData data(dataPath);
    for (const bool fail : {false, true}) {
        const auto name = fail ? "scene-launch-failed" : "scene-launch";
        const auto content = ContentSet::load({base, root / name}, &data);
        Fixture fixture(content, root / (std::string(name) + "-profile"), root, {.peer=true, .revelationVersion=0.0f});
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 1.0f);
        state.plotInfectionAttempts = 4;
        fixture.connect();
        computer(state).logs.emplace();
        computer(state).logs->append({state.date, Test::companyPublic, "Existing owner", 1, 0, {}});
        const auto peer = std::ranges::find(state.companyWorld->computers, "10.20.30.42", &SessionComputer::address);
        peer->logs = computer(state).logs;
        resetCalendar(state, state.date + 1000);
        state.worldSchedule->insertPlotScene(state.date - 1, {7, 1});
        state.worldNextUpdate = state.date - 1;
        const auto before = fixture.record();
        if (fail) {
            rejects([&] { (void)fixture.session.prepareWorldUpdate(); });
            require(fixture.record() == before, "A rejected scene published its launches or next deadline");
            continue;
        }
        auto change = fixture.session.prepareWorldUpdate();
        require(fixture.record() == before, "Scene launch published during preparation");
        const auto prepared = encodeSessionRecord(change.state(), content);
        fixture.session.commitSecurity(change);
        require(fixture.record() == prepared, "Scene launch commit omitted prepared effects");
        const auto reopened = decodeSessionRecord(prepared, fixture.profile, content);
        const auto &immediate = computer(reopened);
        const auto *timed = reopened.findComputer("10.20.30.42");
        const auto &files = *reopened.findHost(Test::companyInternal)->files;
        require(!immediate.running && immediate.revelationVersion == 1.0f && immediate.revelationDate == reopened.date &&
                    files.formatted() && files.entries().empty() && immediate.logs->entries().empty(),
                "Immediate scene launch lost its saved running, version, file or log effects");
        require(timed && timed->running && timed->revelationVersion == 1.5f && timed->revelationDate == reopened.date &&
                    timed->logs->entries().size() == 1 && !reopened.findHost(timed->address)->files->formatted(),
                "Timed scene launch cleared the target's saved banks early");
        require(reopened.connected && reopened.route.back() == Test::companyInternal &&
                    reopened.plotInfectionAttempts == 5 &&
                    reopened.plotInfections == std::vector<std::string>{Test::companyInternal, "10.20.30.42"},
                "Scene launch changed the route, attempt count or tracked target order");
        require(reopened.campaignState.get("org.example.recovery", "reported") == 2 &&
                    !reopened.campaignState.get(baseCampaignOwner, "reported"),
                "The outbreak provider lost its saved state or wrote to the base campaign");
        require(reopened.news->size() == 2 && reopened.news->front().type == 2 && reopened.news->back().type == 1,
                "Scene launch skipped, repeated or reordered outbreak notifications");
        const auto successor = std::ranges::find_if(reopened.worldSchedule->events, isPlotSceneEvent);
        require(successor != reopened.worldSchedule->events.end() && successor->date == reopened.date + 1200,
                "Scene launch lost its saved successor");
    }
    for (const bool fail : {false, true}) {
        const auto name = fail ? "scene-target-fallback-failed" : "scene-target-fallback";
        const auto content = ContentSet::load({base, root / name}, &data);
        Fixture fixture(content, root / (std::string(name) + "-profile"), root,
                        {.peer=true, .offline=true, .revelationVersion=0.0f});
        auto checkpoint = *fixture.session.state();
        auto &companies = checkpoint.companyWorld->companies;
        companies.front().type = 0;
        companies.push_back({"Second Company", {}, {}, 2, 3, -2, 4});
        const SessionStorage storage(fixture.home);
        storage.save(checkpoint, content);
        auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader(root));
        fixture.session.publish(opening, content);
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 1.25f);
        state.plotInfectionAttempts = 4;
        // The first scaled draw rejects the root company. The second chooses the other company.
        state.randomSeed = 7;
        resetCalendar(state, state.date + 1000);
        state.worldSchedule->insertPlotScene(state.date - 1, {7, 2});
        state.worldNextUpdate = state.date - 1;
        const auto before = fixture.record();
        if (fail) {
            rejects([&] { (void)fixture.session.prepareWorldUpdate(); });
            require(fixture.record() == before, "A rejected scene published its fallback computer");
            continue;
        }
        auto change = fixture.session.prepareWorldUpdate();
        require(fixture.record() == before, "Scene target selection published during preparation");
        const auto prepared = encodeSessionRecord(change.state(), content);
        fixture.session.commitSecurity(change);
        require(fixture.record() == prepared, "Scene target selection commit omitted prepared effects");
        const auto reopened = decodeSessionRecord(prepared, fixture.profile, content);
        const auto *target = reopened.findComputer("77.8.9.10");
        require(target && target->running && target->security.type == 2 &&
                    target->revelationVersion == 1.25f && target->revelationDate == reopened.date &&
                    reopened.plotInfections == std::vector<std::string>{"77.8.9.10"} &&
                    reopened.plotInfectionAttempts == 4 && target->company == "Second Company" &&
                    reopened.randomSeed == 210668167u,
                "Scene target selection lost the birth, rejection draw or repeated positive target");
        const auto *host = reopened.findHost(target->address);
        const auto *file = host && host->files ? host->files->at(0) : nullptr;
        require(file && file->data.title == "fixture",
                "Scene target selection lost the fallback computer's file bank");
        const auto successor = std::ranges::find_if(reopened.worldSchedule->events, isPlotSceneEvent);
        require(successor != reopened.worldSchedule->events.end() && successor->date == reopened.date + 1200 &&
                    successor->plotScene() == PlotScene{7, 3},
                "Scene target selection lost its saved successor");
        auto connection = fixture.session.prepareConnection({"127.0.0.1", target->address}, true, content);
        require(connection.outcome() == ConnectionOutcome::Allowed, "Scene target selection lost the published address");
    }
}
void runPlotCleanup(const fs::path &dataPath, const fs::path &base, const fs::path &root, bool restart) {
    const IcuData data(dataPath);
    const auto run = [&](GameSession &session, const ContentSet &content, bool reordered = false) {
        auto &state = *session.state();
        const auto before = state;
        auto recovery = session.prepareWorldUpdate();
        require(state.sameWorld(before), "Plot recovery published before commit");
        session.commitSecurity(recovery);
        require(state.plotInfections && state.plotInfections->empty(), "Plot recovery left tracked computers");
        require(state.plotVictory && state.plotVictory->code == "SWEEP-CLEAR" &&
                    state.plotVictory->description.key == "org.example.recovery:headline" &&
                    std::ranges::count(state.messages, "Recovery Office", &SessionMessage::sender) ==
                        std::ranges::count(before.messages, "Recovery Office", &SessionMessage::sender) + 1 &&
                    state.messages.back().sender == "Recovery Office" && !state.obituary,
                "Last offline recovery lost its live victory or sent more than one notice");
        const auto gateOwner = reordered ? "org.example.recovery" : baseCampaignOwner;
        require(state.campaignState.get(gateOwner, campaignRecoveryGateKey) == 1 &&
                    state.account.balance == before.account.balance + 125 &&
                    state.progress->legacySpecialMask() == (1 << 24) &&
                    state.mail->uplinkScore == before.mail->uplinkScore + 3 &&
                    std::ranges::none_of(state.missions, [](const auto &mission) { return mission.specialMission == 24; }),
                "Last offline recovery lost the saved objective reward");
        for (const auto &address : *before.plotInfections) {
            const auto *target = state.findComputer(address);
            const auto *previous = before.findComputer(address);
            require(target->running && target->revelationVersion == 0.0f &&
                    target->revelationDate == previous->revelationDate &&
                    !state.findHost(address)->files->formatted() &&
                    target->logs == previous->logs && target->records == previous->records &&
                    target->security == previous->security, "Plot recovery changed unrelated computer facts");
        }
        std::vector<std::int32_t> newsTypes;
        for (const auto &item : *state.news) newsTypes.push_back(item.type);
        const auto expectedNews = reordered ? std::vector{42, 40, 44, 41} : std::vector{40, 41};
        require(newsTypes == expectedNews, "Plot recovery news did not follow the requested order");
        SessionRandom random(before.randomSeed);
        for (std::size_t i = 0; i < expectedNews.size(); ++i) random.draw(0, 2);
        require(state.randomSeed == random.state(), "Plot recovery changed callback RNG order");
        const auto plot = std::ranges::find_if(state.worldSchedule->events, isPlotSceneEvent);
        require(plot != state.worldSchedule->events.end() && plot->date == state.date + 3600 &&
                plot->plotScene() == PlotScene{4, 2}, "Plot recovery lost the last-host successor");
        return encodeSessionRecord(state, content);
    };
    const auto expected = root / "plot-cleanup-completed.bin";
    if (restart) {
        const auto content = ContentSet::load({base, root / "plot-cleanup"}, &data);
        const auto home = root / "plot-cleanup-saved";
        OnboardingProfile profile;
        require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Cannot load plot cleanup profile");
        auto opening = prepareSession(SessionStorage(home), content, profile, {}, {}, nullptr, reader(root));
        GameSession session;
        session.publish(opening, content);
        std::ifstream input(expected, std::ios::binary);
        const std::vector<std::uint8_t> saved(std::istreambuf_iterator<char>(input), {});
        require(run(session, content) == saved, "Fresh-process plot cleanup changed the published world");
        return;
    }
    {
        const auto content = ContentSet::load({base, root / "plot-cleanup"}, &data);
        Fixture fixture(content, root / "plot-cleanup-unlisted", root, {.offline=true, .revelationVersion=1.25f});
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 0.2f);
        state.plotInfections.emplace();
        auto recovery = fixture.session.prepareSecurityReset();
        fixture.session.commitSecurity(recovery);
        require(computer(state).running && computer(state).revelationVersion == 0.0f &&
                state.plotInfections && state.plotInfections->empty() &&
                state.news->size() == 1 && state.news->front().type == 40 && !state.plotVictory,
                "Recovery skipped an unlisted positive computer or awarded an unarmed campaign");
    }
    for (const std::string name : {"plot-phase-skipped", "plot-phase-error"}) {
        const auto content = ContentSet::load({base, root / "plot-cleanup", root / name}, &data);
        Fixture fixture(content, root / (name + "-saved"), root, {.offline=true, .revelationVersion=1.25f});
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 0.2f);
        state.plotInfections.emplace();
        const auto before = fixture.record();
        if (name == "plot-phase-error") {
            rejects([&] { (void)fixture.session.prepareSecurityReset(); });
            require(fixture.record() == before, "Failed phase policy changed the live campaign");
            continue;
        }
        const auto seed = state.randomSeed;
        const auto news = state.news;
        auto recovery = fixture.session.prepareSecurityReset();
        require(fixture.record() == before, "Phase policy published before reset commit");
        fixture.session.commitSecurity(recovery);
        require(computer(state).running && computer(state).revelationVersion == 0.0f &&
                    state.news == news && state.randomSeed == seed,
                "Skipped notification prevented cleanup or ran the campaign callback");
    }
    for (const std::string name : {"recovery-restart-infected", "recovery-clear-tracked"}) {
        const auto content = ContentSet::load({base, root / name}, &data);
        Fixture fixture(content, root / (name + "-saved"), root, {.offline=true, .revelationVersion=1.25f});
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 0.2f);
        state.plotInfections = std::vector<std::string>{Test::companyInternal};
        computer(state).revelationDate = state.date;
        auto host = std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address);
        host->files->format();
        auto restarted = state;
        const auto before = fixture.record();
        if (name == "recovery-clear-tracked") {
            rejects([&] { (void)fixture.session.prepareSecurityReset(); });
            require(fixture.record() == before, "Invalid recovery published part of the reset");
            continue;
        }
        auto recovery = fixture.session.prepareSecurityReset();
        require(fixture.record() == before, "Custom recovery published before commit");
        fixture.session.commitSecurity(recovery);
        computer(restarted).running = true;
        require(state.sameWorld(restarted), "Restart alone changed infection tracking, banks, news, schedule or RNG");
        fixture.save();
        const auto saved = SessionStorage(fixture.home).load(fixture.profile, content);
        require(saved && saved->state.sameWorld(state), "Restart-only effects did not survive reload");
    }
    for (const std::string name : {"plot-cleanup", "plot-cleanup-failed",
                                  "plot-cleanup-reordered", "plot-cleanup-reordered-failed"}) {
        const bool reordered = name.find("reordered") != std::string::npos;
        const auto content = ContentSet::load({base, root / name}, &data);
        Fixture fixture(content, root / (name + "-saved"), root, {.peer=true, .offline=true, .revelationVersion=0.0f});
        auto &state = *fixture.session.state();
        state.setCampaignProgramVersion("revelation", 0.2f);
        state.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        state.progress = SessionProgress{};
        resetCalendar(state, state.date + 1000);
        state.worldSchedule->insertPlotScene(state.date - 1, {4, 1});
        state.worldNextUpdate = state.date - 1;
        auto scene = fixture.session.prepareWorldUpdate();
        require(!state.plotInfections, "Scheduled scene published its infections early");
        fixture.session.commitSecurity(scene);
        require(state.plotInfections && *state.plotInfections == std::vector<std::string>{Test::companyInternal, "10.20.30.42"},
                "Scheduled scene lost its registered hosts");
        for (const auto &address : *state.plotInfections) {
            auto host = std::ranges::find(state.hosts, address, &SessionHost::address);
            host->files->format();
        }
        resetCalendar(state, state.date - 1);
        state.worldSchedule = prepareWorldSchedule(content, state, false).worldSchedule;
        state.worldNextUpdate = state.date - 1;
        if (name == "plot-cleanup") {
            for (const auto [armed, faction] : std::array{
                     std::pair{false, 1}, std::pair{true, -1}}) {
                state.campaignState.set(baseCampaignOwner, campaignRecoveryGateKey, std::int64_t(armed));
                state.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
                const auto recovery = fixture.session.prepareWorldUpdate();
                const auto &after = recovery.state();
                require(after.plotInfections->empty() && !after.plotVictory && after.missions == state.missions &&
                            after.account == state.account && after.progress == state.progress,
                        "Ineligible recovery awarded the objective");
            }
            state.campaignState.set(baseCampaignOwner, campaignRecoveryGateKey, 1);
            state.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        }
        if (reordered) state.randomSeed = 12345u;
        fixture.save();
        if (name.ends_with("-failed")) {
            const auto before = fixture.record();
            rejects([&] { (void)fixture.session.prepareWorldUpdate(); });
            require(fixture.record() == before, "Failed second recovery published earlier plot effects");
        } else {
            const auto completed = run(fixture.session, content, reordered);
            if (!reordered) {
                std::ofstream out(expected, std::ios::binary);
                out.write(reinterpret_cast<const char *>(completed.data()), completed.size());
            }
        }
    }
}
void runDeletionNews(const fs::path &dataPath,const fs::path &base,const fs::path &root,bool restart,bool logging) {
    const IcuData data(dataPath);
    if(logging)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    Json native;std::ifstream(root/"native_reset.json")>>native;
    for(const auto name:{"default","news-custom"}) {
        const bool custom=std::string_view(name)=="news-custom";
        const auto content=custom?ContentSet::load({base,root/name},&data):ContentSet::load({base},&data);
        const auto home=root/(std::string("deletion-")+name+"-saved");
        if(restart) {
            OnboardingProfile profile;require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Deletion profile missing");
            SessionStorage storage(home);const auto saved=storage.load(profile,content);require(bool(saved),"Deletion save missing");
            auto opening=prepareSession(storage,content,profile,{}, {},nullptr,reader(root));GameSession session;session.publish(opening,content);
            require(encodeSessionRecord(*session.state(),content)==encodeSessionRecord(saved->state,content),"Deletion restore changed history");
            const auto due=resetEvent(*session.state()).date;session.state()->date=due+1;session.state()->worldNextUpdate=due-1;
            auto next=session.prepareWorldUpdate();session.commitSecurity(next);
            std::ifstream input(root/(std::string("deletion-")+name+"-continued.bin"),std::ios::binary);
            const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input),{});
            require(encodeSessionRecord(*session.state(),content)==expected,"Fresh-process deletion continuation changed world/RNG/queue");
            continue;
        }
        Fixture f(content,home,root);auto &s=f.session;auto &state=*s.state();
        auto &bank=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;
        bank.format();require(bank.insert({"refilled",1,2}).has_value(),"Cannot refill pending bank");
        require(bank.formatted(),"Data insertion consumed pending deletion history");
        resetCalendar(state,state.date+100);
        // Retain the calendar events that normal opening prepares for this world.
        state.worldSchedule=prepareWorldSchedule(content,state,false).worldSchedule;
        const auto before=state;const auto bytes=f.record();
        auto dropped=s.prepareSecurityReset();require(f.record()==bytes,"Dropped deletion candidate published news/flag/RNG");
        auto stale=s.prepareSecurityReset();++state.account.balance;const auto changed=f.record();
        rejects([&]{s.commitSecurity(stale);});require(f.record()==changed,"Stale deletion candidate published partial effects");--state.account.balance;
        auto token=std::make_shared<std::atomic_bool>(false);auto cancelled=s.prepareSecurityReset(token);token->store(true);
        rejects([&]{s.commitSecurity(cancelled);});require(f.record()==bytes,"Cancelled deletion candidate published effects");
        auto change=s.prepareSecurityReset();const auto &after=change.state();
        require(after.news&&after.news->size()==1&&!after.findHost(Test::companyInternal)->files->formatted()&&
            std::ranges::count_if(after.findHost(Test::companyInternal)->files->entries(),[](const auto &entry){return entry.has_value();})==1,"Deletion candidate inferred emptiness or lost Data");
        const auto &news=after.news->front();require(news.type==(custom?42:3)&&news.date==before.date&&news.data1==Test::companyInternal&&news.data2==" ",
            "Deletion news lost selected type or captured metadata");
        require(after.randomSeed==native.at("after").get<std::uint32_t>()&&
            *computer(after).records.first("Name","admin")->field("Password")==native.at("passwords")[0][2].get<std::string>(),
            "Deletion category did not precede native credential draws");
        if(!custom)require(std::get<std::string>(std::get<SessionText>(news.headline).arguments.at("category"))==native.at("category").get<std::string>(),
            "Deletion selected the wrong native category");
        auto retained=after;retained.randomSeed=before.randomSeed;retained.news=before.news;computer(retained).records=computer(before).records;
        std::ranges::find(retained.hosts,Test::companyInternal,&SessionHost::address)->files=before.findHost(Test::companyInternal)->files;
        require(retained.sameWorld(before),"Deletion news changed unrelated world state");
        const auto prepared=encodeSessionRecord(after,content);s.commitSecurity(change);require(f.record()==prepared,"Deletion publication differs from candidate");
        const auto accepted=f.record();auto again=s.prepareSecurityReset();s.commitSecurity(again);
        require(f.record()==accepted,"Consumed deletion flag produced another news or reset");
        f.save();const auto due=resetEvent(state).date;state.date=due+1;state.worldNextUpdate=due-1;
        auto next=s.prepareWorldUpdate();s.commitSecurity(next);const auto continued=f.record();
        std::ofstream output(root/(std::string("deletion-")+name+"-continued.bin"),std::ios::binary);
        output.write(reinterpret_cast<const char*>(continued.data()),continued.size());
    }
    if(!restart) {
        const auto defaults=ContentSet::load({base},&data);
        Fixture empty(defaults,root/"empty-unflagged",root);auto &state=*empty.session.state();
        std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files=FileBank(20);
        const auto seed=state.randomSeed;auto noNews=empty.session.prepareSecurityReset();empty.session.commitSecurity(noNews);
        require(state.news->empty()&&state.randomSeed==seed,"An unflagged empty bank invented deletion news");
        for(const bool unknown:{true,false}) {
            Fixture f(defaults,root/(unknown?"unknown-news":"full-news"),root);auto &state=*f.session.state();
            auto &files=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;files.format();
            if(unknown)state.news.reset();else state.news=std::vector<SessionNews>(4096,SessionNews{state.date,0,{},{},std::string("retained"),{}});
            const auto before=f.record();rejects([&]{f.session.prepareSecurityReset();});
            require(f.record()==before,"Unknown/full news lost pending flag or published a partial reset");
        }
        for(const auto name:{"default","news-counter"}) {
            const bool custom=std::string_view(name)=="news-counter";
            const auto selected=custom?ContentSet::load({base,root/name},&data):ContentSet::load({base},&data);
            Fixture f(selected,root/(std::string("deletion-count-")+name),root,{.action=0});
            auto &state=*f.session.state();
            auto host=std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address);
            host->recentHacks={1,1,0};host->files->format();
            computer(state).logs.emplace();computer(state).logs->append({state.date,"LOCAL","Unattributed",2,2,{}});
            const auto before=f.record();auto change=f.session.prepareSecurityReset();const auto &after=change.state();
            const auto &news=after.news->front();const auto &details=std::get<SessionText>(*news.details);
            require(after.findHost(Test::companyInternal)->recentHacks.recent==(custom?3:2)&&
                std::get<std::string>(details.arguments.at("occurrence"))==(custom?"again":"second"),
                "Deletion report used the hack count captured before log admission");
            require(after.findComputer(Test::companyInternal)->logs->entries().front().visible->suspicious==3&&
                !after.findHost(Test::companyInternal)->files->formatted()&&f.record()==before,
                "Combined log/deletion preparation lost evidence, flag order or privacy");
            const auto prepared=encodeSessionRecord(after,selected);f.session.commitSecurity(change);
            require(f.record()==prepared,"Combined log/deletion publication lost counter or report effects");
        }
        for(const bool scheduled:{false,true})for(const auto name:{"news-late","news-budget","news-invalid","news-module"}) {
            const auto selected=ContentSet::load({base,root/name},&data);
            Fixture f(selected,root/(std::string(name)+(scheduled?"-scheduled-failed":"-failed")),root);
            auto &state=*f.session.state();std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files->format();
            if(scheduled) {resetCalendar(state,state.date-1);state.worldNextUpdate=0;}
            const auto before=f.record();bool failed=false;
            const auto prepare=[&] {return scheduled?f.session.prepareWorldUpdate():f.session.prepareSecurityReset();};
            try {(void)prepare();}
            catch(const AllDeletionNewsError &error) {
                require(error.provider==selected.behavior(allDeletionNewsTarget).provider&&!error.phase.empty(),
                    "Deletion failure lost its safe child context");
                require(std::string_view(error.what()).find("reset-publication-private-marker")==std::string_view::npos,
                    "Deletion child error leaked private text");failed=true;
            }
            require(failed&&f.record()==before,"Failed deletion news published logs/flag/credentials/news/RNG or lost its typed error");
            rejects([&]{(void)prepare();});require(f.record()==before,"Retired deletion preparation fell back");
        }
    }
    std::cout<<"Selected deletion news, live atomic publication, pending flags and saved continuation passed\n";
}
void checkAnonymousBreach(const IcuData &data, const fs::path &base, const fs::path &root) {
    struct Case { const char *name; const char *owner; int type; int suspicion; bool custom = false; };
    for (const auto &test : {Case{"background-log", " ", 1, 0}, Case{"legacy-background-log", " ", 0, 2},
                             Case{"custom-background-log", " ", 0, 2, true}, Case{"missing-actor-log", "Missing", 1, 2}}) {
        const auto content = test.custom ? ContentSet::load({base, root / "breach-declined"}, &data)
                                         : ContentSet::load({base}, &data);
        Fixture fixture(content, root / test.name, root, {.action = 9, .hackedNews = true});
        auto &session = fixture.session;
        auto &state = *session.state();
        auto &target = computer(state);
        target.logs.emplace();
        const AccessLog original{state.date, Test::companyPublic, test.owner, test.type, test.suspicion, {"Accessed File"}};
        target.logs->append(original);
        const auto due = state.date + 100;
        resetCalendar(state, due);
        state.date = due + 1;
        state.worldNextUpdate = due - 1;
        const auto before = fixture.record();
        if (std::string_view(test.owner) != " ") {
            bool rejected = false;
            try {
                (void)session.prepareWorldUpdate();
            } catch (const ScriptError &error) {
                rejected = error.reason == ScriptFailure::Runtime;
            }
            require(rejected && fixture.record() == before, "Missing named actor did not roll back the sweep");
            continue;
        }
        const auto recent = state.findHost(target.address)->recentHacks;
        const auto news = state.news;
        const auto seed = state.randomSeed;
        auto prepared = session.prepareWorldUpdate();
        require(fixture.record() == before, "Preparing a background-log sweep changed the live world");
        session.commitSecurity(prepared);
        const auto &log = target.logs->entries().front();
        auto expected = original;
        if (test.suspicion == 2) expected.suspicious = 3;
        require(log.visible == expected && log.original == expected && state.missionBoard->offers.empty() &&
                    state.findHost(target.address)->recentHacks == recent && state.news == news &&
                    state.randomSeed == seed && resetEvent(state).date == due + 480 * 60,
                "Background-log sweep changed unrelated state or lost its recurrence");
    }
}
void checkDuplicateBreach(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto content = ContentSet::load({base}, &data);
    struct NpcDraws { std::uint32_t seed, endingSeed; };
    struct Case {
        const char *profile;
        int action, logPairs;
        bool admits;
        std::optional<NpcDraws> npcDraws{};
    };
    // These NPC seeds give rolls 30, 29 and 29/29 with the fixture wordlist.
    constexpr Case cases[]{
        {"below-gate", 7, 2, false},
        {"first-incident", 8, 1, true},
        {"repeated-incident", 8, 2, true},
        {"npc-roll-30", 8, 1, false, NpcDraws{86, 180443222}},
        {"npc-roll-29", 8, 1, true, NpcDraws{2296, 4099555125u}},
        {"npc-repeated-roll-29", 8, 2, true, NpcDraws{2296, 1221887575}},
    };
    std::optional<SessionRandomState> admittedPlayerSeed;
    for (const auto &[profile, action, logPairs, admits, npcDraws] : cases) {
        Fixture fixture(content, root / profile, root, {.action=action});
        auto &session = fixture.session;
        auto &state = *session.state();
        state.missionBoard = SessionMissionBoard{2, {}};
        const char *hacker = npcDraws ? "NPC Owner" : "PLAYER";
        if (npcDraws) {
            state.randomSeed = npcDraws->seed;
            state.population = SessionPopulation{2, {{1, hacker, Test::companyPublic,
                Test::companyPublic, Test::companyPublic, 30, 0, 0, true, SessionAgentFacts{"Npc"}, {.uplink=7}}}, {}};
        }
        auto &logs = computer(state).logs.emplace();
        for (int pair = 0; pair < logPairs; ++pair)
            logs.append({state.date, Test::companyPublic, hacker, 2, 2, {}});
        resetCalendar(state, state.date - 1);
        state.worldNextUpdate = 0;
        const auto seed = state.randomSeed;
        const auto recordsBefore = computer(state).records;
        const auto countersBefore = state.findHost(Test::companyInternal)->recentHacks;
        auto change = session.prepareWorldUpdate();
        session.commitSecurity(change);

        const auto &target = computer(state);
        const auto &counters = state.findHost(Test::companyInternal)->recentHacks;
        require(target.logs->entries().size() == static_cast<std::size_t>(logPairs) &&
                    std::ranges::all_of(target.logs->entries(), [](const auto &entry) {
                        return entry.visible && entry.original && entry.visible->suspicious == 3 && entry.original->suspicious == 3;
                    }) && counters == RecentHacks{countersBefore.recent + logPairs,
                                                countersBefore.currentPeriod + logPairs, countersBefore.previousPeriod},
                "The breach check did not consume and count each incident");
        if (admits) {
            require(state.missionBoard->offers.size() == 1 &&
                        target.records.entries().size() == recordsBefore.entries().size() + 1,
                    "The breach did not create exactly one offer and temporary account");
            const auto &record = target.records.entries().back().fields;
            const auto &mission = state.missionBoard->offers.front().mission;
            require(record.at("Security") == "3" && mission.type == 6 && mission.traceHacker == hacker &&
                        mission.npcPriority == !npcDraws && mission.codes == std::vector<SessionCode>{
                            {target.address, userIdAccessCode(record.at("Name"), record.at("Password"))}},
                    "The investigation lost its target, priority or temporary account code");
        } else {
            require(state.missionBoard->offers.empty() && target.records == recordsBefore,
                    "A refused breach created an investigation or account");
        }

        if (npcDraws)
            require(state.randomSeed == npcDraws->endingSeed, "Unexpected NPC admission or duplicate chance draw count");
        else if (!admits)
            require(state.randomSeed == seed, "A breach below trace action 8 drew RNG");
        else if (admittedPlayerSeed)
            require(state.randomSeed == *admittedPlayerSeed, "The duplicate drew another investigation");
        else
            admittedPlayerSeed = state.randomSeed;

        fixture.save();
        const auto restored = SessionStorage(fixture.home).load(fixture.profile, content);
        require(restored && restored->state.missionBoard == state.missionBoard &&
                    computer(restored->state).records == target.records && computer(restored->state).logs == target.logs &&
                    restored->state.findHost(Test::companyInternal)->recentHacks == counters && restored->state.randomSeed == state.randomSeed,
                "Reopening lost the investigation, account or processed evidence");
    }
}

void runBreach(const fs::path &dataPath,const fs::path &base,const fs::path &root,bool restart,bool logging) {
    const IcuData data(dataPath);
    if(logging) Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    for(const auto name:{"default","breach-custom","breach-declined"}) {
        const bool custom=std::string_view(name)=="breach-custom",declined=std::string_view(name)=="breach-declined";
        const auto selected=std::string_view(name)=="default"?ContentSet::load({base},&data):ContentSet::load({base,root/name},&data);
        const auto home=root/(std::string("breach-")+name+"-saved");
        if(restart) {
            OnboardingProfile profile;require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Breach profile missing");
            SessionStorage storage(home);const auto saved=storage.load(profile,selected);require(bool(saved),"Breach save missing");
            auto opening=prepareSession(storage,selected,profile,{}, {},nullptr,reader(root));GameSession session;session.publish(opening,selected);
            require(encodeSessionRecord(*session.state(),selected)==encodeSessionRecord(saved->state,selected),"Breach restore changed accepted facts");
            const auto deadline=resetEvent(*session.state()).date;session.state()->date=deadline+1;session.state()->worldNextUpdate=deadline-1;
            auto next=session.prepareWorldUpdate();session.commitSecurity(next);
            const auto expectedPath=root/(std::string("breach-")+name+"-continued.bin");
            std::ifstream input(expectedPath,std::ios::binary);const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input),{});
            require(encodeSessionRecord(*session.state(),selected)==expected,"Fresh process breach continuation differs from uninterrupted world/RNG/queue");
            continue;
        }
        Fixture f(selected,home,root,{.action=custom?7:9,.hackedNews=true});auto &s=f.session;auto &state=*s.state();
        state.missionBoard=SessionMissionBoard{2,{}};
        for(auto &c:state.companyWorld->computers)c.logs.emplace();
        computer(state).logs->append({state.date,Test::companyPublic,"PLAYER",2,1,{}});
        state.randomSeed=12345;const auto first=state.date+100;resetCalendar(state,first);
        state.worldSchedule->insertPack(first + 100 * 28800, Test::basePackEvent("recent-hack-check"));
        state.date=first;state.worldNextUpdate=first-1;const auto bank=computer(state).logs;const auto seed=state.randomSeed;
        auto equality=s.prepareWorldUpdate();s.commitSecurity(equality);
        require(computer(state).logs==bank&&state.randomSeed==seed&&state.missionBoard->offers.empty(),"Deadline equality ran a breach sweep");
        state.date=first+3;const auto original=f.record();auto dropped=s.prepareWorldUpdate();auto phase1=s.prepareWorldUpdate();
        require(f.record()==original&&computer(phase1.state()).logs->entries()[0].visible->suspicious==2&&
            computer(phase1.state()).logs->entries()[0].original->suspicious==2&&phase1.state().missionBoard->offers.empty()&&
            phase1.state().randomSeed!=seed,"First sweep did not stage paired detection and credential reset without admission");
        const auto prepared=encodeSessionRecord(phase1.state(),selected);s.commitSecurity(phase1);
        require(f.record()==prepared,"First breach publication lost prepared state");rejects([&]{s.commitSecurity(dropped);});
        f.connect();f.login();auto stop=s.prepareSecurity(SecurityEvent::EndTrace);s.commitSecurity(stop);
        const auto access=s.remoteAccessEpoch();require(s.remotePrincipal(),"Connected breach reader has no authority");
        const auto principal=*s.remotePrincipal();
        const auto next=resetEvent(state).date;state.date=next+1;state.worldNextUpdate=next-1;
        const auto before=f.record();auto stale=s.prepareWorldUpdate();++state.account.balance;const auto changed=f.record();
        rejects([&]{s.commitSecurity(stale);});require(f.record()==changed,"Stale breach published a partial candidate");--state.account.balance;
        auto phase2=s.prepareWorldUpdate();
        require(f.record()==before&&computer(phase2.state()).logs->entries()[0].visible->suspicious==3&&
            computer(phase2.state()).logs->entries()[0].original->suspicious==3,"Second sweep failed to stage consumed evidence");
        const auto &offers=phase2.state().missionBoard->offers;
        require(offers.size()==(declined?0u:1u),"Selected admission result was ignored: "+std::string(name)+" offers="+std::to_string(offers.size())+
            " action="+std::to_string(computer(phase2.state()).security.action)+" recent="+std::to_string(phase2.state().findHost(Test::companyInternal)->recentHacks.recent));
        if(!declined)require(offers[0].mission.type==6&&offers[0].mission.traceHacker=="PLAYER"&&
            offers[0].mission.traceReceiver==std::optional<std::string>("")&&
            offers[0].mission.codes.size()==1&&offers[0].mission.npcPriority==!custom&&
            phase2.state().findHost(Test::companyInternal)->recentHacks.recent== (custom?2:1),"Investigation lost selected mission/credential/priority/counter facts");
        require(phase2.state().news&&state.news&&phase2.state().news->size()==state.news->size()+(declined?0:1),
            "Breach candidate lost selected news");
        if(!declined) {
            const auto &news=phase2.state().news->front();
            require(news.date==state.date&&news.type==1&&news.data1==Test::companyInternal&&news.data2==" "&&
                formatSessionText(selected,"en",std::get<SessionText>(news.headline))==
                    (custom?"Academic records hacked again":"Government run academic database hacked"),
                "Breach news lost its selected text or canonical metadata");
        }
        const auto complete=encodeSessionRecord(phase2.state(),selected);s.commitSecurity(phase2);
        require(f.record()==complete&&s.remoteAccessEpoch()==access&&s.remotePrincipal()&&*s.remotePrincipal()==principal,
            "Admission publication lost candidate facts or revoked unchanged connected credentials");
        auto homeChange=s.prepareConnection({"127.0.0.1"},false,selected);s.commitConnection(homeChange);f.save();
        const auto deadline=resetEvent(state).date;state.date=deadline+1;state.worldNextUpdate=deadline-1;
        auto continuation=s.prepareWorldUpdate();s.commitSecurity(continuation);const auto bytes=f.record();
        std::ofstream output(root/(std::string("breach-")+name+"-continued.bin"),std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
    }
    if(!restart) for(const auto name:{"breach-error","breach-budget","breach-news-error","later-error"}) {
        const auto selected=ContentSet::load({base,root/name},&data);Fixture f(selected,root/(std::string(name)+"-failed"),root,{.action=9,.hackedNews=true});
        auto &state=*f.session.state();state.missionBoard=SessionMissionBoard{2,{}};
        for(auto &c:state.companyWorld->computers)c.logs.emplace();
        computer(state).logs->append({state.date,Test::companyPublic,"PLAYER",2,2,{}});
        const auto first=state.date+100;resetCalendar(state,first);
        if(std::string_view(name)=="later-error") {
            std::erase_if(state.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "offer-expiry");});
            state.worldSchedule->insertPack(first, Test::basePackEvent("offer-expiry"));
        }
        state.date=first+1;state.worldNextUpdate=first-1;const auto original=f.record();
        bool typed=false;
        try { (void)f.session.prepareWorldUpdate(); }
        catch(const ScriptError &error) {
            typed=error.reason==(std::string_view(name)=="breach-budget"?ScriptFailure::Instructions:ScriptFailure::Runtime) &&
                std::string_view(error.what()).find("reset-publication-private-marker")==std::string_view::npos;
        }
        require(typed&&f.record()==original,"Failed breach lost its safe VM category or published counters, credentials, offers, flags or RNG");
    }
    if (!restart && !logging) {
        checkAnonymousBreach(data, base, root);
        checkDuplicateBreach(data, base, root);
    }
    std::cout<<"Breach detection/admission, default/custom publication, stale/failure rollback and saved continuation passed\n";
}
std::uint32_t nextMonth(const SessionState &state) {
    const auto date = GameDate(state.date).fields();
    return GameDate::fromFields({date.year + (date.month == 12), date.month % 12 + 1, 1, 1, 1, 1})->seconds();
}

const WorldEvent &recentHackEvent(const SessionState &state) {
    const auto &events = state.worldSchedule->events;
    const auto event = std::ranges::find_if(events, [](const auto &entry) {
        return isStatelessPackEvent(entry, "hacker-elite", "recent-hack-check");
    });
    require(event != events.end(), "Recent-hack deadline is absent");
    return *event;
}

RecentHacks &counters(SessionState &state, std::string_view address) {
    const auto host = std::ranges::find(state.hosts, address, &SessionHost::address);
    require(host != state.hosts.end(), "Recent-hack fixture address is absent");
    return host->recentHacks;
}

void checkRecentHackNews(GameSession &session, std::string_view occurrence) {
    auto &state = *session.state();
    std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->files->format();
    auto sweep = session.prepareSecurityReset();
    const auto &news = sweep.state().news;
    require(news && !news->empty() && news->back().details, "Deletion sweep omitted its news details");
    const auto &details = std::get<SessionText>(*news->back().details);
    require(std::get<std::string>(details.arguments.at("occurrence")) == occurrence,
            "Deletion news did not use the updated recent-hack count");
    session.commitSecurity(sweep);
}

void runRecentHacks(const fs::path &dataPath, const fs::path &base, const fs::path &root, bool restart,
                    bool sourceEdit = false) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    const auto home = root / "recent-hacks-saved";
    const auto date = [](int month, int day) {
        return GameDate::fromFields({2010, month, day, 1, 1, 1})->seconds();
    };
    const auto advance = [](GameSession &session, std::uint32_t now) {
        auto &state = *session.state();
        state.date = now;
        state.worldNextUpdate = now - 1;
        auto update = session.prepareWorldUpdate();
        session.commitSecurity(update);
    };
    if (restart) {
        OnboardingProfile profile;
        require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Recent-hack profile is absent");
        SessionStorage storage(home);
        for (const std::string_view provider : {"", "recent-hacks-custom", "recent-hacks-legacy", "recent-hacks-selected",
                                                "recent-hacks-compat-immediate", "recent-hacks-compat-staged",
                                                "recent-hacks-compat-indexed"}) {
            const bool custom = !provider.empty();
            const auto selected = custom ? ContentSet::load({base, root / provider}, &data) : content;
            const auto stored = storage.load(profile, selected);
            require(stored && recentHackEvent(stored->state).date == date(4, 1), "Saved recent-hack deadline changed");
            auto opening = prepareSession(storage, selected, profile, {}, {}, nullptr, reader(root));
            GameSession session;
            session.publish(opening, selected);
            auto &state = *session.state();
            require(state.worldSchedule == stored->state.worldSchedule && state.hosts == stored->state.hosts,
                    "Opening ran the saved recent-hack event");
            advance(session, date(4, 1) + 1);
            if (sourceEdit) {
                require(recentHackEvent(state).date == date(4, 8) + 90 &&
                            counters(state, Test::companyInternal) == RecentHacks{41, 0, 0} &&
                            state.randomSeed == stored->state.randomSeed,
                        "The source edit changed saved counters or failed to change the successor");
                advance(session, date(4, 8) + 91);
                require(recentHackEvent(state).date == date(4, 15) + 180 &&
                            counters(state, Test::companyInternal) == RecentHacks{41, 0, 0},
                        "The edited cadence did not use its new saved deadline for the next occurrence");
                return;
            }
            if (custom) {
                require(recentHackEvent(state).date == date(4, 1) + 17 &&
                            counters(state, Test::companyInternal) == RecentHacks{2, 0, 0} &&
                            state.randomSeed == stored->state.randomSeed,
                        "Saved recurrence did not use the selected replacement");
                checkRecentHackNews(session, "second");
                advance(session, date(4, 1) + 18);
                require(recentHackEvent(state).date == date(4, 1) + 34 &&
                            counters(state, Test::companyInternal) == RecentHacks{0, 0, 0},
                        "Second custom recurrence lost the new phase or counters");
            } else {
                checkRecentHackNews(session, "again");
                advance(session, date(4, 8) + 1);
                std::ifstream input(root / "recent-hacks-continued.bin", std::ios::binary);
                const std::vector<std::uint8_t> expected(std::istreambuf_iterator<char>(input), {});
                require(encodeSessionRecord(state, selected) == expected,
                        "Fresh-process recent-hack continuation changed world, RNG or queue");
            }
        }
        return;
    }

    Fixture fixture(content, home, root, {.peer = true});
    auto &session = fixture.session;
    auto &state = *session.state();
    state.date = date(2, 24);
    const auto isRecentHack = [](const WorldEvent &event) {
        return isStatelessPackEvent(event, "hacker-elite", "recent-hack-check");
    };
    std::erase_if(state.worldSchedule->events, isRecentHack);
    const auto decline = ContentSet::load({base, root / "recent-hacks-seed-off"}, &data);
    require(prepareWorldSchedule(decline, state, false).sameWorld(state),
            "Selected opening eligibility could not decline a missing recent-hack event");
    const auto customCadence = ContentSet::load({base, root / "recent-hacks-custom"}, &data);
    const auto restored = prepareWorldSchedule(customCadence, state, false);
    require(recentHackEvent(restored).date == state.date + 7 &&
                recentHackEvent(restored).sequence == state.worldSchedule->nextSequence,
            "Missing recent-hack event lost the selected opening calendar phase");
    state = prepareWorldSchedule(content, state, true);
    const auto first = date(3, 1);
    require(recentHackEvent(state).date == first && recentHackEvent(state).kind == WorldEventKind::Pack,
            "The initial recent-hack deadline must belong to a pack event on the first of the following month");
    const auto unexpected = ContentSet::load({base, root / "recent-hacks-seed-unexpected"}, &data);
    require(prepareWorldSchedule(unexpected, state, false).sameWorld(state),
            "Opening evaluated eligibility for an existing recent-hack event or changed its queue entry");
    auto fullLegacy = state;
    std::erase_if(fullLegacy.worldSchedule->events, isRecentHack);
    const PackEvent order{"hacker-elite", "hardware-install", R"({"category":"memory","amount":1,"price":100})", true};
    while (fullLegacy.worldSchedule->events.size() < 256)
        fullLegacy.worldSchedule->insertPack(date(7, 1), order);
    auto migrated = prepareWorldSchedule(content, fullLegacy, false);
    const auto migratedBytes = encodeSessionRecord(migrated, content);
    require(migrated.worldSchedule->events.size() == 257 &&
                decodeSessionRecord(migratedBytes, fixture.profile, content).worldSchedule == migrated.worldSchedule,
            "Full legacy queue lost an event during migration or serialization");
    rejects([&] { migrated.worldSchedule->insertPack(date(7, 1), order); });
    rejects([&] { migrated.worldSchedule->insertPack(first, Test::basePackEvent("recent-hack-check")); });

    for (const bool rollover : {false, true}) {
        const auto due = date(3, rollover ? 29 : 15);
        const auto next = rollover ? date(4, 1) : date(3, 22);
        const auto processing = rollover
            ? GameDate::fromFields({2010, 4, 1, 0, 0, 1})->seconds() : due + 1;
        const auto expected = rollover ? RecentHacks{56, 0, 0} : RecentHacks{54, 20, 4};
        Fixture tied(content, root / (rollover ? "recent-hacks-tied-rollover" : "recent-hacks-tied-weekly"),
                     root, {.peer = true});
        auto &pending = *tied.session.state();
        pending = state;
        pending.date = due;
        pending.worldNextUpdate = due - 1;
        pending.loanInterestNext = date(7, 1);
        for (auto &event : pending.worldSchedule->events)
            event.date = isRecentHack(event) ? due : *pending.loanInterestNext;
        std::ranges::sort(pending.worldSchedule->events, {}, [](const WorldEvent &event) {
            return std::pair{event.date, event.sequence};
        });
        pending.worldSchedule->insertPack(due, Test::basePackEvent("recent-hack-check"));
        counters(pending, Test::companyInternal) = {56, 20, 4};
        counters(pending, "127.0.0.1") = {19, 20, 4};
        const auto queue = *pending.worldSchedule;
        const auto rng = pending.randomSeed;
        tied.save();

        const SessionStorage storage(tied.home);
        const auto selected = storage.load(tied.profile, content);
        require(selected.has_value(), "Cannot read saved recent-hack fixture");
        Test::writeLegacyRecurringRows(tied.home / ("Agent.state" + std::to_string(selected->slot)),
                                       selected->record, {"recent-hack-check"});
        auto opening = prepareSession(storage, content, tied.profile, {}, {}, nullptr, reader(root));
        GameSession reopened;
        reopened.publish(opening, content);
        auto &current = *reopened.state();
        advance(reopened, due);
        require(current.worldSchedule == queue && counters(current, Test::companyInternal) == RecentHacks{56, 20, 4} &&
                    current.randomSeed == rng, "Reopening or equality changed tied recent-hack events");
        advance(reopened, processing);
        auto expectedQueue = queue;
        for (auto &event : std::span(expectedQueue.events).first(2)) {
            event.date = next;
            event.sequence = expectedQueue.nextSequence++;
        }
        require(current.worldSchedule == expectedQueue && counters(current, Test::companyInternal) == expected &&
                    current.randomSeed == rng, "Tied recent-hack events lost a counter update or successor");
        if (!rollover) {
            const auto deferred = ContentSet::load({base, root / "recent-hacks-defer"}, &data);
            auto deferredOpening = prepareSession(storage, deferred, tied.profile, {}, {}, nullptr, reader(root));
            GameSession replacement;
            replacement.publish(deferredOpening, deferred);
            advance(replacement, processing);
            auto &deferredState = *replacement.state();
            auto deferredQueue = expectedQueue;
            for (auto &event : std::span(deferredQueue.events).first(2)) event.date += 45;
            require(deferredState.worldSchedule == deferredQueue && deferredState.randomSeed == rng &&
                        counters(deferredState, Test::companyInternal) == RecentHacks{56, 20, 4},
                    "Replacement handler could not defer both counter updates from the saved tie");

            const auto indexed = ContentSet::load({base, root / "recent-hacks-indexed"}, &data);
            auto indexedOpening = prepareSession(storage, indexed, tied.profile, {}, {}, nullptr, reader(root));
            GameSession authored;
            authored.publish(indexedOpening, indexed);
            advance(authored, processing);
            auto indexedExpected = deferredState;
            indexedExpected.worldSchedule = expectedQueue;
            counters(indexedExpected, Test::companyInternal) = {58, 20, 4};
            require(authored.state()->sameWorld(indexedExpected),
                    "Indexed handler did not amend only its selected counter and retain queue order");

            const auto selected = ContentSet::load({base, root / "recent-hacks-selected"}, &data);
            auto selectedOpening = prepareSession(storage, selected, tied.profile, {}, {}, nullptr, reader(root));
            GameSession alternate;
            alternate.publish(selectedOpening, selected);
            const auto rename = [](WorldEvent &event) {
                event.pack->owner = "org.example.flow";
                event.pack->name = "alternate-counters";
            };
            rename(alternate.state()->worldSchedule->events[1]);
            advance(alternate, processing);
            auto selectedQueue = expectedQueue;
            for (auto &event : std::span(selectedQueue.events).first(2)) event.date = due + 17;
            rename(selectedQueue.events[1]);
            const auto &after = *alternate.state();
            const auto result = counters(*alternate.state(), Test::companyInternal);
            const auto restored = decodeSessionRecord(encodeSessionRecord(after, selected), tied.profile, selected);
            const auto hostSelection = ContentSet::load({base, root / "recent-hacks-host-selection"}, &data);
            auto hostOpening = prepareSession(storage, hostSelection, tied.profile, {}, {}, nullptr, reader(root));
            GameSession selectedHosts;
            selectedHosts.publish(hostOpening, hostSelection);
            advance(selectedHosts, processing);
            auto &hostResult = *selectedHosts.state();
            auto expectedSelection = current;
            counters(expectedSelection, Test::companyInternal) = {56, 20, 4};
            counters(expectedSelection, "127.0.0.1") = counters(hostResult, "127.0.0.1");
            const auto legacyContent = ContentSet::load({base, root / "recent-hacks-legacy-reversed"}, &data);
            auto legacyOpening = prepareSession(storage, legacyContent, tied.profile, {}, {}, nullptr, reader(root));
            GameSession reversed;
            reversed.publish(legacyOpening, legacyContent);
            advance(reversed, processing);
            auto &reversedWorld = *reversed.state();
            const auto &computers = reversedWorld.companyWorld->computers;
            const auto reversedRecord = encodeSessionRecord(reversedWorld, legacyContent);
            const auto reversedRestored = decodeSessionRecord(reversedRecord, tied.profile, legacyContent);
            auto reversedQueue = expectedQueue;
            for (auto &event : std::span(reversedQueue.events).first(2)) event.date = due + 17;
            const auto script = Detail::readFile(root / "recent_hack_dispatch.lua", maxScriptSourceBytes);
            using enum ScriptKind;
            ScriptProgram replay(std::string(script.begin(), script.end()), "recent_hack_dispatch.lua", {
                {"local_recent", {Boolean}, Integer, [&](auto args) -> ScriptValue {
                    auto &world = std::get<bool>(args[0]) ? hostResult : current;
                    return std::int64_t(counters(world, "127.0.0.1").recent);
                }},
                {"matches_host_selection", {}, Boolean, [&](auto) { return hostResult.sameWorld(expectedSelection); }},
                {"legacy_computer_count", {}, Integer, [&](auto) { return std::int64_t(computers.size()); }},
                {"legacy_recent", {Boolean}, Integer, [&](auto args) {
                    const auto &computer = std::get<bool>(args[0]) ? computers.front() : computers.back();
                    return std::int64_t(counters(reversedWorld, computer.address).recent);
                }},
                {"legacy_saved_effects", {}, Boolean, [&](auto) {
                    return reversedWorld.worldSchedule == reversedQueue && reversedWorld.randomSeed == rng &&
                           reversedRestored.sameWorld(reversedWorld);
                }},
                {"recent", {}, Integer, [&](auto) { return std::int64_t(result.recent); }},
                {"current_period", {}, Integer, [&](auto) { return std::int64_t(result.currentPeriod); }},
                {"previous_period", {}, Integer, [&](auto) { return std::int64_t(result.previousPeriod); }},
                {"queue_matches", {}, Boolean, [&](auto) { return after.worldSchedule == selectedQueue; }},
                {"rng_unchanged", {}, Boolean, [&](auto) { return after.randomSeed == rng; }},
                {"save_round_trip", {}, Boolean, [&](auto) { return restored.sameWorld(after); }},
                {"reject_without_publication", {String}, Boolean, [&](auto args) {
                    const auto &provider = std::get<std::string>(args[0]);
                    const auto rejected = ContentSet::load({base, root / provider}, &data);
                    const auto saved = storage.load(tied.profile, rejected);
                    require(saved.has_value(), "Tied recent-hack checkpoint is missing");
                    auto rejectedOpening = prepareSession(storage, rejected, tied.profile, {}, {}, nullptr, reader(root));
                    GameSession failed;
                    failed.publish(rejectedOpening, rejected);
                    auto &unchanged = *failed.state();
                    unchanged.date = processing;
                    unchanged.worldNextUpdate = processing - 1;
                    const auto before = encodeSessionRecord(unchanged, rejected);
                    rejects([&] { (void)failed.prepareWorldUpdate(); });
                    (void)storage.verifyCurrent(tied.profile, rejected, *saved);
                    return encodeSessionRecord(unchanged, rejected) == before;
                }},
            });
            replay.invoke("run");
        }
        reopened.save(storage, content);
        auto stored = storage.load(tied.profile, content);
        require(stored && stored->state.worldSchedule == expectedQueue &&
                    counters(stored->state, Test::companyInternal) == expected && stored->state.randomSeed == rng,
                "Saved tied recent-hack successors or counters changed");
    }

    resetCalendar(state, date(7, 1));
    state.worldSchedule->insertPack(first, Test::basePackEvent("recent-hack-check"));
    const auto internal = Test::companyInternal;
    const auto publicHost = Test::companyPublic;
    const auto peer = "10.20.30.42";
    const auto local = "127.0.0.1";
    counters(state, internal) = {56, 20, 4};
    counters(state, publicHost) = {-1, -8, 16};
    counters(state, peer) = {INT32_MAX, 0, 0};
    counters(state, local) = {7, 8, 9};
    const auto prepare = [&](std::uint32_t now) {
        state.date = now;
        state.worldNextUpdate = now - 1;
        return session.prepareWorldUpdate();
    };
    const auto originalQueue = state.worldSchedule;
    auto equal = prepare(first);
    session.commitSecurity(equal);
    require(state.worldSchedule == originalQueue && counters(state, internal) == RecentHacks{56, 20, 4},
            "Recent-hack event ran at equality");
    auto rollover = prepare(first + 1);
    auto stale = session.prepareWorldUpdate();
    require(counters(state, internal) == RecentHacks{56, 20, 4}, "Preparing rollover changed live counters");
    session.commitSecurity(rollover);
    rejects([&] { session.commitSecurity(stale); });
    require(recentHackEvent(state).date == date(3, 8) &&
                counters(state, internal) == RecentHacks{56, 0, 20} &&
                counters(state, publicHost) == RecentHacks{0, 0, 0},
            "Rollover did not move the current period or clamp negative counters");

    counters(state, publicHost) = {40, 3, -7};
    counters(state, peer) = {INT32_MAX, 10, -8};
    const auto seed = state.randomSeed;
    auto weekly = prepare(date(3, 9));
    session.commitSecurity(weekly);
    require(recentHackEvent(state).date == date(3, 15) &&
                counters(state, internal) == RecentHacks{51, 0, 20} &&
                counters(state, publicHost) == RecentHacks{41, 3, 0} &&
                counters(state, peer) == RecentHacks{0, 10, 0} &&
                counters(state, local) == RecentHacks{7, 8, 9} && state.randomSeed == seed,
            "Weekly decay changed cadence, signed arithmetic, cohort or RNG");
    auto third = prepare(date(3, 15) + 1);
    session.commitSecurity(third);
    require(recentHackEvent(state).date == date(3, 22), "Day-15 deadline did not advance to day 22");
    auto fourth = prepare(date(3, 22) + 1);
    session.commitSecurity(fourth);
    require(recentHackEvent(state).date == date(4, 1) && counters(state, internal) == RecentHacks{41, 0, 20},
            "Day-22 deadline did not reset to the following month");
    fixture.save();
    advance(session, date(4, 1) + 1);
    checkRecentHackNews(session, "again");
    advance(session, date(4, 8) + 1);
    const auto continued = fixture.record();
    std::ofstream output(root / "recent-hacks-continued.bin", std::ios::binary);
    output.write(reinterpret_cast<const char *>(continued.data()), continued.size());

    for (const auto *name : {"recent-hacks-error", "recent-hacks-deadline-error", "recent-hacks-indexed-denied",
                            "recent-hacks-indexed-duplicate", "recent-hacks-indexed-mixed", "recent-hacks-indexed-late",
                            "recent-hacks-incomplete"}) {
        const auto broken = ContentSet::load({base, root / name}, &data);
        Fixture failure(broken, root / (std::string(name) + "-profiles"), root);
        auto &failed = *failure.session.state();
        resetCalendar(failed, date(7, 1));
        failed.worldSchedule->insertPack(first, Test::basePackEvent("recent-hack-check"));
        failed.date = date(3, 2);
        failed.worldNextUpdate = first;
        counters(failed, Test::companyPublic) = {21, 0, 16};
        counters(failed, Test::companyInternal) = std::string_view(name).starts_with("recent-hacks-indexed")
            ? RecentHacks{40, 20, 4} : RecentHacks{40, 10, 20};
        const auto before = failure.record();
        rejects([&] { (void)failure.session.prepareWorldUpdate(); });
        require(failure.record() == before, "Recent-hack failure published counters or changed the queue");
    }

    // The day of execution can differ from the day in the event's saved deadline.
    resetCalendar(state, date(7, 1));
    state.worldSchedule->insertPack(first, Test::basePackEvent("recent-hack-check"));
    counters(state, internal) = {40, 12, 20};
    auto late = prepare(date(3, 2));
    session.commitSecurity(late);
    require(recentHackEvent(state).date == date(3, 8) && counters(state, internal) == RecentHacks{35, 12, 20},
            "Late rollover used the saved date for the counter branch");
}

void checkPairedResets(const IcuData &data, const ContentSet &content, const fs::path &base, const fs::path &root,
                       const Json &expected) {
    const auto &expectedReset = expected.at("default")[0];
    constexpr auto kind = WorldEventKind::SecurityReset;
    constexpr std::uint32_t period = 28800;
    for (const auto gap : {0u, 1u}) {
        Fixture fixture(content, root / (gap ? "staggered-resets" : "tied-resets"), root, {.disabled = true});
        auto &session = fixture.session;
        auto &initial = *session.state();
        const auto due = initial.date + 100;
        const auto before = computer(initial);
        const auto seed = initial.randomSeed;
        resetCalendar(initial, due);
        initial.worldSchedule = prepareWorldSchedule(content, initial, false).worldSchedule;
        initial.worldSchedule->insertPack(due + gap, Test::basePackEvent(worldEventKindName(kind)));
        auto queue = *initial.worldSchedule;

        const SessionStorage storage(fixture.home);
        const auto reopen = [&](bool legacy = false) {
            const auto expected = *session.state();
            if (legacy) {
                for (auto &event : session.state()->worldSchedule->events) {
                    if (!isStatelessPackEvent(event, "hacker-elite", "security-reset")) continue;
                    event.kind = kind;
                    event.pack.reset();
                }
            }
            fixture.save();
            auto opening = prepareSession(storage, content, fixture.profile, {}, {}, nullptr, reader(root));
            require(opening.state()->sameWorld(expected), "Paired reset state changed across reload");
            session.publish(opening, content);
        };
        const auto advance = [&](std::uint32_t now) -> const SessionState & {
            auto &state = *session.state();
            state.date = now;
            state.worldNextUpdate = now - 1;
            auto change = session.prepareWorldUpdate();
            session.commitSecurity(change);
            return *session.state();
        };
        const auto checkReset = [&](const SessionState &state) {
            const auto &target = computer(state);
            require(state.worldSchedule == queue &&
                        state.randomSeed == expectedReset.at("seed").get<std::uint32_t>() &&
                        target.records.find(1)->fields.at("Password") == expectedReset.at("password").get<std::string>() &&
                        std::ranges::all_of(target.security.systems, &SecuritySystemState::enabled),
                    "Paired resets lost a successor or rotated the restored target twice");
        };

        reopen(true);
        const auto &equal = advance(due);
        require(equal.worldSchedule == queue && resetEvent(equal).kind == WorldEventKind::Pack &&
                    computer(equal) == before && equal.randomSeed == seed,
                "Paired resets ran at equality");
        if (gap) {
            queue.events.erase(queue.events.begin());
            queue.insertPack(due + period, Test::basePackEvent(worldEventKindName(kind)));
            checkReset(advance(due + 1));
            reopen();
            queue.events.erase(queue.events.begin());
        } else {
            queue.events.erase(queue.events.begin(), queue.events.begin() + 2);
            queue.insertPack(due + period, Test::basePackEvent(worldEventKindName(kind)));
        }
        queue.insertPack(due + gap + period, Test::basePackEvent(worldEventKindName(kind)));
        const auto &reference = advance(due + gap + 1);
        checkReset(reference);
        if (!gap) {
            const auto checkpoint = storage.load(fixture.profile, content);
            require(checkpoint.has_value(), "Tied reset checkpoint is missing");
            auto deferredQueue = queue;
            for (auto &event : std::span(deferredQueue.events).first(2)) event.date += 45;
            const auto publishReplay = [&](GameSession &replay, const ContentSet &selected) {
                auto opened = prepareSession(storage, selected, fixture.profile, {}, {}, nullptr, reader(root));
                replay.publish(opened, selected);
                replay.state()->date = due + 1;
                replay.state()->worldNextUpdate = due;
            };
            const auto saveUnchanged = [&] {
                const auto saved = storage.load(fixture.profile, content);
                return saved && saved->record == checkpoint->record;
            };
            auto selectedQueue = queue;
            for (auto &event : std::span(selectedQueue.events).first(2)) event.date = due + 9;
            const auto &custom = expected.at("recurring")[1];
            const auto matchesSweep = [&](const SessionState &state) {
                return state.randomSeed == custom.at("seed").get<std::uint32_t>() &&
                    computer(state).records.find(1)->fields.at("Password") == custom.at("password").get<std::string>();
            };
            for (const std::string_view provider : {"reset-handler-legacy", "reset-handler-defer",
                                                    "reset-handler-selected", "reset-compat-immediate",
                                                    "reset-compat-staged"}) {
                const auto selected = ContentSet::load({base, root / provider}, &data);
                GameSession replay;
                publishReplay(replay, selected);
                auto change = replay.prepareWorldUpdate();
                replay.commitSecurity(change);
                const auto &state = *replay.state();
                if (provider == "reset-handler-legacy") {
                    require(state.sameWorld(reference), "Legacy handler diverged on the saved reset tie");
                } else if (provider == "reset-handler-defer") {
                    require(state.worldSchedule == deferredQueue && computer(state) == before && state.randomSeed == seed,
                            "Deferring both resets changed the computer, RNG or queue order");
                } else {
                    require(state.worldSchedule == selectedQueue && matchesSweep(state),
                            "Handler-selected sweep or cadence diverged on the saved reset tie");
                }
                require(saveUnchanged(), "Replacement reset handler wrote the checkpoint");
            }

            const auto rename = [](WorldEvent &event, std::string_view name) {
                event.pack->owner = "org.example.flow";
                event.pack->name = name;
            };
            const auto registered = ContentSet::load({base, root / "reset-handler-registered"}, &data);
            GameSession replay;
            publishReplay(replay, registered);
            rename(replay.state()->worldSchedule->events[1], "alternate-sweep");
            auto change = replay.prepareWorldUpdate();
            replay.commitSecurity(change);
            rename(selectedQueue.events[1], "alternate-sweep");
            const auto &after = *replay.state();
            const auto restored = decodeSessionRecord(encodeSessionRecord(after, registered), fixture.profile, registered);
            const auto script = Detail::readFile(root / "security_reset_dispatch.lua", maxScriptSourceBytes);
            using enum ScriptKind;
            ScriptProgram scenario(std::string(script.begin(), script.end()), "security_reset_dispatch.lua", {
                {"sweep_matches", {}, Boolean, [&](auto) { return matchesSweep(after); }},
                {"queue_matches", {}, Boolean, [&](auto) { return after.worldSchedule == selectedQueue; }},
                {"save_round_trip", {}, Boolean, [&](auto) { return restored.sameWorld(after); }},
                {"reject_without_publication", {String}, Boolean, [&](auto args) {
                    const auto &provider = std::get<std::string>(args[0]);
                    const bool unregistered = provider == "reset-handler-registered";
                    const auto selected = unregistered ? registered : ContentSet::load({base, root / provider}, &data);
                    GameSession failed;
                    publishReplay(failed, selected);
                    auto &state = *failed.state();
                    if (unregistered) rename(state.worldSchedule->events[1], "unregistered-sweep");
                    const auto snapshot = encodeSessionRecord(state, selected);
                    rejects([&] { (void)failed.prepareWorldUpdate(); });
                    return encodeSessionRecord(state, selected) == snapshot && saveUnchanged();
                }},
                {"checkpoint_unchanged", {}, Boolean, [&](auto) { return saveUnchanged(); }},
            });
            scenario.invoke("run");
        }
        reopen();
    }
}
void runSchedule(const fs::path &dataPath,const fs::path &base,const fs::path &root,bool restart) {
    const IcuData data(dataPath);const auto content=ContentSet::load({base},&data);
    Json expected;std::ifstream(root/"schedule-expected.json")>>expected;
    const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&data);};
    const auto namedReset = ContentSet::load({root / "named-reset"}, &data);
    if(restart) {
        for(const std::string_view name : {"default", "recurring", "legacy", "named-reset"}) {
            const bool legacy = name == "legacy";
            const bool named = name == "named-reset";
            const bool custom = named || name == "recurring";
            const auto chosen = named ? namedReset : custom ? selected("recurring-new") : content;
            const auto period = named ? 9 : custom ? 17 : 28800;
            const auto home=root/(std::string("periodic-")+std::string(name)+"-saved");OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Periodic saved profile is absent");
            SessionStorage storage(home);const auto stored=storage.load(profile,chosen);require(bool(stored),"Periodic save is absent");
            auto after=stored->state;
            if(legacy) {
                require(!after.gateway.instanceId&&!after.gateway.proximity&&!after.gateway.definitionValue&&
                    !after.progress&&!after.news,"Body-18 decode fabricated later gateway, progress or news facts");
                require(std::ranges::none_of(after.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");}),
                        "Body-18 decode executed a reset rule");
                for (auto &event : after.worldSchedule->events) {
                    if (event.kind != WorldEventKind::MissionGeneration && event.kind != WorldEventKind::OfferExpiry &&
                        event.kind != WorldEventKind::LoanInterest)
                        continue;
                    event.pack = PackEvent{"hacker-elite", std::string(worldEventKindName(event.kind)), "", true};
                    event.kind = WorldEventKind::Pack;
                }
                after.worldSchedule->insertPack(after.date+28800, Test::basePackEvent("security-reset"));
                after.worldSchedule->missionDueEnabled=true;
                after.worldSchedule->insertPack(after.date+86400, Test::basePackEvent("mission-due-check"));
                for(auto &c:after.companyWorld->computers) {
                    require(!c.logs,"Body-18 inspection fabricated an access-log bank");
                    c.logs.emplace();
                }
            }
            after.worldSchedule->insertPack(nextMonth(after), Test::basePackEvent("recent-hack-check"));
            auto opening=prepareSession(storage,chosen,profile,{}, {},nullptr,reader(root));GameSession session;session.publish(opening,chosen);
            require(encodeSessionRecord(*session.state(),chosen)==encodeSessionRecord(after,chosen),"Restore reseeded a known event or changed banks/RNG");
            const auto event=resetEvent(*session.state());session.state()->date=event.date+1;session.state()->worldNextUpdate=event.date;
            const auto &result=expected.at(custom?"recurring":"default")[legacy?0:3];
            auto change=session.prepareWorldUpdate();
            require(computer(change.state()).records.find(1)->fields.at("Password")==result.at("password").get<std::string>()&&
                        change.state().randomSeed==result.at("seed").get<std::uint32_t>()&&resetEvent(change.state()).date==event.date + period,
                    "Fresh process did not continue saved RNG/deadline through the active provider");
            session.commitSecurity(change);
            require(session.state()->generation==stored->state.generation,"Periodic continuation saved implicitly");
        }
        std::cout<<"Known and body-18 missing reset phases restored without writes; active-rule fresh-process consequences passed\n";return;
    }
    for(const std::string_view name : {"default", "recurring", "named-reset"}) {
        const bool named = name == "named-reset";
        const bool custom = named || name == "recurring";
        const auto chosen = named ? namedReset : custom ? selected("recurring") : content;
        Fixture f(chosen,root/(std::string("periodic-")+std::string(name)+"-saved"),root);auto &s=f.session;
        auto seed=*s.state();seed.worldSchedule.reset();seed.loanInterestNext=seed.date;
        const auto initial=prepareWorldSchedule(chosen,seed,true);
        require(initial.randomSeed==seed.randomSeed&&initial.companyWorld==seed.companyWorld&&
                    resetEvent(initial).date==seed.date+(custom?3:0),"Selected initial reset phase mutated banks/RNG or ignored Lua");
        if(!custom) require(initial.worldSchedule->events==std::vector<WorldEvent>{
            {.kind = WorldEventKind::Pack, .date = seed.date, .sequence = 1,
             .pack = PackEvent{"hacker-elite", "mission-generation", "", true}},
            {.kind = WorldEventKind::Pack, .date = seed.date, .sequence = 2,
             .pack = PackEvent{"hacker-elite", "security-reset", "", true}},
            {.kind = WorldEventKind::Pack, .date = seed.date, .sequence = 3,
             .pack = PackEvent{"hacker-elite", "mission-due-check", "", true}},
            {.kind = WorldEventKind::Pack, .date = seed.date, .sequence = 5,
             .pack = PackEvent{"hacker-elite", "offer-expiry", "", true}},
            {.kind = WorldEventKind::Pack, .date = seed.date, .sequence = 6,
             .pack = PackEvent{"hacker-elite", "loan-interest", "", true}},
            {.kind = WorldEventKind::Pack, .date = nextMonth(seed), .sequence = 4,
             .pack = PackEvent{"hacker-elite", "recent-hack-check", "", true}}},"Native supported opening order differs");
        auto missing=*s.state();std::erase_if(missing.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");});
        const auto sequence=missing.worldSchedule->nextSequence;const auto added=prepareWorldSchedule(chosen,missing,false);
        require(resetEvent(added).date==missing.date+(custom?9:28800)&&resetEvent(added).sequence==sequence&&
                    added.randomSeed==missing.randomSeed&&added.companyWorld==missing.companyWorld,
                "Missing-event migration ran a sweep or reseeded existing fields");
        const auto broken=selected("module");
        require(prepareWorldSchedule(broken,initial,false).worldSchedule==initial.worldSchedule,"Known reset phase activated a broken replacement");
        const auto first=s.state()->date+100;resetCalendar(*s.state(),first);
        const auto *bank=&computer(*s.state()).records;const auto period=custom?9u:28800u;
        for(unsigned i=0;i<3;++i) {
            quietConnection(s,chosen);const std::array<std::size_t,2> indices{0,2};
            auto disable=s.prepareSystemDisable({indices,false});s.commitSecurity(disable);
            const auto deadline=resetEvent(*s.state()).date;
            s.state()->date=deadline;s.state()->worldNextUpdate=deadline-1;
            const auto beforeBank=computer(*s.state()).records;const auto rng=s.state()->randomSeed;const auto queue=s.state()->worldSchedule;
            auto equal=s.prepareWorldUpdate();s.commitSecurity(equal);
            require(computer(*s.state()).records==beforeBank&&s.state()->randomSeed==rng&&s.state()->worldSchedule==queue,
                    "Equality executed the reset event");
            s.state()->date=deadline+1;auto gated=s.prepareWorldUpdate();
            require(!gated.dispatchesWorld()&&gated.state().randomSeed==rng,"Reset bypassed the shared world gate");s.commitSecurity(gated);
            s.state()->date=deadline+3;const auto original=f.record();auto discarded=s.prepareWorldUpdate();auto change=s.prepareWorldUpdate();
            const auto &value=expected.at(custom ? "recurring" : "default")[i];
            require(change.dispatchesWorld()&&f.record()==original&&change.state().randomSeed==value.at("seed").get<std::uint32_t>()&&
                        computer(change.state()).records.find(1)->fields.at("Password")==value.at("password").get<std::string>()&&
                        resetEvent(change.state()).date==deadline+period,
                    "Periodic reset/cadence/RNG candidate differs: "+std::string(name)+" at "+std::to_string(i));
            auto expectedWorld=*s.state();computer(expectedWorld).records.setField(1,"Password",value.at("password").get<std::string>());
            for(auto &system:computer(expectedWorld).security.systems)system.enabled=true;
            expectedWorld.randomSeed=value.at("seed").get<std::uint32_t>();expectedWorld.worldNextUpdate=deadline+5;
            const auto oldSequence=expectedWorld.worldSchedule->nextSequence;
            std::erase_if(expectedWorld.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");});
            expectedWorld.worldSchedule->insertPack(deadline+period, Test::basePackEvent("security-reset"));
            require(resetEvent(change.state()).sequence==oldSequence&&encodeSessionRecord(change.state(),chosen)==encodeSessionRecord(expectedWorld,chosen),
                    "Periodic publication changed unrelated records, queue order or sequence");
            s.commitSecurity(change);rejects([&]{s.commitSecurity(discarded);});
            require(&computer(*s.state()).records==bank&&s.security()&&!s.security()->progress.tracing&&
                        s.securityComputer()->systems[0].enabled,"Periodic publication detached bank or retained stale descriptions");
        }
        const std::array<std::size_t,2> indices{0,2};auto disable=s.prepareSystemDisable({indices,false});s.commitSecurity(disable);
        auto home=s.prepareConnection({"127.0.0.1"},false,chosen);s.commitConnection(home);f.save();
    }
    {
        Fixture f(content,root/"periodic-legacy-saved",root,{.disabled=true});auto &state=*f.session.state();
        resetCalendar(state,state.date+100);std::erase_if(state.worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");});f.save();
    }
    for(const auto name:{"default","recurring"}) {
        const bool custom=std::string_view(name)=="recurring";const auto chosen=custom?selected("recurring"):ContentSet::load({base},&data);
        Fixture f(chosen,root/(std::string("jump-")+name),root,{.disabled=true});auto &s=f.session;
        const auto first=s.state()->date+100;resetCalendar(*s.state(),first);s.state()->date=first+10*(custom?9:28800);
        auto change=s.prepareWorldUpdate();
        require(resetEvent(change.state()).date==first+2*(custom?9:28800)&&change.state().randomSeed==expected.at(name)[custom?1:0].at("seed").get<std::uint32_t>(),
                "Large jump exceeded two passes, used frame-time cadence or rerolled an enabled default computer");s.commitSecurity(change);
    }
    for(const auto name:{"reset-error","cadence-error","later-error"}) {
        const auto chosen=selected(name);Fixture f(chosen,root/(std::string("periodic-")+name),root,{.disabled=true});
        auto &s=f.session;const auto first=s.state()->date+1;resetCalendar(*s.state(),first);
        if(std::string_view(name)=="later-error") {
            std::erase_if(s.state()->worldSchedule->events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "offer-expiry");});
            s.state()->worldSchedule->insertPack(first, Test::basePackEvent("offer-expiry"));
        }
        s.state()->date=first+1;const auto original=f.record();rejects([&]{s.prepareWorldUpdate();});
        require(f.record()==original,"Failed sweep/cadence/later recipient published partial bank/RNG/queue state");
    }
    checkPairedResets(data, content, base, root, expected);
    std::cout<<"Initial/missing/known phases, strict gate/order, repeated and paired resets, bounded jumps and rollback passed\n";
}
void run(const fs::path &dataPath,const fs::path &base,const fs::path &root,bool restart) {
    const IcuData data(dataPath);const auto content=ContentSet::load({base},&data);
    Json expected;std::ifstream(root/"expected.json")>>expected;
    const auto selected=[&](const char *name){return ContentSet::load({base,root/name},&data);};
    if(restart) {
        const auto broken=selected("module");
        for(const auto name:{"default","custom","social","paths"}) {
            const auto home=root/(std::string(name)+"-saved");OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Saved reset profile is absent");
            SessionStorage storage(home);const auto stored=storage.load(profile,broken);require(bool(stored),"Saved reset state is absent");
            auto opening=prepareSession(storage,broken,profile,{}, {},nullptr,reader(root));GameSession session;session.publish(opening,broken);
            auto restored=stored->state;restored.route={"127.0.0.1"};restored.connected=false;
            require(session.state()->companyWorld==stored->state.companyWorld && session.state()->randomSeed==stored->state.randomSeed &&
                    encodeSessionRecord(*session.state(),broken)==encodeSessionRecord(restored,broken)&&
                    !session.remotePrincipal()&&!session.security(),"Reset restore changed the complete normalized record or retained access");
            auto connection=session.prepareConnection({"127.0.0.1",Test::companyInternal},true,broken);session.commitConnection(connection);
            const auto &c=computer(*session.state());
            const auto code=c.records.find(std::string_view(name)=="custom"?2:1)->fields.at("Password");
            auto login=session.prepareAuthentication(std::string_view(name)=="custom"?"reader":"admin",code);
            require(bool(login),"Restored authentication did not use saved reset credentials");
            require(!session.prepareAuthentication(std::string_view(name)=="custom"?"reader":"admin",
                        std::string_view(name)=="custom"?"read-code":"ordinary-private-key"),"Stale saved credential still authenticates");
        }
        std::cout<<"Fresh processes retained reset banks/flags/RNG and stale codes without reset activation or writes\n";return;
    }
    for(const auto name:{"default","social","paths"}) {
        const bool social=std::string_view(name)=="social";const auto chosen=std::string_view(name)=="paths"?selected("paths"):ContentSet::load({base},&data);
        Fixture f(chosen,root/(std::string(name)+"-saved"),root,{.social=social});f.connect();f.login();f.disable();
        auto &s=f.session;const auto codes=s.state()->codes;const auto before=f.record();auto after=*s.state();
        expectedReset(after,expected.at(name),social);
        auto *bank=&computer(*s.state()).records;auto *host=s.state()->findHost(Test::companyInternal);
        const auto *files=&*host->files;auto *canonical=&computer(*s.state());const auto epoch=s.remoteAccessEpoch();
        auto login=s.prepareAuthentication("reader","read-code");require(bool(login),"Cannot prepare old grant");
        auto field=std::make_shared<Field>();auto window=std::make_shared<Window>();
        const auto task=s.runInstalledSoftware("Password_Breaker",1,chosen,"en");require(bool(task),"Password task unavailable");
        s.attachPasswordBreaker(*task,window);auto target=s.openUserIdPasswordTarget(field);
        auto discarded=s.prepareSecurityReset();auto change=s.prepareSecurityReset();
        require(f.record()==before && encodeSessionRecord(change.state(),chosen)==encodeSessionRecord(after,chosen),"Reset preview mutated live state or mismatched independent fields/RNG");
        f.save();const auto saved=SessionStorage(f.home).load(f.profile,chosen)->record;const auto generation=s.state()->generation;
        s.commitSecurity(change);after.generation=generation;
        require(f.record()==encodeSessionRecord(after,chosen) && computer(*s.state()).records.find(5)->fields.at("Extra")=="Preserve é\r\n" &&
                    &computer(*s.state())==canonical && &computer(*s.state()).records==bank && s.state()->findHost(Test::companyInternal)==host &&
                    &*host->files==files && s.state()->codes==codes && !s.remotePrincipal() && s.remoteAccessEpoch()>epoch,
                "Reset publication detached banks/IDs/data, changed codes or retained stale target access");
        require(SessionStorage(f.home).load(f.profile,chosen)->record==saved,"Reset committed an implicit save");
        rejects([&]{s.commitAuthentication(*login);});rejects([&]{s.commitSecurity(discarded);});
        rejects([&]{s.targetPasswordBreaker(*task,target,"reader");});
        f.login("admin",password(expected.at(name)));f.save();
    }
    {
        const auto custom=selected("custom");Fixture f(custom,root/"custom-saved",root,{.resources=false});f.connect();f.login();f.disable();
        auto after=*f.session.state();computer(after).records.setField(2,"Password","Lua reset β");computer(after).security.systems[1].enabled=true;
        SessionRandom random(after.randomSeed);(void)random.draw(7,7);after.randomSeed=random.state();
        auto change=f.session.prepareSecurityReset();f.session.commitSecurity(change);
        require(f.record()==encodeSessionRecord(after,custom),"Custom reset fell back to native accounts, enabled systems or RNG");f.save();
    }
    {
        Fixture f(content,root/"disconnect",root);f.connect();f.login();
        require(!f.session.security()->progress.tracing,"Reader unexpectedly started a trace");
        auto after=*f.session.state();expectedReset(after,expected.at("default"));after.route={"127.0.0.1"};after.connected=false;
        computer(after).logs->append({after.date,"127.0.0.1","PLAYER",3,0,{}});
        const auto before=f.record();auto change=f.session.prepareConnection({"127.0.0.1"},false,content);
        require(change.lostLogins()==std::vector<std::string>{Test::companyInternal} && f.record()==before && change.state() &&
                    encodeSessionRecord(*change.state(),content)==encodeSessionRecord(after,content),"Inactive-trace disconnect reset order/preview differs");
        f.session.commitConnection(change);require(f.record()==encodeSessionRecord(after,content),"Disconnect did not publish bank/RNG/route together");
        f.connect();rejects([&]{f.login("admin","ordinary-private-key");});f.login("admin",password(expected.at("default")));
    }
    {
        Fixture f(content,root/"handoff",root);f.connect();f.login();
        auto change=f.session.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);
        require(change.state()->randomSeed==expected.at("default").at("after").get<std::uint32_t>(),"Redial omitted old-connection reset");
        f.session.commitConnection(change);require(!f.session.security()->progress.tracing && !f.session.remotePrincipal(),"Redial used stale flags or grant");
        f.login("admin",password(expected.at("default")));
    }
    {
        Fixture f(content,root/"caught",root);f.connect();f.login();f.disable(true);f.session.state()->date+=1;
        auto change=f.session.prepareWorldUpdate();
        require(change.caught()&&!change.state().connected && change.state().randomSeed==expected.at("caught").at("after").get<std::uint32_t>() &&
                    computer(change.state()).records.find(1)->fields.at("Password")==password(expected.at("caught")),"Caught reset used cleared cursor or wrong trace/password RNG order");
        f.session.commitSecurity(change);require(!f.session.security()&&!f.session.remotePrincipal(),"Caught reset retained connection/access");
    }
    {
        Fixture f(content,root/"logoff",root);f.connect();f.login();const auto original=f.record();
        fs::create_directory(f.home/"Agent.state1");
        rejects([&]{f.session.logoff(SessionStorage(f.home),content);});
        require(f.record()==original&&f.session.remotePrincipal(),"Failed logoff published reset or revoked access");
        fs::remove(f.home/"Agent.state1");f.session.logoff(SessionStorage(f.home),content);
        const auto saved=SessionStorage(f.home).load(f.profile,content);
        require(!f.session.state()&&saved&&!saved->state.connected&&saved->state.randomSeed==expected.at("default").at("after").get<std::uint32_t>()&&
                    computer(saved->state).records.find(1)->fields.at("Password")==password(expected.at("default")),
                "Logoff did not save the reset before retiring session ownership");
    }
    {
        Fixture f(content,root/"unrelated",root,{.disabled=true});
        f.connect({"127.0.0.1",Test::companyPublic});f.login("reader","public-code");
        const auto epoch=f.session.remoteAccessEpoch();auto change=f.session.prepareSecurityReset();f.session.commitSecurity(change);
        require(f.session.remotePrincipal()&&f.session.remoteAccessEpoch()==epoch,"Unrelated credential changes revoked a valid target grant");
    }
    {
        Fixture f(content,root/"active-password",root);f.connect();f.login();f.disable();auto &s=f.session;
        const auto task=s.runInstalledSoftware("Password_Breaker",1,content,"en");require(bool(task),"Password fixture tool unavailable");
        auto window=std::make_shared<Window>();auto field=std::make_shared<Field>();
        s.attachPasswordBreaker(*task,window);auto target=s.openUserIdPasswordTarget(field);
        require(s.targetPasswordBreaker(*task,target,"admin")&&s.passwordBreaker(*task)->targeted,"Cannot start old credential work");
        auto reset=s.prepareSecurityReset();s.commitSecurity(reset);const auto codes=s.state()->codes;const auto seed=s.state()->randomSeed;
        s.state()->speed=1;s.updateTasks([]{return 0u;});s.updateTasks([]{return 1000u;});
        require(!s.passwordBreaker(*task)&&s.state()->codes==codes&&s.state()->randomSeed==seed,
                "Old credential work survived reset or published codes/RNG");
    }
    {
        const auto bypass=selected("bypass");Fixture f(bypass,root/"transient-bypass",root);f.connect();f.disable();
        require(f.session.securityComputer()->systems[2].bypassed,"Transient bypass fixture was absent");
        auto change=f.session.prepareSecurityReset();f.session.commitSecurity(change);
        require(f.session.securityComputer()->systems[2].bypassed&&!computer(*f.session.state()).security.systems[2].bypassed&&
                    computer(*f.session.state()).security.systems[2].enabled,"Reset cleared transient bypass or saved it canonically");
    }
    {
        Fixture f(content,root/"multiple-banks",root,{.disabled=true,.peer=true});f.connect();auto &s=f.session;
        auto after=*s.state();auto &main=computer(after);auto &peer=after.companyWorld->computers[2];
        main.records.setField(1,"Password",password(expected.at("multiple")));
        peer.records.setField(1,"Password",password(expected.at("multiple"),1));
        for(auto *c:{&main,&peer})for(auto &system:c->security.systems)system.enabled=true;
        after.randomSeed=expected.at("multiple").at("after").get<std::uint32_t>();
        const auto *first=&computer(*s.state()).records,*second=&s.state()->companyWorld->computers[2].records;
        auto change=s.prepareSecurityReset();s.commitSecurity(change);
        require(f.record()==encodeSessionRecord(after,content) && &computer(*s.state()).records==first &&
                    &s.state()->companyWorld->computers[2].records==second,"Multiple bank/tree-order resets lost atomicity, IDs or RNG order");
    }
    Fixture guarded(content,root/"guards",root);guarded.connect();guarded.login();guarded.disable();auto &s=guarded.session;
    for(const auto &mutate:std::vector<std::function<void(SessionState &)>>{
        [](auto &v){++v.date;},[](auto &v){++v.account.balance;},[](auto &v) {
            SessionRandom advanced(v.randomSeed);
            advanced.draw(0, 0);
            v.randomSeed = advanced.state();
        },
        [](auto &v){computer(v).records.setField(5,"Extra","stale");},[](auto &v){v.codes.clear();},
        [](auto &v){computer(v).security.systems[0].level++;}}) {
        const auto before=*s.state();auto change=s.prepareSecurityReset();mutate(*s.state());const auto altered=guarded.record();
        rejects([&]{s.commitSecurity(change);});require(guarded.record()==altered,"Stale reset published partial state");*s.state()=before;
    }
    auto token=std::make_shared<std::atomic_bool>(false);auto cancelled=s.prepareSecurityReset(token);const auto before=guarded.record();
    token->store(true);rejects([&]{s.commitSecurity(cancelled);});token->store(false);rejects([&]{s.commitSecurity(cancelled);});
    require(guarded.record()==before,"Cancelled reset published credentials/RNG");
    Fixture foreign(content,root/"foreign",root);auto change=s.prepareSecurityReset();rejects([&]{foreign.session.commitSecurity(change);});
    auto moved=std::move(change);rejects([&]{s.commitSecurity(change);});s.commitSecurity(moved);rejects([&]{s.commitSecurity(moved);});
    auto retired=s.prepareSecurityReset();s.reset();rejects([&]{s.commitSecurity(retired);});
    for(const auto name:{"reset-error","describe-error","describe-shape","describe-meta"}) {
        const auto bad=selected(name);Fixture f(bad,root/(std::string(name)+"-profile"),root);f.connect();f.login();f.disable();
        const auto original=f.record();rejects([&]{f.session.prepareSecurityReset();});require(f.record()==original,"Failed reset published partial world/RNG");
    }
    Fixture absent(content,root/"absent-source",root,{.resources=false});absent.connect();
    const auto original=absent.record();rejects([&]{absent.session.prepareConnection({"127.0.0.1"},false,content);});
    require(absent.record()==original&&absent.session.security(),"Missing runtime source tore down connection or published partial reset");
    std::cout<<"Default/custom reset publication, exposed disconnect/redial/caught paths, authority/bank identity and rollback guards passed\n";
}
void queryConsole(const fs::path &dataPath,const fs::path &base,const fs::path &root) {
    const IcuData data(dataPath);Json cases;std::ifstream(root/"console-queries.json")>>cases;
    const auto defaults=ContentSet::load({base},&data);Json results=Json::array();
    for(const auto &c:cases) {
        try {
            std::optional<ContentSet> custom;
            if(c.contains("provider"))custom.emplace(ContentSet::load({base,root/c["provider"].get<std::string>()},&data));
            const auto &content=custom?*custom:defaults;
            auto cancelled=std::make_shared<std::atomic_bool>(c.value("cancelled",false));
            ConsoleRule rule(content,cancelled);
            FileBank files(20);if(!c.value("empty",false))require(bool(files.insert({"Fixture data",1,2,0,0,1.0f,0})),"Cannot populate console file bank");
            const AccessLog entry{42,"Relay","PLAYER",1,2,{std::string("Private evidence"),{}, {}}};
            AccessLogBank logs=AccessLogBank::restore({{entry,entry},{{},entry},{entry,entry}});
            if(c.value("full_bank",false))while(logs.entries().size()<AccessLogBank::maxSlots)logs.append(entry);
            const auto beforeFiles=files;const auto beforeLogs=logs;
            std::vector<SecuritySystemState> systems;
            for(const auto &v:c.value("systems",Json::array()))systems.push_back({v[0].get<std::int32_t>(),1,v[1].get<bool>(),v[2].get<bool>()});
            const auto request=ConsoleRequest{static_cast<ConsoleAction>(c.at("action").get<int>()),static_cast<ConsoleDirectory>(c.value("directory",0)),c.value("deleted",false)};
            const auto result=rule.prepare({systems,c.value("files_known",true)?&files:nullptr,c.value("logs_known",true)?&logs:nullptr,100},request);
            require(files==beforeFiles&&logs==beforeLogs,"Console query changed borrowed input");
            Json value{{"outcome",int(result.outcome)},{"files",result.files.has_value()},{"logs",result.logs.has_value()},{"stopped",result.stopped}};
            if(result.files)require(result.files->formatted() && std::ranges::none_of(result.files->entries(),[](const auto &f){return f.has_value();}),"Invalid console formatted result");
            if(result.logs)for(std::size_t i=0;i<logs.entries().size();++i) {
                require(result.logs->entries()[i].original==logs.entries()[i].original,"Query destroyed original evidence");
                if(logs.entries()[i].visible && !c.contains("provider"))require(result.logs->entries()[i].visible==AccessLog{100,"Unknown"," ",-1,0,{}},"Default query changed native sentinel");
                else if(!logs.entries()[i].visible)require(!result.logs->entries()[i].visible,"Console filled a log hole");
            }
            results.push_back(std::move(value));
        } catch(const std::exception &e) {
            require(std::string_view(e.what()).find("console-private-marker")==std::string_view::npos,"Console leaked private diagnostics");
            results.push_back({{"error",true}});
        }
    }
    std::cout<<results.dump()<<'\n';
}
void runConsole(const fs::path &dataPath,const fs::path &base,const fs::path &root) {
    const IcuData data(dataPath); const auto content=ContentSet::load({base},&data);
    Fixture f(content,root/"console-profile",root,{.revelationVersion=0.0f});
    f.connect(); f.login("admin","ordinary-private-key");
    auto &s=f.session;
    const auto initial=f.record();
    auto opened=s.prepareConsole({ConsoleAction::Enter});
    require(opened.outcome()==ConsoleOutcome::Opened && f.record()==initial,"Console entry published before commit");
    const auto logCount=computer(*s.state()).logs->entries().size();
    s.commitConsole(opened);
    const auto &entry=computer(*s.state()).logs->entries().back();
    require(computer(*s.state()).logs->entries().size()==logCount+1 && entry.visible==entry.original &&
        entry.visible->data[0]=="Accessed console" && entry.visible->source=="127.0.0.1" &&
        entry.visible->owner=="PLAYER" && entry.visible->type==1 && entry.visible->suspicious==0,
        "Console entry lost native paired evidence");
    auto denied=s.prepareConsole({ConsoleAction::Delete,ConsoleDirectory::System});
    require(denied.outcome()==ConsoleOutcome::Proxy,"Live Proxy did not deny console deletion"); s.commitConsole(denied);
    f.disable();
    auto ready=s.prepareConsole({ConsoleAction::Delete,ConsoleDirectory::System});
    require(ready.outcome()==ConsoleOutcome::Ready,"Populated SYS unexpectedly requested a data-bank format");s.commitConsole(ready);
    const auto beforeErase=f.record(); auto erased=s.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::User});
    require(erased.state().findHost(Test::companyInternal)->files->formatted() && f.record()==beforeErase,
        "Console format was not private");
    const auto *bank=&*s.state()->findHost(Test::companyInternal)->files;
    s.commitConsole(erased);
    require(&*s.state()->findHost(Test::companyInternal)->files==bank && bank->formatted() &&
        std::ranges::none_of(bank->entries(),[](const auto &v){return v.has_value();}),"Console format lost bank identity or contents");
    auto empty=s.prepareConsole({ConsoleAction::Delete,ConsoleDirectory::System});
    require(empty.outcome()==ConsoleOutcome::ReadyFormat,"Empty SYS did not request native data-bank formatting");s.commitConsole(empty);
    const auto oldLogs=*computer(*s.state()).logs;
    auto logs=s.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::Logs});s.commitConsole(logs);
    const auto &newLogs=computer(*s.state()).logs->entries();
    for(std::size_t i=0;i<newLogs.size();++i) {
        require(newLogs[i].original==oldLogs.entries()[i].original,"Console rewrote recoverable original evidence");
        if(oldLogs.entries()[i].visible)require(newLogs[i].visible==AccessLog{s.state()->date,"Unknown"," ",-1,0,{}},"Console sentinel changed");
    }
    const auto beforeReboot=f.record();auto reboot=s.prepareConsole({ConsoleAction::Shutdown});
    require(reboot.outcome()==ConsoleOutcome::Reboot && computer(reboot.state()).running,"Intact SYS shutdown stopped host");
    s.commitConsole(reboot);require(f.record()==beforeReboot,"Reboot changed durable world state");
    const auto access=s.remoteAccessEpoch(); const auto principal=*s.remotePrincipal();
    auto stopped=s.prepareConsole({ConsoleAction::Shutdown,ConsoleDirectory::System,true});
    require(stopped.outcome()==ConsoleOutcome::KernelMissing && !computer(stopped.state()).running && computer(*s.state()).running,
        "Kernel-missing shutdown was not private");s.commitConsole(stopped);
    require(!computer(*s.state()).running && s.remoteAccessEpoch()==access && *s.remotePrincipal()==principal && s.security(),
        "Shutdown lost pre-disconnect authority or running state");
    f.save();const auto loaded=SessionStorage(f.home).load(f.profile,content);
    require(loaded && !computer(loaded->state).running && loaded->state.findHost(Test::companyInternal)->files->formatted() &&
        computer(loaded->state).logs==computer(*s.state()).logs,"Console facts did not survive save/reload");
    Fixture guarded(content,root/"console-guards",root);guarded.connect();guarded.login("admin","ordinary-private-key");guarded.disable();
    auto &g=guarded.session;
    auto stale=g.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::User});++g.state()->date;const auto changed=guarded.record();
    rejects([&]{g.commitConsole(stale);});require(guarded.record()==changed,"Stale console format published");
    auto token=std::make_shared<std::atomic_bool>(false);
    auto cancelled=g.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::Logs},token);token->store(true);
    rejects([&]{g.commitConsole(cancelled);});token->store(false);rejects([&]{g.commitConsole(cancelled);});
    require(guarded.record()==changed,"Cancelled console log erasure published");
    auto once=g.prepareConsole({ConsoleAction::Shutdown});auto moved=std::move(once);
    rejects([&]{g.commitConsole(once);});g.commitConsole(moved);rejects([&]{g.commitConsole(moved);});
    auto retired=g.prepareConsole({ConsoleAction::Shutdown});g.reset();rejects([&]{g.commitConsole(retired);});
    const auto custom=ContentSet::load({base,root/"console-changed"},&data);
    Fixture selected(custom,root/"console-selected",root);selected.connect();selected.login("admin","ordinary-private-key");
    auto replacement=selected.session.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::Logs});
    const auto original=computer(*selected.session.state()).logs->entries()[0].original;
    selected.session.commitConsole(replacement);
    const auto &rewritten=computer(*selected.session.state()).logs->entries()[0];
    require(rewritten.visible->source=="Selected" && rewritten.visible->owner=="Custom" && rewritten.visible->type==7 &&
        rewritten.visible->suspicious==9 && rewritten.original==original,"Live selected console policy was bypassed");
    auto customStop=selected.session.prepareConsole({ConsoleAction::Shutdown});
    require(customStop.outcome()==ConsoleOutcome::KernelMissing,"Selected shutdown did not replace intact-SYS decision");
    selected.session.commitConsole(customStop);require(!computer(*selected.session.state()).running,"Custom stop was not published");
    const auto late=ContentSet::load({base,root/"console-late"},&data);
    Fixture failure(late,root/"console-failure",root);failure.connect();failure.login("admin","ordinary-private-key");
    const auto unchanged=failure.record();
    rejects([&]{failure.session.prepareConsole({ConsoleAction::Erase,ConsoleDirectory::User});});
    require(failure.record()==unchanged,"Late console provider failure published staged format");
    rejects([&]{failure.session.prepareConsole({ConsoleAction::Shutdown});});
    require(failure.record()==unchanged,"Retired console provider published stop");
    const auto legacyLogs=ContentSet::load({base,root/"console-logs-legacy"},&data);
    Fixture legacy(legacyLogs,root/"console-legacy",root);legacy.connect();legacy.login("admin","ordinary-private-key");
    const auto oldWriter=legacy.record();rejects([&]{legacy.session.prepareConsole({ConsoleAction::Enter});});
    require(legacy.record()==oldWriter,"Unavailable console log writer fell back or changed live state");
    auto retained=legacy.session.prepareConsole({ConsoleAction::Shutdown});legacy.session.commitConsole(retained);
    Fixture limited(content,root/"console-limited",root);limited.connect();limited.login();
    const auto deniedRecord=limited.record();rejects([&]{limited.session.prepareConsole({ConsoleAction::Enter});});
    require(limited.record()==deniedRecord,"Unauthorized console entry wrote evidence");
    std::cout<<"Console private effects, evidence, authority, saves and publication guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        const auto mode=argc==5?fs::path(argv[4]).string():std::string{};
        if(mode=="console-query")queryConsole(argv[1],argv[2],argv[3]);
        else if(mode=="console")runConsole(argv[1],argv[2],argv[3]);
        else if(mode=="recovery-query")queryRecoveryNews(argv[1],argv[2],argv[3]);
        else if(mode=="recovery-live"||mode=="recovery-logged"||mode=="recovery-restart")runRecovery(argv[1],argv[2],argv[3],mode=="recovery-restart",mode=="recovery-logged");
        else if (mode == "scene-launch") runSceneLaunch(argv[1], argv[2], argv[3]);
        else if (mode == "plot-cleanup" || mode == "plot-cleanup-restart")
            runPlotCleanup(argv[1], argv[2], argv[3], mode == "plot-cleanup-restart");
        else if(mode=="deletion-query")queryDeletionNews(argv[1],argv[2],argv[3]);
        else if(mode=="deletion-live"||mode=="deletion-logged"||mode=="deletion-restart")runDeletionNews(argv[1],argv[2],argv[3],mode=="deletion-restart",mode=="deletion-logged");
        else if(mode=="breach"||mode=="breach-logged"||mode=="breach-restart")runBreach(argv[1],argv[2],argv[3],mode=="breach-restart",mode=="breach-logged");
        else if(mode=="schedule"||mode=="schedule-restart")runSchedule(argv[1],argv[2],argv[3],mode=="schedule-restart");
        else if (mode == "recent-hacks" || mode == "recent-hacks-restart" || mode == "recent-hacks-source-edit")
            runRecentHacks(argv[1], argv[2], argv[3], mode != "recent-hacks", mode == "recent-hacks-source-edit");
        else run(argv[1],argv[2],argv[3],argc==5);
        return 0;
    }
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
