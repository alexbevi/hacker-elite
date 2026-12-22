// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "game/access_codes.h"
#include "game/game_session.h"
#include "game/initialized_computers.h"
#include "game/session_creation.h"
#include "game/session_files.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <functional>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto secret="raw-private;é";
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
template<class F>void rejects(F operation,std::source_location where=std::source_location::current()){
    try{operation();}catch(const std::exception &error){
        require(std::string_view(error.what()).find("raw-private")==std::string_view::npos,"Raw password escaped in a diagnostic");return;
    }
    throw std::runtime_error("Expected raw password task rejection at "+std::to_string(where.line()));
}
struct Commit final:PasswordPresentationCommit{
    std::function<void()> apply;
    explicit Commit(std::function<void()> f):apply(std::move(f)){}
    void publish()noexcept override{apply();}
};
struct Window final:PasswordTaskPresentation{
    bool visible=true;
    PasswordTaskSnapshot snapshot;
    unsigned publications=0;
    std::function<void(const PasswordTaskChange &)> preflight;
    bool active()const noexcept override{return visible;}
    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change)override{
        if(preflight)preflight(change);
        return std::make_unique<Commit>([this,next=change.snapshot]()mutable{snapshot=std::move(next);++publications;});
    }
};
struct Field final:PasswordTargetPresentation{
    bool live=true;
    unsigned names=0,publications=0;
    std::string code="unchanged";
    std::function<void(bool)> preflight;
    bool active()const noexcept override{return live;}
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,std::optional<std::string_view> code)override{
        if(preflight)preflight(code.has_value());
        const bool hasName=name.has_value();std::optional<std::string> value;if(code)value=*code;
        return std::make_unique<Commit>([this,hasName,value=std::move(value)]()mutable{
            names+=hasName;++publications;if(value)this->code.swap(*value);
        });
    }
};
SessionComputer &computer(SessionState &state,std::string_view address=Test::companyInternal){
    return *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
}
struct Setup{
    std::optional<SessionPasswordChallenge> challenge=SessionPasswordChallenge{secret,7};
    bool monitor=true,parent=false,dictionary=false;
};
struct Fixture{
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::uint32_t now=0;
    Fixture(const ContentSet &rules,fs::path path,Setup setup={}):content(rules),home(std::move(path)),
        profile{{"Agent","raw-private-profile"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)}{
        fs::create_directories(home);OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create raw task profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(SessionStorage(home),content,profile,[&](ScriptCancellation token){
            auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addCompanyWorld(state);
            state=prepareInitializedComputers(content,state,[](auto){return std::vector<std::uint8_t>{'a','b','c','\n'};},true,token);
            state.initializedWorld->roles[InitializedComputerRole::InterNic]=Test::companyInternal;
            auto &target=computer(state);if(!setup.dictionary)target.records={};target.passwordChallenge=setup.challenge;
            if(!setup.monitor)target.security.systems.clear();
            if(setup.parent)target.highSecurity=std::vector{SessionSecurityChallenge{SecurityChallengeKind::Password,10}};
            computer(state,state.account.bank).passwordChallenge=SessionPasswordChallenge{"bank",300};
            return prepareRemoteFiles(content,state,token);
        });
        session.publish(opening,content);session.state()->bootComplete=true;session.state()->speed=1;
        connect("128.185.0.8");auto login=session.prepareAuthentication("Agent",profile.registration.password);
        require(login.has_value(),"Cannot authenticate to the real software market");session.commitAuthentication(*login);
        auto purchase=session.prepareSoftwarePurchase(setup.dictionary ? "dictionary-hacker" : "password-breaker",1,content);
        require(purchase.outcome()==SoftwarePurchaseOutcome::Purchased,"Cannot purchase Password Breaker");
        session.commitSoftwarePurchase(purchase,content);connect(Test::companyInternal);
        session.updateTasks([&]{return now;});
    }
    void connect(std::string address){
        auto c=session.prepareConnection({"127.0.0.1",Test::companyPublic,std::move(address)},true,content);session.commitConnection(c);
    }
    TaskHandle launch(const std::shared_ptr<Window> &view){
        const auto h=session.runInstalledSoftware("Password_Breaker",1,content,"en");require(h.has_value(),"Installed raw task launch failed");
        session.attachPasswordBreaker(*h,view);return *h;
    }
    void step(){now+=100;session.updateTasks([&]{return now;});}
    void finish(TaskHandle h){for(int i=0;i<200 && session.passwordBreaker(h);++i)step();require(!session.passwordBreaker(h),"Raw password work did not complete");}
    auto record()const{return encodeSessionRecord(*session.state(),content);}
};
void dictionaryTasks(const ContentSet &content, const fs::path &root) {
    Resources resources;
    resources.load(root.parent_path() / "dictionary-resources", ResourceVariant::MacOS);
    for (const bool userId : {false, true}) {
        Fixture fixture(content, root / (userId ? "dictionary-user" : "dictionary-raw"), {.dictionary = true});
        auto field = std::make_shared<Field>();
        auto window = std::make_shared<Window>();
        auto scope = userId ? fixture.session.openUserIdPasswordTarget(field)
                            : fixture.session.openPasswordScreenTarget(field);
        auto &session = fixture.session;
        const auto handle = session.runInstalledSoftware("Dictionary_Hacker", 1, content, "en", nullptr, {},
                                                         resources.reader());
        require(handle.has_value(), "Installed Dictionary Hacker did not launch");
        session.attachPasswordBreaker(*handle, window);
        const auto seed = session.state()->randomSeed;
        const auto targeted = userId ? session.targetPasswordBreaker(*handle, scope, "")
                                     : session.targetPasswordBreaker(*handle, scope);
        require(targeted && window->snapshot.dictionaryPercent == 0 && window->snapshot.secret.empty() &&
                    field->names == unsigned(userId) && field->code == "unchanged" &&
                    session.security()->progress.tracing && session.state()->randomSeed == seed,
                "Dictionary target published a private value or lost its Monitor event");
        window->visible = false;
        session.tasks()->update(20, 1, [] { return 100; });
        require(window->snapshot.dictionaryPercent == 0, "Hidden Dictionary Hacker consumed words");
        window->visible = true;
        session.tasks()->update(20, 1, [] { return 200; });
        require(window->snapshot.dictionaryPercent == 10 && field->code == "unchanged",
                "Two CPU units did not consume eight fictional word positions");
        session.tasks()->update(20, 1, [] { return 300; });
        const std::string expected = userId ? "ordinary-private-key" : secret;
        const auto protocol = userId ? userIdAccessCode("admin", expected) : passwordAccessCode(expected);
        require(!session.passwordBreaker(*handle) && field->code == expected && !session.remotePrincipal() &&
                    session.state()->randomSeed == seed &&
                    std::ranges::any_of(session.state()->codes, [&](const auto &code) {
                        return code.address == Test::companyInternal && code.value == protocol;
                    }),
                "Dictionary match failed to publish the scoped game code or changed authentication state");
    }
}

