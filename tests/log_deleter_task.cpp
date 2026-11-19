// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "financial_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_files.h"
#include "game/bank_robbery.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "content/sha256.h"
#include "debug/log.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
std::string scenario;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
std::string digest(const std::vector<std::uint8_t> &bytes) {
    return ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()),bytes.size()});
}
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("log-task-private-marker")==std::string_view::npos,"Task failure leaked private payload"); return;
    }
    throw std::runtime_error("Expected task rejection");
}
auto files(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> result;
    for (const auto &entry:fs::directory_iterator(root)) if (entry.is_regular_file())
        result[entry.path().filename()]={Detail::readFile(entry.path(),maxSessionRecordBytes),entry.last_write_time()};
    return result;
}
struct Commit final : LogDeleterPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> callback):operation(std::move(callback)) {}
    void publish() noexcept override { operation(); }
};
struct View final : LogDeleterPresentation {
    bool visible=true;
    LogDeletionWork last{};
    std::optional<LogTargetPosition> target;
    std::vector<LogDeletionSample> samples;
    std::function<void()> preflight,world;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<LogDeleterPresentationCommit> prepare(const LogDeleterChange &change) override {
        if (preflight) preflight();
        auto observations=std::vector<LogDeletionSample>(change.samples.begin(),change.samples.end());
        return std::make_unique<Commit>([this,change,observations=std::move(observations)] {
            last=change.after; target=change.target; samples.insert(samples.end(),observations.begin(),observations.end());
        });
    }
    void publishWorld(const SessionState &, const std::function<void()> &publish) override { if (world) world(); publish(); }
};
enum class Domain { Computer, Financial, CurrentProxy, Proxy, NoMonitor };
struct Fixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::uint32_t now=0;
    Domain domain;
    Fixture(const ContentSet &selected,const fs::path &path,Domain scope=Domain::Computer):content(selected),home(path),
        profile{{"Agent","log-task-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)},domain(scope) {
        fs::create_directories(home); OnboardingProfiles profiles(home);
        require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot create task profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        const auto name=scenario;
        scenario=name+"/opening";
        auto opening=prepareSession(SessionStorage(home),content,profile,[&](ScriptCancellation token) {
            scenario=name+"/create";
            auto state=createSession(content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            if (scope==Domain::Financial || scope==Domain::CurrentProxy) {
                Test::addFinancialWorld(state);
                auto current=std::ranges::find(state.companyWorld->computers,state.account.bank,&SessionComputer::address);
                current->security.systems={{4,1,true,false}}; current->security.action=1;
                if (scope==Domain::CurrentProxy) current->security.systems.push_back({1,1,true,false});
            } else Test::addCompanyWorld(state);
            auto &computer=state.companyWorld->computers[1]; computer.security.action=1;
            if (scope==Domain::Proxy) computer.security.systems.push_back({1,1,true,false});
            if (scope==Domain::NoMonitor) computer.security.systems.clear();
            state.companyWorld->computers.push_back({"127.0.0.1","Fixture Gateway","Fixture Company",{16,0,0,{}},0,true,true,{}});
            if (!state.initializedWorld) state.initializedWorld.emplace();
            state.initializedWorld->roles[InitializedComputerRole::Gateway]="127.0.0.1";
            std::ranges::find(state.hosts,"127.0.0.1",&SessionHost::address)->targetable=true;
            require(bool(state.gateway.files.insert({"Log_Deleter",2,1,0,0,1,3})),"Cannot install task software");
            scenario=name+"/files"; return prepareRemoteFiles(content,state,token);
        });
        scenario=name+"/publish";
        session.publish(opening,content); session.state()->bootComplete=true; session.state()->speed=1;
        scenario=name+"/connection";
        const bool financial=scope==Domain::Financial || scope==Domain::CurrentProxy;
        connect(financial ? "50" : "admin",financial ? "private-bank-password-50" : "ordinary-private-key");
        if (session.security()->progress.tracing) { auto stop=session.prepareSecurity(SecurityEvent::EndTrace); session.commitSecurity(stop); }
        auto &logs=*findLogBank(*session.state(),reference()); logs={};
        for (int i=0;i<3;++i) logs.append({session.state()->date-100-std::uint32_t(i),"192.0.2."+std::to_string(i+1),
            "evidence-private-marker",1,1,{"payload-private-marker",std::nullopt,"third-private-marker"}});
        scenario=name;
    }
    LogBankReference reference() const {
        return domain==Domain::Financial || domain==Domain::CurrentProxy ? LogBankReference(FinancialAccountReference{Test::companyInternal,50}) :
            LogBankReference(ComputerLogReference{Test::companyInternal});
    }
    void connect(std::string_view name,std::string_view code) {
        auto connection=session.prepareConnection({"127.0.0.1",Test::companyPublic,Test::companyInternal},true,content);
        session.commitConnection(connection);
        auto login=session.prepareAuthentication(name,code); require(bool(login),"Task fixture login rejected"); session.commitAuthentication(*login);
    }
    void disconnect() { auto change=session.prepareConnection({"127.0.0.1"},false,content); session.commitConnection(change); }
    AccessLogBank &bank() { return *findLogBank(*session.state(),reference()); }
    TaskHandle launch(float version=1) {
        if (version!=1) require(bool(session.state()->gateway.files.insert({"Log_Deleter",2,1,0,0,version,3})),"Cannot install another version");
        auto task=session.runInstalledSoftware("Log_Deleter",version,content,"en"); require(bool(task),"Installed task did not launch"); return *task;
    }
    SessionLogTarget target(std::int32_t slot=0) { return session.prepareRemoteLogTarget(reference(),{slot,LogTargetPosition{15,140}}); }
    auto record() const { return encodeSessionRecord(*session.state(),content); }
    void step() { session.updateTasks([&] { return now+=100; }); }
};
void run(const fs::path &data,const fs::path &base,const fs::path &root,bool logging,std::string_view resume) {
    const IcuData icu(data); const auto content=ContentSet::load({base,root/"no-offers"},&icu);
    if (logging) Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
    if (!resume.empty()) {
        const auto home=root/std::string(resume); OnboardingProfile profile;
        require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Cannot reopen saved task profile");
        const auto before=files(home); auto opening=prepareSession(SessionStorage(home),content,profile,{}); GameSession session;
        session.publish(opening,content);
        require(encodeSessionRecord(*session.state(),content)==Detail::readFile(root/(std::string(resume)+".expected"),maxSessionRecordBytes) &&
            session.tasks()->snapshot().empty() && !session.state()->connected && !session.remotePrincipal() && files(home)==before,
            "Fresh opening changed saved deletion, restored a task/grant or wrote storage");
        std::cout<<resume<<" restored without live task or writes\n"; return;
    }
    for (int version=1;version<=4;++version) {
        scenario="version-"+std::to_string(version); Fixture f(content,root/scenario); auto &s=f.session;
        const auto handle=f.launch(float(version)); auto view=std::make_shared<View>(); s.attachLogDeleter(handle,view);
        const auto before=*s.state(); const auto original=f.bank(); const auto disk=files(f.home);
        auto pending=f.target(); require(pending.outcome()==LogTargetOutcome::Deleter,"Target was not dispatched to Log Deleter");
        require(!s.security()->progress.tracing && s.tasks()->selected()==handle && *s.logDeleter(handle)==LogDeletionWork{},"Preparation published target/trace state");
        s.commitLogTarget(pending);
        require(s.security()->progress.tracing && !s.tasks()->selected() && view->target && view->target->x==15 && view->target->y==140 &&
            s.logDeleter(handle)->required==60 && s.state()->sameWorld(before),"Accepted target moved away from the physical row or changed evidence/RNG");
        view->visible=false; f.step(); require(s.logDeleter(handle)->completed==0,"Hidden tool advanced work"); view->visible=true;
        for (unsigned n=0;n<100 && s.logDeleter(handle)->slot!=-1;++n) f.step();
        require(s.logDeleter(handle)->slot==-1 && s.tasks()->selected()==handle,"Completion did not reset/reselect the last target");
        require(std::ranges::any_of(view->samples,[](const auto &sample) { return sample.work.phase==LogDeletionPhase::Finished; }),
            "Batched work lost its finished observation");
        auto expected=before;
        auto pairs=original.entries();
        if (version<=2) {
            pairs[0].visible=AccessLog{pairs[0].visible->date,version==1 ? "Unknown" : " "," ",-1,0,{}};
        } else if (version==3) {
            pairs[0].visible=pairs[1].visible; pairs[0].visible->date=original.entries()[0].visible->date; pairs[0].visible->suspicious=0;
        } else pairs.erase(pairs.begin());
        *findLogBank(expected,f.reference())=AccessLogBank::restore(pairs);
        require(s.state()->sameWorld(expected) && files(f.home)==disk,"Deletion changed unrelated state/RNG/storage or retained wrong originals");
        s.save(SessionStorage(f.home),content);
        auto reopened=prepareSession(SessionStorage(f.home),content,f.profile,{});
        const auto bytes=encodeSessionRecord(*reopened.state(),content);
        std::ofstream out(root/(scenario+".expected"),std::ios::binary); out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
        std::cout<<scenario<<" "<<digest(f.record())<<'\n';
    }
    for (const auto name:{"proxy","no-monitor","dropped","stale","target-view-error","world-error","changed-world","disconnect","other-selected","bank"}) {
        scenario=name; Fixture f(content,root/name,std::string_view(name)=="proxy" ? Domain::Proxy :
            std::string_view(name)=="no-monitor" ? Domain::NoMonitor : std::string_view(name)=="bank" ? Domain::Financial : Domain::Computer);
        auto &s=f.session; const auto handle=f.launch(); auto view=std::make_shared<View>(); s.attachLogDeleter(handle,view);
        const auto before=f.record(); const auto original=f.bank(); const auto beforeWorld=*s.state();
        if (scenario=="bank") rejects([&] { auto wrong=s.prepareRemoteLogTarget(FinancialAccountReference{Test::companyInternal,6},{0,{}}); });
        if (scenario=="target-view-error") view->preflight=[] { throw std::runtime_error("log-task-private-marker"); };
        if (scenario=="target-view-error") {
            rejects([&] { auto failed=f.target(); }); require(!s.logDeleter(handle) && f.record()==before && !s.security()->progress.tracing,"Failed target published trace/evidence"); continue;
        }
        auto pending=f.target();
        if (scenario=="proxy") {
            require(pending.outcome()==LogTargetOutcome::ProxyDenied,"Running Proxy did not reject targeting"); s.commitLogTarget(pending);
            require(s.tasks()->selected()==handle && f.record()==before && !s.security()->progress.tracing,"Proxy denial consumed a tool or began tracing"); continue;
        }
        if (scenario=="dropped") { {auto abandoned=std::move(pending);} require(f.record()==before && s.tasks()->selected()==handle && !s.security()->progress.tracing,"Dropped target published"); continue; }
        if (scenario=="stale") { f.disconnect(); const auto disconnected=f.record(); rejects([&] { s.commitLogTarget(pending); }); require(f.record()==disconnected && s.logDeleter(handle)->slot==-1,"Stale target rebound after disconnect"); continue; }
        s.commitLogTarget(pending);
        if (scenario=="no-monitor") require(!s.security()->progress.tracing,"Absent Monitor began tracing");
        if (scenario=="other-selected") (void)f.launch();
        if (scenario=="disconnect") { f.disconnect(); const auto disconnected=f.record(); f.step(); f.step(); require(!s.logDeleter(handle) && f.record()==disconnected,"Disconnected work deleted evidence"); continue; }
        if (scenario=="world-error") view->world=[] { throw std::runtime_error("log-task-private-marker"); };
        if (scenario=="changed-world") view->world=[&] { ++s.state()->account.balance; };
        if (scenario=="world-error" || scenario=="changed-world") {
            rejects([&] { for (unsigned i=0;i<100 && s.logDeleter(handle);++i) f.step(); });
            require(!s.logDeleter(handle) && f.bank()==original,"Failed/stale publication changed evidence");
            if (scenario=="world-error") require(f.record()==before,"Failed view changed world/RNG"); continue;
        }
        for (unsigned i=0;i<100 && s.logDeleter(handle)->slot!=-1;++i) f.step();
        require(f.bank().entries()[0].visible->type==-1 && f.bank().entries()[0].original==original.entries()[0].original,"Scoped task lost its target original");
        if (scenario=="bank") {
            auto expected=beforeWorld; *findLogBank(expected,f.reference())=f.bank();
            require(s.state()->sameWorld(expected),"Statement deletion changed money, credentials, another account or RNG");
        }
        if (scenario=="other-selected") require(s.tasks()->selected()!=handle,"Completion stole a later selected tool");
        std::cout<<scenario<<" "<<digest(f.record())<<'\n';
    }
    {
        scenario="custom"; const auto custom=ContentSet::load({base,root/"no-offers",root/"custom"},&icu);
        Fixture f(custom,root/"custom-world"); const auto task=f.launch(); auto view=std::make_shared<View>(); f.session.attachLogDeleter(task,view);
        const auto original=f.bank(); auto pending=f.target(); f.session.commitLogTarget(pending);
        require(f.session.logDeleter(task)->required==2,"Task ignored selected custom work");
        f.step();
        require(f.session.logDeleter(task)->slot==-1 && f.bank().entries()[0].visible->source=="Alternate" &&
            f.bank().entries()[0].original==original.entries()[0].original && std::ranges::any_of(view->samples,[](const auto &sample) {
                return sample.work.phase==LogDeletionPhase::Finished && sample.work.required==2 && sample.work.completed==2;
            }),"Custom batched completion lost its work sample or used default deletion");
        f.session.save(SessionStorage(f.home),custom);
        auto reselected=prepareSession(SessionStorage(f.home),content,f.profile,{});
        const auto bytes=encodeSessionRecord(*reselected.state(),content);
        std::ofstream out(root/"custom-world.expected",std::ios::binary); out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
        std::cout<<scenario<<" "<<digest(f.record())<<'\n';
    }
    for (int version=1;version<=4;++version) {
        scenario="current-version-"+std::to_string(version); Fixture f(content,root/scenario,Domain::Financial); auto &s=f.session;
        const auto reference=FinancialAccountReference{s.state()->account.bank,std::int32_t(s.state()->account.number)};
        f.disconnect();
        auto route=s.prepareConnection({"127.0.0.1",reference.bank},true,content); s.commitConnection(route);
        auto login=s.prepareAuthentication(std::to_string(reference.number),f.profile.registration.password);
        require(bool(login),"Current account login rejected"); s.commitAuthentication(*login);
        if (s.security()->progress.tracing) { auto stop=s.prepareSecurity(SecurityEvent::EndTrace); s.commitSecurity(stop); }
        const AccessLog receipt{s.state()->date-120,Test::companyInternal,"evidence-private-marker",7,1,
            {std::string(Test::companyInternal)+" 50","500",std::nullopt}};
        const SessionAccountLog catalog{s.state()->date-60,"unknown","Agent",1,0,
            {"org.hackerelite.base:session.initialize","org.hackerelite.base:session.mail.welcome.subject",{}}};
        s.state()->account.logs={}; s.state()->account.logs.appendRaw(receipt); s.state()->account.logs.append(catalog);
        s.state()->account.logs.appendRaw({s.state()->date-30,"192.0.2.8","Agent",1,0,{"payload-private-marker",{}, {}}});
        const auto task=f.launch(float(version)); auto view=std::make_shared<View>(); s.attachLogDeleter(task,view);
        const auto before=*s.state(); const auto disk=files(f.home);
        auto target=s.prepareRemoteLogTarget(reference,{0,LogTargetPosition{15,140}});
        require(target.outcome()==LogTargetOutcome::Deleter && s.state()->sameWorld(before),"Current statement target was unavailable or published early");
        s.commitLogTarget(target);
        require(s.security()->progress.tracing,"Current account Monitor did not begin tracing accepted tool work");
        for (unsigned i=0;i<100 && s.logDeleter(task)->slot!=-1;++i) f.step();
        require(s.logDeleter(task)->slot==-1 && s.tasks()->selected()==task,"Current-account work did not complete");
        auto pairs=before.account.logs.entries();
        if (version<=2) pairs[0].visible=AccessLog{receipt.date,version==1 ? "Unknown" : " "," ",-1,0,{}};
        else if (version==3) pairs[0].visible=AccessLog{receipt.date,catalog.source,catalog.owner,1,0,
            {formatSessionText(content,"en",catalog.description),{}, {}}};
        else pairs.erase(pairs.begin());
        auto expected=before; expected.account.logs=SessionAccountLogBank::restore(pairs);
        require(s.state()->sameWorld(expected) && files(f.home)==disk,"Current editing changed money, another bank, RNG or untouched catalog recipes");
        const BankTransferSubmission transfer{{Test::companyInternal,"50"},{reference.bank,std::to_string(reference.number)},500};
        const auto investigation=evaluateBankRobbery(content,transfer,[&](const auto &key) {
            return key==transfer.destination ? BankRobberyEvidence{BankRobberyEvidence::State::Known,s.state()->account.logs.originalEvidence()} :
                BankRobberyEvidence{BankRobberyEvidence::State::Missing,{}};
        });
        require(investigation==(version==4 ? BankRobberyOutcome::Clear : BankRobberyOutcome::Caught),"Current editing lost or retained the wrong investigation originals");
        s.save(SessionStorage(f.home),content);
        auto reopened=prepareSession(SessionStorage(f.home),content,f.profile,{});
        require(reopened.state()->account.logs==s.state()->account.logs,"Save/reload changed edited current-account pairs");
        const auto bytes=encodeSessionRecord(*reopened.state(),content);
        std::ofstream out(root/(scenario+".expected"),std::ios::binary); out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
        std::cout<<scenario<<" "<<digest(f.record())<<'\n';
        s.tasks()->deselect(); auto idle=s.prepareRemoteLogTarget(reference,{0,{}});
        require(idle.outcome()==LogTargetOutcome::NoTarget,"An idle current statement reported an editing failure"); s.commitLogTarget(idle);
    }
    {
        scenario="current-custom"; const auto selected=ContentSet::load({base,root/"no-offers",root/scenario},&icu);
        const SessionAccountLog catalog{123,"unknown","Agent",1,0,
            {"org.hackerelite.base:session.initialize","org.hackerelite.base:session.mail.welcome.subject",{}}};
        SessionAccountLogBank logs; logs.appendRaw({234,"192.0.2.1","Agent",7,1,{"raw",{}, {}}});
        logs.append(catalog); logs.appendRaw({345,"192.0.2.2","Agent",6,0,{"other",{}, {}}}); logs.append(catalog);
        const auto before=logs;
        LogDeleterRule rule(selected); const auto result=rule.advance(logs.editingEvidence(),{},1,1,true,123,{});
        unsigned formatted=0;
        const auto edited=logs.applyDeletion(result,[&](const auto &text) { ++formatted; return formatSessionText(selected,"en",text); });
        const auto &first=std::get<AccessLog>(*edited.entries()[0].visible);
        const auto &second=std::get<AccessLog>(*edited.entries()[1].visible);
        const auto &moved=std::get<AccessLog>(*edited.entries()[2].visible);
        require(first.date==234 && first.suspicious==-7 && first.data[0]==formatSessionText(selected,"en",catalog.description) &&
            first.data[1]=="" && second.date==345 && second.suspicious==1 && second.data[0]=="" && second.data[1]=="" &&
            edited.entries()[0].original==logs.entries()[0].original && edited.entries()[1].original==logs.entries()[2].original &&
            edited.entries()[2].original==logs.entries()[3].original && moved.date==catalog.date &&
            moved.data[0]==first.data[0] && moved.data[1]=="moved" && formatted==2 && result.randomSeed!=123 && logs==before,
            "Custom copy/data/shift edits lost catalog provenance, raw null/empty data or original pairs");
        rejects([&] { (void)logs.applyDeletion(result,[](const auto &) -> std::string { throw std::runtime_error("Formatting failed"); }); });
        rejects([&] { (void)logs.applyDeletion(result,[](const auto &) { return std::string(AccessLogBank::maxDataBytes+1,'x'); }); });
        require(logs==before,"Failed catalog materialization changed accepted evidence");
    }
    for (const auto name:{"current-world-error","current-stale","current-proxy","current-target-error"}) {
        scenario=name; Fixture f(content,root/scenario,scenario=="current-proxy" ? Domain::CurrentProxy : Domain::Financial); auto &s=f.session;
        const auto reference=FinancialAccountReference{s.state()->account.bank,std::int32_t(s.state()->account.number)};
        f.disconnect();
        auto route=s.prepareConnection({"127.0.0.1",reference.bank},true,content); s.commitConnection(route);
        auto login=s.prepareAuthentication(std::to_string(reference.number),f.profile.registration.password);
        require(bool(login),"Current failure fixture login rejected"); s.commitAuthentication(*login);
        s.state()->account.logs.appendRaw({s.state()->date,"192.0.2.8","Agent",7,0,{"payload-private-marker","500",{}}});
        const auto before=*s.state(); const auto task=f.launch(); auto view=std::make_shared<View>(); s.attachLogDeleter(task,view);
        if (scenario=="current-target-error") {
            view->preflight=[] { throw std::runtime_error("log-task-private-marker"); };
            rejects([&] { auto target=s.prepareRemoteLogTarget(reference,{0,{}}); });
            require(!s.logDeleter(task) && s.state()->sameWorld(before),"Failed current target changed canonical state"); continue;
        }
        auto target=s.prepareRemoteLogTarget(reference,{0,{}}); const auto outcome=target.outcome(); s.commitLogTarget(target);
        if (scenario=="current-proxy") {
            require(outcome==LogTargetOutcome::ProxyDenied,"Current Proxy did not deny targeting");
            require(s.tasks()->selected()==task && s.state()->sameWorld(before),"Current Proxy denial changed world or selection"); continue;
        }
        view->world=[&] {
            if (scenario=="current-stale") ++s.state()->account.balance;
            else throw std::runtime_error("log-task-private-marker");
        };
        rejects([&] { for (unsigned i=0;i<100 && s.logDeleter(task);++i) f.step(); });
        auto expected=before; if (scenario=="current-stale") ++expected.account.balance;
        require(!s.logDeleter(task) && s.state()->sameWorld(expected),"Failed current publication changed evidence/RNG");
    }
    {
        scenario="ignored-and-empty"; Fixture f(content,root/scenario); auto &s=f.session;
        const auto file=s.runInstalledSoftware("File_Deleter",1,content,"en"); require(bool(file),"File Deleter fixture launch failed");
        const auto before=f.record(); auto ignored=f.target(); require(ignored.outcome()==LogTargetOutcome::Ignored,"A file task accepted a LogBank");
        s.commitLogTarget(ignored); require(!s.tasks()->selected() && !s.security()->progress.tracing && f.record()==before,"Ignored target changed world/trace/selection");
        const auto task=f.launch(); auto view=std::make_shared<View>(); s.attachLogDeleter(task,view);
        auto pairs=f.bank().entries(); pairs[1].visible.reset(); f.bank()=AccessLogBank::restore(pairs);
        auto empty=f.target(1); require(!empty.stateAfter(),"Empty version-1 target prepared tracing"); s.commitLogTarget(empty);
        require(s.logDeleter(task)->slot==-1 && !s.tasks()->selected() && !s.security()->progress.tracing,"Rejected empty slot bound a task or began tracing");
    }
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {
        if (argc<4) return 2;
        bool logging=false; std::string resume;
        for (int i=4;i<argc;++i) { const auto arg=fs::path(argv[i]).string(); if (arg=="--logging") logging=true; else resume=arg; }
        run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]),logging,resume); return 0;
    } catch (const std::exception &why) { std::cerr<<scenario<<": "<<why.what()<<'\n'; return 1; }
}
