// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "company_world_fixture.h"
#include "game/access_codes.h"
#include "game/game_session.h"
#include "game/security_disable.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <atomic>
#include <functional>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Stage=SecurityDisableStage;
using Outcome=SecurityDisableOutcome;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
template<class F> void rejects(F operation,std::source_location at=std::source_location::current()) {
    try{operation();}
    catch(const std::exception &e){
        require(std::string_view(e.what()).find("system-private-marker")==std::string_view::npos,
                "System preparation exposed private script errors");return;
    }
    throw std::runtime_error("Expected system rejection at line "+std::to_string(at.line()));
}
SessionComputer &computer(SessionState &state) {
    return *std::ranges::find(state.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
}
const SessionComputer &computer(const SessionState &state){return *state.findComputer(Test::companyInternal);}
void verify(const SessionState &state,std::string_view kind) {
    const auto &value=computer(state);
    require(state.socialSecurity && state.socialSecurity->host==Test::companyInternal &&
                value.records.entries().size()==6 && value.records.nextId()==7 &&
                value.records.find(6)->fields.at("Extra")=="Preserve é\r\n" &&
                value.records.find(5)->fields.at("Password")=="rw",
            "System publication changed role, raw records, credentials, IDs or bank order");
    for(std::size_t i=0;i<value.security.systems.size();++i) {
        const bool disabled=kind=="custom" ? i==3 : kind=="bypass" ? i==0||i==1||i==4 : i==0||i==4;
        require(value.security.systems[i].enabled!=disabled && !value.security.systems[i].bypassed,
                "Saved default/custom partial system flags differ");
    }
}
struct Fixture {
    const ContentSet &content;fs::path home;OnboardingProfile profile;GameSession session;
    Fixture(const ContentSet &selected,fs::path path,bool monitor=true)
        :content(selected),home(std::move(path)),profile{{"Agent","system-owner-private-key"},{3,true},
          OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)} {
        fs::create_directory(home);OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create system profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addCompanyWorld(state);
        computer(state).security={0,15,1,{{1,1},{1,3},{monitor?4:2,1},{8,2},{1,1},{1,2}}};
        computer(state).records.append({{"Name","readwrite"},{"Password","rw"},{"Security","2"}});
        computer(state).records.append({{"Name","Data Person"},{"Extra","Preserve é\r\n"},{"Social Security","123"}});
        state.socialSecurity=SessionSocialSecurity{Test::companyInternal};
        state.codes.push_back({Test::companyInternal,userIdAccessCode("readwrite","rw")});
        // Flag publication needs captured computers, not new-world mission factories.
        SessionStorage storage(home);storage.save(state,content);
        auto opening=prepareSession(storage,content,profile,{});
        session.publish(opening,content);session.state()->bootComplete=true;
        // Keep periodic resets outside this flag-only transaction scenario.
        auto &schedule=*session.state()->worldSchedule;
        std::erase_if(schedule.events,[](const auto &e){return isStatelessPackEvent(e, "hacker-elite", "security-reset");});
        schedule.insertPack(session.state()->date+86400, Test::basePackEvent("security-reset"));
    }
    void connect(std::string target=Test::companyInternal) {
        auto change=session.prepareConnection({"127.0.0.1","234.773.0.666",Test::companyPublic,std::move(target)},true,content);
        session.commitConnection(change);
    }
    void login() {
        auto value=session.prepareAuthentication("readwrite","rw");require(bool(value),"System account login failed");
        session.commitAuthentication(*value);
    }
    auto record()const{return encodeSessionRecord(*session.state(),content);}
    auto command(const std::vector<std::size_t> &indices={},bool trace=false,ScriptCancellation token={}) {
        return session.prepareSystemDisable({.systems=indices,.trace=trace},std::move(token));
    }
    void save(){session.save(SessionStorage(home),content);}
};
void run(const fs::path &data,const fs::path &base,const fs::path &root,bool restart) {
    IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    if(restart) {
        const auto changed=selected("module");
        for(const auto kind:{"default","custom","bypass"}) {
            const auto home=root/(std::string(kind)+"-saved");OnboardingProfile profile;
            require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Saved system profile is absent");
            SessionStorage storage(home);const auto saved=storage.load(profile,changed);require(bool(saved),"Saved system world is absent");
            verify(saved->state,kind);
            auto opening=prepareSession(storage,changed,profile,{});GameSession game;game.publish(opening,changed);
            verify(*game.state(),kind);require(game.state()->randomSeed==saved->state.randomSeed &&
                !game.remotePrincipal() && !game.security(),"System restore changed RNG or retained transient access/trace");
            auto connection=game.prepareConnection({"127.0.0.1",Test::companyInternal},true,changed);game.commitConnection(connection);
            require(game.security()->progress.tracing,"Reconnect to a disabled system did not begin tracing");
            auto login=game.prepareAuthentication("readwrite","rw");require(bool(login),"Flag-only save rotated credentials");
            game.commitAuthentication(*login);
            require(game.permitsRemote(RemoteOperation::ReadRecords),"Restored authority did not use saved canonical flags");
        }
        std::cout<<"Fresh processes retained saved flags/records/RNG, rebuilt authority and traced reconnects without Proxy activation or writes\n";
        return;
    }
    {
        Fixture f(content,root/"default-saved");auto &s=f.session;f.connect();f.login();
        require(s.remotePrincipal() && s.permitsRemote(RemoteOperation::ReadRecords) &&
                    !s.permitsRemote(RemoteOperation::ReadLogs) && !s.security()->progress.tracing,
                "Initial system access/trace differs");
        const auto deadline=s.security()->progress.deadline;s.state()->date+=7;
        auto oldLogin=s.prepareAuthentication("readwrite","rw");require(bool(oldLogin),"Cannot prepare old login");
        auto oldSecurity=s.prepareWorldUpdate();
        SecurityDisableRule rule(content,SecurityDisableKind::Proxy);auto systems=*s.securityComputer();
        const auto ready=rule.advance({Stage::Analyze,300,299,INT32_MAX,1},systems.systems);
        require(ready.outcome==Outcome::Ready && ready.trace && ready.disabled.empty(),"Selected analysis result differs");
        auto trace=f.command(ready.disabled,ready.trace);
        const auto seed=s.state()->randomSeed;f.save();const auto saved=SessionStorage(f.home).load(f.profile,content)->record;
        const auto generation=s.state()->generation;s.commitSecurity(trace);
        require(s.state()->generation==generation && s.state()->randomSeed==seed && s.security()->progress.tracing &&
                    s.security()->progress.deadline==deadline && s.security()->progress.cursor==0 &&
                    s.security()->remaining==55,"Trace request reset deadlines, moved a cursor or changed RNG/save generation");
        rejects([&]{s.commitAuthentication(*oldLogin);});rejects([&]{s.commitSecurity(oldSecurity);});
        require(s.remotePrincipal() && s.remotePrincipal()->name=="readwrite","System change revoked valid access");
        systems=*s.securityComputer();const auto partial=rule.advance({Stage::Disable,600,599,INT32_MAX,1},systems.systems);
        require(partial.outcome==Outcome::Failed && partial.disabled==std::vector<std::size_t>{0,4},"Selected partial outcome differs");
        const auto original=f.record();auto expected=*s.state();for(const auto at:partial.disabled)computer(expected).security.systems[at].enabled=false;
        auto discarded=f.command(partial.disabled);auto actual=f.command(partial.disabled);
        require(f.record()==original && encodeSessionRecord(actual.state(),content)==encodeSessionRecord(expected,content),
                "System preparation changed live facts or previewed unrelated data");
        auto *state=s.state();const auto *bank=&computer(*state).records;
        const auto *files=&*state->findHost(Test::companyInternal)->files;
        s.commitSecurity(actual);rejects([&]{s.commitSecurity(actual);});rejects([&]{s.commitSecurity(discarded);});
        require(f.record()==encodeSessionRecord(expected,content) && s.state()==state && &computer(*state).records==bank &&
                    &*state->findHost(Test::companyInternal)->files==files && !s.securityComputer()->systems[0].enabled &&
                    !s.securityComputer()->systems[4].enabled && s.remotePrincipal() &&
                    s.permitsRemote(RemoteOperation::ReadRecords) && !s.permitsRemote(RemoteOperation::ReadLogs) &&
                    s.security()->progress.deadline==deadline,
                "Canonical/derived/auth publication detached banks, changed world data or lost valid authority");
        require(SessionStorage(f.home).load(f.profile,content)->record==saved,"System commit saved implicitly");
        verify(*s.state(),"default");f.save();
    }
    {
        const auto custom=selected("custom");Fixture f(custom,root/"custom-saved",false);f.connect();f.login();
        SecurityDisableRule rule(custom,SecurityDisableKind::Proxy);const auto systems=*f.session.securityComputer();
        const auto result=rule.advance({Stage::Disable,999,0,0,.5f},systems.systems);
        require(result.outcome==Outcome::Failed && result.disabled==std::vector<std::size_t>{3} && result.trace,"Custom tool outcome differs");
        auto change=f.command(result.disabled,result.trace);f.session.commitSecurity(change);
        verify(*f.session.state(),"custom");require(f.session.security()->progress.tracing,"C++ imposed a second Monitor gate");f.save();
    }
    {
        const auto bypass=selected("bypass");Fixture f(bypass,root/"bypass-saved");f.connect();f.login();
        const auto systems=*f.session.securityComputer();require(systems.systems[5].bypassed,"Custom runtime bypass was absent");
        SecurityDisableRule rule(bypass,SecurityDisableKind::Proxy);const auto result=rule.advance({Stage::Disable,1,0,1,3},systems.systems);
        auto change=f.command(result.disabled);f.session.commitSecurity(change);verify(*f.session.state(),"bypass");
        require(f.session.securityComputer()->systems[5].bypassed && !f.session.security()->progress.tracing,
                "Flag publication cleared bypasses or inferred tracing from a Monitor");
        const auto date=f.session.state()->date;f.session.state()->date=date+6;
        auto scan=f.session.prepareWorldUpdate();f.session.commitSecurity(scan);
        require(f.session.security()->progress.flagged==0 && !f.session.security()->progress.tracing,
                "Monitor did not capture the disabled system in order");
        f.session.state()->date=date+11;
        auto caughtFlag=f.session.prepareWorldUpdate();f.session.commitSecurity(caughtFlag);
        require(f.session.security()->progress.tracing,"Live Monitor did not observe published disabled flags");f.save();
    }
    Fixture guarded(content,root/"guards");guarded.connect();guarded.login();auto &s=guarded.session;
    for(const auto &mutate:std::vector<std::function<void(SessionState &)>>{
        [](auto &v){++v.account.balance;},[](auto &v){++v.date;},[](auto &v) {
            SessionRandom advanced(v.randomSeed);
            advanced.draw(0, 0);
            v.randomSeed = advanced.state();
        },
        [](auto &v){computer(v).records.setField(6,"Extra","stale");},
        [](auto &v){computer(v).records.setField(5,"Password","stale");},
        [](auto &v){++computer(v).security.systems[1].level;},
        [](auto &v){computer(v).security.systems[1].enabled=false;},
        [](auto &v){v.codes.push_back({Test::companyInternal,"extra:code"});},
        [](auto &v){v.route.pop_back();},[](auto &v){v.socialSecurity->host.reset();}}) {
        const auto before=*s.state();auto change=guarded.command({0});mutate(*s.state());
        const auto altered=guarded.record();rejects([&]{s.commitSecurity(change);});
        require(guarded.record()==altered,"Stale system publication changed an unrelated current world");*s.state()=before;
    }
    rejects([&]{guarded.command({64});});rejects([&]{guarded.command({0,0});});
    auto token=std::make_shared<std::atomic_bool>(false);auto cancelled=guarded.command({0},false,token);
    const auto before=guarded.record();token->store(true);rejects([&]{s.commitSecurity(cancelled);});
    token->store(false);rejects([&]{s.commitSecurity(cancelled);});require(guarded.record()==before,"Cancelled flags/RNG were published");
    Fixture foreign(content,root/"foreign");foreign.connect();auto other=guarded.command({0});
    rejects([&]{foreign.session.commitSecurity(other);});auto moved=std::move(other);
    rejects([&]{s.commitSecurity(other);});s.commitSecurity(moved);rejects([&]{s.commitSecurity(moved);});
    auto retired=guarded.command({1});s.reset();rejects([&]{s.commitSecurity(retired);});
    Fixture unsupported(content,root/"unsupported");rejects([&]{unsupported.command({0});});
    unsupported.connect("128.185.0.4");rejects([&]{unsupported.command({0});});
    {
        Fixture guest(content,root/"guest-profile");guest.connect();
        auto change=guest.command({0});guest.session.commitSecurity(change);
        require(!computer(*guest.session.state()).security.systems[0].enabled &&
                    !guest.session.remotePrincipal() && !guest.session.permitsRemote(RemoteOperation::ReadRecords),
                "Guest system work required a login or promoted remembered codes to live access");
    }
    for(const auto name:{"event-error","describe-error","describe-shape","describe-flags","describe-meta"}) {
        const auto bad=selected(name);Fixture f(bad,root/(std::string(name)+"-profile"));f.connect();f.login();
        const auto original=f.record();rejects([&]{f.command({0});});
        require(f.record()==original,"Selected security failure published partial flags or RNG");
    }
    {
        const auto suppressed=selected("suppressed");Fixture f(suppressed,root/"suppressed-profile");f.connect();f.login();
        auto change=f.command({0},true);f.session.commitSecurity(change);
        require(!computer(*f.session.state()).security.systems[0].enabled && !f.session.security()->progress.tracing &&
                    f.session.remotePrincipal(),"Selected trace suppression fell back to native policy");
    }
    {
        const auto rng=selected("event-rng");Fixture f(rng,root/"rng-profile");f.connect();f.login();
        const auto seed=f.session.state()->randomSeed;SessionRandom expected(seed);expected.draw(0,INT32_MAX);
        auto discarded=f.command({0});auto change=f.command({0});
        require(f.session.state()->randomSeed==seed && change.state().randomSeed==expected.state(),
                "Selected system-event RNG was not staged independently");
        f.session.commitSecurity(change);
        require(f.session.state()->randomSeed==expected.state(),"Selected system-event RNG was dropped or drawn twice");
    }
    std::cout<<"Default/custom partial system publication, trace/authority consistency, preserved banks, scope/rollback guards and explicit saves passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try{if(argc!=4 && argc!=5)return 2;run(argv[1],argv[2],argv[3],argc==5);return 0;}
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