void dictionaryExhaustion(const ContentSet &content, const fs::path &root) {
    Resources resources;
    resources.load(root.parent_path() / "dictionary-resources", ResourceVariant::MacOS);
    Fixture fixture(content, root / "dictionary-slow", {.challenge = SessionPasswordChallenge{"unlisted-game-code", 7},
                                                         .monitor = false, .dictionary = true});
    auto field = std::make_shared<Field>();
    auto window = std::make_shared<Window>();
    auto &session = fixture.session;
    auto scope = session.openPasswordScreenTarget(field);
    const auto handle = session.runInstalledSoftware("Dictionary_Hacker", 1, content, "en", nullptr, {},
                                                     resources.reader());
    require(handle.has_value(), "Dictionary replacement did not launch");
    session.attachPasswordBreaker(*handle, window);
    require(session.targetPasswordBreaker(*handle, scope), "Dictionary replacement did not accept the game field");
    const auto codes = session.state()->codes;
    for (int i = 1; i <= 40; ++i)
        session.tasks()->update(20, 1, [i] { return 100 * i; });
    require(session.passwordBreaker(*handle) && window->snapshot.dictionaryPercent == 100 &&
                field->code == "unchanged",
            "Selected single-position rate or final-batch boundary was ignored");
    session.tasks()->update(20, 1, [] { return 4100; });
    require(!session.passwordBreaker(*handle) && field->code == "unchanged" && session.state()->codes == codes,
            "Exhausted Dictionary Hacker published a code or stayed active");
}

