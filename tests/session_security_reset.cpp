// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/game_session.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <fstream>
#include <iostream>
#include <source_location>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
void require(bool value,const char *why) { if(!value)throw std::runtime_error(why); }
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
struct FixtureOptions { bool social=false, resources=true, disabled=false, peer=false; };
struct Fixture {
    const ContentSet &content;fs::path home;OnboardingProfile profile;GameSession session;
    Fixture(const ContentSet &selected,fs::path path,const fs::path &root,FixtureOptions options={})
        :content(selected),home(std::move(path)),profile{{"Agent","reset-owner-key"},{3,true},
          OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)} {
        fs::create_directory(home);OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create reset profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(SessionStorage(home),content,profile,[&](ScriptCancellation token) {
            auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addCompanyWorld(state);
            computer(state).security={options.social?0:2,15,1,{{1,1,!options.disabled},{4,1},{8,2,!options.disabled}}};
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
            return state;
        },{},nullptr,options.resources?reader(root):Resources::Reader{});
        session.publish(opening,content);session.state()->bootComplete=true;session.state()->randomSeed=12345;
        auto &state=*session.state();state.worldSchedule=WorldSchedule{};
        state.worldSchedule->insert(WorldEventKind::MissionGeneration,state.date+1000);
        state.worldSchedule->insert(WorldEventKind::OfferExpiry,state.date+1000);
        state.worldSchedule->insert(WorldEventKind::LoanInterest,state.date+1000);
        state.loanInterestNext=state.date+1000;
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
        const auto before=f.record();auto change=f.session.prepareConnection({"127.0.0.1"},false,content);
        require(change.lostLogins()==std::vector<std::string>{Test::companyInternal} && f.record()==before && change.state() &&
                    encodeSessionRecord(*change.state(),content)==encodeSessionRecord(after,content),"Inactive-trace disconnect reset order/preview differs");
        f.session.commitConnection(change);require(f.record()==encodeSessionRecord(after,content),"Disconnect did not publish bank/RNG/route together");
        f.connect();rejects([&]{f.login("admin","ordinary-private-key");});f.login("admin",password(expected.at("default")));
    }
    {
        Fixture f(content,root/"handoff",root);f.connect();f.login();
        auto change=f.session.prepareConnection({"127.0.0.1",Test::companyInternal},true,content);
        require(change.state()->randomSeed==expected.at("default").at("after"),"Redial omitted old-connection reset");
        f.session.commitConnection(change);require(!f.session.security()->progress.tracing && !f.session.remotePrincipal(),"Redial used stale flags or grant");
        f.login("admin",password(expected.at("default")));
    }
    {
        Fixture f(content,root/"caught",root);f.connect();f.login();f.disable(true);f.session.state()->date+=1;
        auto change=f.session.prepareWorldUpdate();
        require(change.caught()&&!change.state().connected && change.state().randomSeed==expected.at("caught").at("after") &&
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
        require(!f.session.state()&&saved&&!saved->state.connected&&saved->state.randomSeed==expected.at("default").at("after")&&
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
        [](auto &v){++v.date;},[](auto &v){++v.account.balance;},[](auto &v){v.randomSeed^=1;},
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
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {if(argc!=4&&argc!=5)return 2;run(argv[1],argv[2],argv[3],argc==5);return 0;}
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
