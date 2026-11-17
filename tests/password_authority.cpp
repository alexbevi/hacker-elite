// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_files.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto secret = "password-private;é";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::source_location where = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("password-private") == std::string_view::npos,
                "Password authority exposed private input/provider text");
        return;
    }
    throw std::runtime_error("Expected password authority rejection at " + std::to_string(where.line()));
}
SessionComputer &computer(SessionState &state, std::string_view address = Test::companyInternal) {
    return *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
}
enum class Screen { InterNic, Unknown, Bank, Parent, Missing, Empty };
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::shared_ptr<std::atomic_bool> cancellation = std::make_shared<std::atomic_bool>(false);
    std::string target = Test::companyInternal;
    Fixture(const ContentSet &selected, const fs::path &path, Screen screen = Screen::InterNic)
        : content(selected),home(path),profile{{"Agent","password-private-registration"},{3,true},
              OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)} {
        fs::create_directories(home); OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create password profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(SessionStorage(home),content,profile,[&](ScriptCancellation token) {
            auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addCompanyWorld(state); state.initializedWorld.emplace();
            if (screen==Screen::Bank) {
                target=state.account.bank;
                state.companyWorld->computers.push_back({target,"Captured Bank","Fixture Company",{8,15,3,{}},100,true,true,{}});
                std::ranges::find(state.hosts,target,&SessionHost::address)->targetable=true;
                state.initializedWorld->roles.emplace(InitializedComputerRole::PlayerBank,target);
            } else if (screen!=Screen::Unknown)
                state.initializedWorld->roles.emplace(InitializedComputerRole::InterNic,target);
            auto &c=computer(state,target); c.records={};
            c.passwordChallenge=SessionPasswordChallenge{screen==Screen::Empty ? "" : secret,70};
            if (screen==Screen::Missing)c.passwordChallenge.reset();
            if (screen==Screen::Parent)c.highSecurity=std::vector{SessionSecurityChallenge{SecurityChallengeKind::Password,10}};
            return prepareRemoteFiles(content,state,token);
        },cancellation);
        session.publish(opening,content); session.state()->bootComplete=true;
        auto connection=session.prepareConnection({"127.0.0.1",Test::companyPublic,target},true,content);
        session.commitConnection(connection);
    }
    auto record() const { return encodeSessionRecord(*session.state(),content); }
    const AccessLogBank &logs() const { return *session.state()->findComputer(target)->logs; }
};
void run(const fs::path &data,const fs::path &base,const fs::path &root,bool restart) {
    IcuData icu(data); const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root.parent_path()/name},&icu);};
    if (restart) {
        OnboardingProfile profile; require(OnboardingProfiles(root/"default").load("Agent",profile).succeeded(),"Cannot load password profile");
        const auto changed=selected("custom"); const SessionStorage storage(root/"default");
        const auto saved=storage.load(profile,changed); require(saved.has_value(),"Missing password checkpoint");
        auto expected=saved->state;expected.connected=false;expected.route={"127.0.0.1"};
        auto opening=prepareSession(storage,changed,profile,{});
        require(encodeSessionRecord(*opening.state(),changed)==encodeSessionRecord(expected,changed),"Restored opening changed facts beyond documented disconnection");
        GameSession game;game.publish(opening,changed);
        require(!game.remotePrincipal(),"Restore recreated a password grant");
        auto connection=game.prepareConnection({"127.0.0.1",Test::companyPublic,Test::companyInternal},true,changed);game.commitConnection(connection);
        require(!game.preparePasswordAuthentication(secret),"Saved provider identity overrode current password policy");
        auto auth=game.preparePasswordAuthentication("replacement-input");require(auth.has_value(),"Changed password provider was bypassed on restore");
        game.commitAuthentication(*auth);require(game.remotePrincipal()->name=="Lua é","Restored selected principal was lost");
        return;
    }
    Fixture f(content,root/"default"); auto &state=*f.session.state();
    WorldAuthentication pure(content,{},&*state.companyWorld,&*state.initializedWorld);
    require(pure.password(f.target,secret)==std::optional(RemotePrincipal{"Admin",1}) && !pure.password(f.target,"password-private.é") &&
            !pure.password(f.target,"PASSWORD-private;é") && !pure.password(f.target,std::string(secret)+"x") &&
            !pure.password("458.615.48.651",secret),"Password query sanitized, truncated or inferred an unknown secret");
    require(!pure.authenticate(f.target,"Admin",secret,"Agent",secret) && !pure.credential(f.target,"Admin","Agent",secret),
            "Password-only secret created an account or tool credential");
    require(pure.permits(f.target,{"captured",10},RemoteOperation::ReadLogs) &&
            pure.permits(f.target,{"captured",10},RemoteOperation::AdministerHost) &&
            !pure.permits(f.target,{"captured",11},RemoteOperation::ReadLogs) &&
            !pure.permits(f.target,{"captured",11},RemoteOperation::AdministerHost),
            "InterNIC menu permissions lost the native level-10 boundary");
    auto changed=state;computer(changed).passwordChallenge->difficulty++;
    require(!pure.matchesWorld(changed.companyWorld,changed.initializedWorld),"Difficulty edits retained password authority");
    changed=state;computer(changed).passwordChallenge->password="different";
    require(!pure.matchesWorld(changed.companyWorld,changed.initializedWorld),"Secret edits retained password authority");
    const auto original=state;const auto before=f.record();const auto progress=*f.session.security();const auto count=f.logs().entries().size();
    require(!f.session.preparePasswordAuthentication("wrong") && f.record()==before && !f.session.remotePrincipal(),"Rejected password mutated the session");
    {auto discarded=f.session.preparePasswordAuthentication(secret);require(discarded.has_value(),"Correct password denied");}
    require(f.record()==before,"Discarded password preparation published evidence");
    auto auth=f.session.preparePasswordAuthentication(secret);auto competing=f.session.preparePasswordAuthentication(secret);
    require(auth && competing && f.record()==before && !f.session.remotePrincipal(),"Password preparation published a grant/log early");
    f.session.commitAuthentication(*auth);rejects([&]{f.session.commitAuthentication(*auth);});rejects([&]{f.session.commitAuthentication(*competing);});
    require(f.session.remotePrincipal() && *f.session.remotePrincipal()==RemotePrincipal{"Admin",1} &&
            f.session.permitsRemote(RemoteOperation::ReadLogs) && f.session.permitsRemote(RemoteOperation::AdministerHost) &&
            !f.session.permitsRemote(RemoteOperation::ListFiles),"InterNIC password grant lost selected permission boundaries");
    const auto &entry=f.logs().entries().back();
    require(f.logs().entries().size()==count+1 && entry.visible && entry.visible==entry.original &&
            *entry.visible==AccessLog{state.date,Test::companyPublic,"PLAYER",1,0,{"Password authentication accepted",{}, {}}},
            "Password log lost native type/suspicion, ghost, date, nullable fields or original copy");
    require(f.session.security()->progress==progress.progress && f.session.security()->remaining==progress.remaining,
            "Password acceptance changed Monitor/trace progress");
    auto retained=state; computer(retained).logs=original.findComputer(f.target)->logs;
    require(encodeSessionRecord(retained,content)==before,"Password acceptance changed score, time, RNG, schedule or unrelated facts");
    f.session.save(SessionStorage(f.home),content);
    const auto saved=f.record();
    std::cout << ContentDetail::sha256(std::string_view(reinterpret_cast<const char *>(saved.data()),saved.size())) << '\n';
    for (const auto screen:{Screen::Unknown,Screen::Bank,Screen::Parent,Screen::Missing}) {
        Fixture unsupported(content,root/("unsupported-"+std::to_string(int(screen))),screen);const auto old=unsupported.record();
        rejects([&]{unsupported.session.preparePasswordAuthentication(secret);});
        require(unsupported.record()==old && !unsupported.session.remotePrincipal(),"Unsupported screen bypassed bank parent/unknown authority");
    }
    Fixture empty(content,root/"empty",Screen::Empty);auto accepted=empty.session.preparePasswordAuthentication("");
    require(accepted.has_value(),"Known empty password was treated as unknown");empty.session.commitAuthentication(*accepted);
    for (const auto name:{"custom","no-security-event","custom-log"}) {
        const auto rules=selected(name);Fixture custom(rules,root/name);auto value=custom.session.preparePasswordAuthentication(name==std::string_view("custom") ? "replacement-input" : secret);
        require(value.has_value(),"Selected password acceptance failed");custom.session.commitAuthentication(*value);
        require(custom.session.remotePrincipal()->name==(name==std::string_view("custom") ? "Lua é" : "Admin"),"Custom identity was replaced by default");
        require(custom.session.permitsRemote(RemoteOperation::ReadLogs),"Selected level within the native menu threshold was denied");
        require(custom.logs().entries().back().visible->type==(name==std::string_view("custom-log") ? 42 : 1),"Selected password log rule was bypassed");
    }
    for (const auto name:{"late-error","missing","duplicate","account-host","unknown-host","wrong-result","module-host","signature","schema","feature","budget"}) {
        rejects([&]{const auto rules=selected(name);WorldAuthentication bad(rules,{},&*state.companyWorld,&*state.initializedWorld);bad.password(f.target,secret);});
    }
    for (const auto name:{"late-error","log-error","log-scope"}) {
        const auto rules=selected(name);Fixture broken(rules,root/name);const auto old=broken.record();
        rejects([&]{broken.session.preparePasswordAuthentication(secret);});
        require(broken.record()==old && !broken.session.remotePrincipal(),"Failed password/log provider published partial effects");
    }
    for (int change=0;change<5;++change) {
        Fixture stale(content,root/("stale-"+std::to_string(change)));auto value=stale.session.preparePasswordAuthentication(secret);
        if(change==0)computer(*stale.session.state()).passwordChallenge->password="changed";
        if(change==1)computer(*stale.session.state()).passwordChallenge->difficulty++;
        if(change==2)computer(*stale.session.state()).logs->append({state.date,"changed","OTHER",2,0,{}});
        if(change==3)stale.cancellation->store(true);
        if(change==4){auto c=stale.session.prepareConnection({"127.0.0.1"},false,content);stale.session.commitConnection(c);}
        const auto old=stale.record();rejects([&]{stale.session.commitAuthentication(*value);});
        require(stale.record()==old && !stale.session.remotePrincipal(),"Stale password publication changed evidence or access");
    }
}
}
int main(int argc,char **argv) {
    try {
        if(argc<4 || argc>5)return 2;
        const std::string_view mode=argc==5 ? argv[4] : "";
        if(mode=="--logging")Debug::configure({2,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3],mode=="--restart");return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