void run(const fs::path &data,const fs::path &base,const fs::path &root,bool restart){
    IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root.parent_path()/name},&icu);};
    if(restart){
        const auto changed=selected("custom");OnboardingProfile profile;
        require(OnboardingProfiles(root/"default").load("Agent",profile).succeeded(),"Cannot load saved raw task profile");
        const SessionStorage storage(root/"default");const auto saved=storage.load(profile,changed);require(saved.has_value(),"Missing raw task checkpoint");
        auto expected=saved->state;expected.connected=false;expected.route={"127.0.0.1"};
        auto opening=prepareSession(storage,changed,profile,{});
        require(encodeSessionRecord(*opening.state(),changed)==encodeSessionRecord(expected,changed),"Raw task restore regenerated saved facts");
        GameSession session;session.publish(opening,changed);
        require(!session.remotePrincipal() && session.tasks()->snapshot().empty(),"Restore recreated transient work or access");
        auto connection=session.prepareConnection({"127.0.0.1",Test::companyPublic,Test::companyInternal},true,changed);session.commitConnection(connection);
        auto field=std::make_shared<Field>();auto target=session.openPasswordScreenTarget(field);auto window=std::make_shared<Window>();
        const auto h=session.runInstalledSoftware("Password_Breaker",1,changed,"en");require(h.has_value(),"Restored installed raw task was lost");
        session.attachPasswordBreaker(*h,window);const auto rng=session.state()->randomSeed;
        session.targetPasswordBreaker(*h,target);std::uint32_t now=0;session.updateTasks([&]{return now;});
        for(int i=0;i<200 && session.passwordBreaker(*h);++i){now+=100;session.updateTasks([&]{return now;});}
        require(!session.passwordBreaker(*h) && field->code==secret && field->names==0 && session.state()->randomSeed==rng &&
                !session.remotePrincipal(),"Restored raw task bypassed the current no-RNG provider or granted access");
        return;
    }
    for(const auto name:{"raw-signature","raw-feature","raw-schema"})
        rejects([&]{const auto invalid=selected(name);PasswordBreakerRule bad(invalid);});
    Fixture f(content,root/"default");auto window=std::make_shared<Window>();auto field=std::make_shared<Field>();
    auto target=f.session.openPasswordScreenTarget(field);const auto h=f.launch(window);
    const auto seed=f.session.state()->randomSeed;const auto logs=computer(*f.session.state()).logs;
    require(!f.session.security()->progress.tracing,"Raw target began with an active trace");
    f.session.targetPasswordBreaker(h,target);
    require(f.session.passwordBreaker(h)->progress.nominal==7 && f.session.passwordBreaker(h)->secret==secret &&
            field->code=="unchanged" && field->names==0 && f.session.state()->randomSeed!=seed && f.session.security()->progress.tracing,
            "Raw target used account scaling/fallback or lost Monitor trace admission");
    const auto paused=f.record();const auto progress=f.session.passwordBreaker(h)->progress;window->visible=false;
    for(int i=0;i<5;++i)f.step();
    require(f.record()==paused && f.session.passwordBreaker(h)->progress==progress,"Hidden raw target advanced work or RNG");
    window->visible=true;f.finish(h);
    require(field->code==secret && field->names==0 && !f.session.remotePrincipal() && computer(*f.session.state()).logs==logs,
            "Raw completion filled a name, logged in or wrote authentication evidence");
    require(std::ranges::any_of(f.session.state()->codes,[](const auto &c){return c.address==Test::companyInternal && c.value==passwordAccessCode(secret);}),
            "Raw completion did not remember the native CODE-only protocol");
    auto accepted=f.session.preparePasswordAuthentication(field->code);require(accepted.has_value(),"Completed raw caption was not usable by authentication");
    f.session.commitAuthentication(*accepted);f.session.save(SessionStorage(f.home),content);
    const auto saved=f.record();std::cout<<ContentDetail::sha256(std::string(saved.begin(),saved.end()))<<'\n';
    for(const auto &setup:{Setup{.challenge=std::nullopt},Setup{.parent=true}}){
        Fixture unsupported(content,root/(setup.parent?"parent":"unknown"),setup);auto view=std::make_shared<Field>();
        rejects([&]{unsupported.session.openPasswordScreenTarget(view);});
    }
    Fixture bank(content,root/"bank");bank.connect(bank.session.state()->account.bank);
    rejects([&]{bank.session.openPasswordScreenTarget(std::make_shared<Field>());});
    Fixture noMonitor(content,root/"no-monitor",{.monitor=false});auto noField=std::make_shared<Field>();auto noTarget=noMonitor.session.openPasswordScreenTarget(noField);
    auto noWindow=std::make_shared<Window>();const auto noHandle=noMonitor.launch(noWindow);noMonitor.session.targetPasswordBreaker(noHandle,noTarget);
    require(!noMonitor.session.security()->progress.tracing,"Raw target invented a Monitor");
    Fixture empty(content,root/"empty",{.challenge=SessionPasswordChallenge{"",70}});auto emptyField=std::make_shared<Field>();
    auto emptyTarget=empty.session.openPasswordScreenTarget(emptyField);auto emptyWindow=std::make_shared<Window>();const auto emptyHandle=empty.launch(emptyWindow);
    empty.session.targetPasswordBreaker(emptyHandle,emptyTarget);const auto emptyBefore=empty.record();
    for(int i=0;i<5;++i)empty.step();
    require(empty.session.passwordBreaker(emptyHandle) && empty.record()==emptyBefore && emptyField->code=="unchanged" && !empty.session.remotePrincipal(),
            "Empty raw secret fabricated native work, code discovery or access");
    emptyTarget.close();empty.step();
    require(!empty.session.passwordBreaker(emptyHandle) && empty.record()==emptyBefore,
            "Retired empty target retained live engine work or changed saved facts");
    for(int failure=0;failure<3;++failure){
        Fixture trial(content,root/("preflight-"+std::to_string(failure)));auto v=std::make_shared<Field>();auto scope=trial.session.openPasswordScreenTarget(v);
        auto w=std::make_shared<Window>();const auto handle=trial.launch(w);const auto before=trial.record();
        if(failure==0)v->preflight=[](bool){throw std::runtime_error("Field preflight failed");};
        if(failure==1)w->preflight=[](const auto &){throw std::runtime_error("Window preflight failed");};
        if(failure==2)v->preflight=[&](bool){scope.close();};
        rejects([&]{trial.session.targetPasswordBreaker(handle,scope);});
        require(trial.record()==before && trial.session.security() && !trial.session.security()->progress.tracing &&
                    v->publications==0 && w->publications==0 && !trial.session.passwordBreaker(handle),
                "Rejected raw target published trace, RNG, progress or a field");
    }
    for(const auto name:{"password-error","password-missing","password-duplicate","security-error"}){
        const auto rules=selected(name);Fixture broken(rules,root/name);auto v=std::make_shared<Field>();auto scope=broken.session.openPasswordScreenTarget(v);
        auto w=std::make_shared<Window>();const auto handle=broken.launch(w);const auto before=broken.record();
        rejects([&]{broken.session.targetPasswordBreaker(handle,scope);});
        require(broken.record()==before && v->publications==0 && w->publications==0 && !broken.session.passwordBreaker(handle),
                "Raw selected-provider failure published a partial candidate or fell back");
    }
    for(int stale=0;stale<3;++stale){
        Fixture trial(content,root/("stale-"+std::to_string(stale)));auto v=std::make_shared<Field>();auto scope=trial.session.openPasswordScreenTarget(v);
        auto w=std::make_shared<Window>();const auto handle=trial.launch(w);trial.session.targetPasswordBreaker(handle,scope);
        if(stale==0)scope.close();
        if(stale==1)computer(*trial.session.state()).passwordChallenge->password="changed";
        if(stale==2)computer(*trial.session.state()).passwordChallenge->difficulty++;
        const auto before=trial.record();trial.step();
        require(!trial.session.passwordBreaker(handle) && trial.record()==before && v->code=="unchanged", "Stale raw scope continued work or disclosed the secret");
    }
    dictionaryTasks(content, root);
    dictionaryExhaustion(selected("dictionary-slow"), root);
    Fixture modes(content,root/"modes");auto v=std::make_shared<Field>();auto raw=modes.session.openPasswordScreenTarget(v);
    auto user=modes.session.openUserIdPasswordTarget(v);auto w=std::make_shared<Window>();const auto handle=modes.launch(w);
    rejects([&]{modes.session.targetPasswordBreaker(handle,raw,"admin");});rejects([&]{modes.session.targetPasswordBreaker(handle,user);});
    require(modes.session.passwordBreaker(handle) && v->publications==0,"Mode mismatch consumed a valid task");
}
}
int main(int argc,char **argv){
    try{if(argc<4 || argc>5)return 2;const std::string_view mode=argc==5?argv[4]:"";
        if(mode=="--logging")Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3],mode=="--restart");return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
