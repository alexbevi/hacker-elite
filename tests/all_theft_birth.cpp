// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "mission_generation_world_fixture.h"
#include "game/game_session.h"
#include "game/world_limits.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "resources/resources.h"
#include <fstream>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
Json wire(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return Json::parse(bytes.begin()+8, bytes.end()-4).at("state");
}
auto files(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> result;
    for (const auto &entry : fs::directory_iterator(root)) if (entry.is_regular_file())
        result.emplace(entry.path().filename(),std::pair{Detail::readFile(entry.path(),4*1024*1024),entry.last_write_time()});
    return result;
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restore) {
    Json test;std::ifstream(root/"case.json")>>test;
    const IcuData icu(data);
    std::vector<fs::path> packs{base,root/(restore ? "poison" : "parent")};
    if (!restore && test.value("factory",false)) packs.push_back(root/"factory");
    const auto content=ContentSet::load(packs,&icu);
    const auto home=root/"profiles";
    Resources resources;resources.load(root/"resources",ResourceVariant::MacOS);
    OnboardingProfile profile{{"Agent","birth-private-marker"},{3,true},OnboardingProfile::Stage::GatewaySelected,
        captureOnboardingIdentity(content)};
    SessionStorage storage(home);GameSession game;
    if (restore) {
        require(OnboardingProfiles(home).load("Agent",profile).succeeded(),"Missing birth profile");
        const auto snapshot=files(home);const auto saved=storage.load(profile,content);
        require(bool(saved),"Missing birth slot");
        auto opening=prepareSession(storage,content,profile,{}, {},nullptr,resources.reader());
        require(opening.state()->sameWorld(saved->state) && files(home)==snapshot,"Opening replayed a saved target birth or wrote its slot");
        std::ofstream(root/"restored.json")<<wire(*opening.state(),content).dump();return;
    }
    fs::create_directory(home);OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded()&&profiles.complete(profile).succeeded(),"Cannot create birth profile");
    profile.stage=OnboardingProfile::Stage::GatewayConnected;
    const auto factory=[&](ScriptCancellation) {
        auto state=Test::missionGenerationWorld(content,profile);state.generation=0;state.gateway.definitionValue=0;
        for (auto &computer:state.companyWorld->computers) computer.security.type=1;
        if (test.value("collision",false)) for (std::size_t i=0;i<2;++i)
            state.companyWorld->computers[i*2].name=state.companyWorld->companies[i].name+" Internal Services Machine";
        if (test.contains("room")) while (state.hosts.size()<maxWorldHosts-test.at("room").get<unsigned>()) {
            auto host=*state.findHost(Test::companyPublic);host.address="birth-extra-"+std::to_string(state.hosts.size());
            state.hosts.push_back(std::move(host));
        }
        if (test.value("excluded",false)) for (const std::string name:{"Player","Government","Uplink","Sample Company","ARC","Arunmor","Darwin Research Associates","Inactive"})
            state.companyWorld->companies.push_back({name,{}, {},name=="Inactive"?0:2,3,0,0,false});
        return state;
    };
    auto opening=prepareSession(storage,content,profile,factory,{},nullptr,resources.reader());game.publish(opening,content);
    auto &state=*game.state();state.bootComplete=true;state.speed=1;
    const auto first=state.date;
    state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
    state.worldSchedule->insertPack(first, Test::basePackEvent("mission-generation"));
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset,
                            WorldEventKind::RecentHackCheck})
        state.worldSchedule->insertPack(first+1000000, Test::basePackEvent(worldEventKindName(kind)));
    state.loanInterestNext=first+1000000;state.date=first+1;state.worldNextUpdate=first;state.randomSeed=test.value("seed",11u);
    game.save(storage,content);
    const auto before=state;const auto snapshot=files(home);
    Json output{{"before",wire(before,content)}};
    const auto *borrowed=&*state.findHost("10.20.30.43")->files;
    try {
        auto pending=game.prepareWorldUpdate();
        require(state.sameWorld(before)&&files(home)==snapshot,"Birth preparation changed live state or storage");
        require(std::equal(before.hosts.begin(),before.hosts.end(),pending.state().hosts.begin())&&
            std::equal(before.companyWorld->computers.begin(),before.companyWorld->computers.end(),pending.state().companyWorld->computers.begin()),
            "Birth preparation changed a captured host or computer");
        output["generation"]=wire(pending.state(),content);
        if (test.value("stale",false)) {
            SessionRandom changedRandom(state.randomSeed);
                    changedRandom.draw(0, 0);
                    state.randomSeed = changedRandom.state();
                    const auto changed=state;bool rejected=false;
            try {game.commitSecurity(pending);} catch (const std::exception &) {rejected=true;}
            require(rejected&&state.sameWorld(changed)&&files(home)==snapshot,"Stale target birth published a partial world");
            output["stale"]=true;
        } else {
            game.commitSecurity(pending);
            require(&*state.findHost("10.20.30.43")->files==borrowed&&files(home)==snapshot,"Birth publication replaced a borrowed bank or saved implicitly");
            const auto &born=state.companyWorld->computers[before.companyWorld->computers.size()];
            const auto address=born.address;const auto account=born.accounts().front();
            auto connection=game.prepareConnection({"127.0.0.1",address},true,content);game.commitConnection(connection);
            auto login=game.prepareAuthentication(account.name,account.password);
            require(login&&game.permitsRemote(*login,RemoteOperation::ListFiles),"Published newborn lacks current account/file authority");
            game.commitAuthentication(*login);
            auto leave=game.prepareConnection({"127.0.0.1"},false,content);game.commitConnection(leave);
            game.save(storage,content);output["saved"]=wire(state,content);
        }
    } catch (const ScriptError &error) {
        require(state.sameWorld(before)&&files(home)==snapshot,"Failed target birth changed world or slot");
        require(std::string_view(error.what()).find("birth-private-marker")==std::string_view::npos,"Private birth failure escaped");
        output["error"]=int(error.reason);
    } catch (const std::exception &error) {
        require(state.sameWorld(before)&&files(home)==snapshot,"Failed target birth changed world or slot");
        require(std::string_view(error.what()).find("birth-private-marker")==std::string_view::npos,"Private birth failure escaped");
        output["error"]=0;
    }
    if (output.contains("error")) {
        bool rejected=false;
        try {(void)game.prepareWorldUpdate();} catch (const std::exception &) {rejected=true;}
        require(rejected&&state.sameWorld(before)&&files(home)==snapshot,"Failed birth retried its provider or changed state");
    }
    std::ofstream(root/"observed.json")<<output.dump();
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]),argc==5);return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
