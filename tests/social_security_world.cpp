// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/world_population.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); }
    catch (const std::exception &e) {
        require(std::string_view(e.what()).find("social-world-private-marker") == std::string_view::npos,
                "Social failure exposed private script errors");
        return;
    }
    throw std::runtime_error("Expected social preparation rejection");
}
Image mask() { return {594,315,std::vector<std::uint8_t>(594*315*4,255)}; }
std::vector<std::uint8_t> bytes(std::string_view s) { return {s.begin(),s.end()}; }
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root); profile.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create social checkpoint");
}
void retains(const SessionState &before, SessionState after, const ContentSet &content) {
    after.hosts.resize(before.hosts.size());
    after.companyWorld->computers.resize(before.companyWorld->computers.size());
    after.companyWorld->companies.resize(before.companyWorld->companies.size());
    after.socialSecurity=before.socialSecurity;after.randomSeed=before.randomSeed;
    require(encodeSessionRecord(after,content)==encodeSessionRecord(before,content),
            "Social generation changed existing people/academic/world/mission facts");
}
void run(const fs::path &data,const fs::path &base,const fs::path &root,bool restart) {
    IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    const OnboardingProfile profile{{"Agent","social-world-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []()->Image{throw std::runtime_error("Known social fact read a map");},
        [](std::string_view)->std::vector<std::uint8_t>{throw std::runtime_error("Known social fact read resources");}};
    if (restart) {
        const auto changed=selected("module-error");SessionStorage storage(root/"saved");
        const auto saved=storage.load(profile,changed);
        require(saved && saved->state.socialSecurity && saved->state.socialSecurity->host,"Fresh process lost social role");
        auto opening=prepareSession(storage,changed,profile,{}, {},&unavailable);
        require(encodeSessionRecord(*opening.state(),changed)==saved->record,
                "Fresh process reran known social/population rules or changed bank/RNG");
        GameSession game;game.publish(opening,changed);
        require(game.state()->socialSecurity==saved->state.socialSecurity &&
                    game.state()->companyWorld==saved->state.companyWorld,"Social publication changed known facts");
        std::cout<<"Fresh process retained social roles/banks/RNG under changed providers without source access or writes\n";
        return;
    }
    auto state=createSession(content,profile,mask(),SessionRandom(12345));
    // Keep the social source independent of unrelated world-family resources.
    state.initializedWorld.emplace();state.criminal.emplace();state.financial.emplace();
    Test::addCompanyWorld(state);state.generation=1;state.randomSeed=12345;
    state.companyWorld->companies.push_back({"Government","","",1,5,10,-20,false});
    state.population=SessionPopulation{31,{
        {9,"Zed Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,0,0,0,true,{}},
        {2,"Ada Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,21,1,1,true,{}},
        {17,"Zoë Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,150,2,2,false,{}}},Test::companyInternal};
    state.companyWorld->computers[1].records.append({{"Name","Existing Academic"},{"Other","Preserve"}});
    std::vector<std::string> reads;int masks=0;
    const CompanyWorldSource source{[&]{++masks;return mask();},[&](std::string_view key){
        reads.emplace_back(key);
        if (key=="data/wordlist.txt") return bytes("alpha\nbravo\ncharlie\n");
        if (key=="data/social-words.txt") return bytes("Lua-password\n");
        if (key=="data/social-stage-complete.txt") return bytes("complete");
        if (key=="data/fornames.txt") return bytes("Ada\nRobin\nDiscarded\n");
        if (key=="data/surnames.txt" || key=="data/agentaliases.txt") {
            std::string pool;
            for (int i=0;i<160;++i) pool+=(key=="data/surnames.txt" ? "Surname" : "Alias")+std::to_string(i)+'\n';
            return bytes(pool+"Discarded\n");
        }
        throw std::runtime_error("Unexpected social resource");
    }};
    Json vectors;std::ifstream(root/"vectors.json")>>vectors;
    for (const auto &v:vectors) {
        auto input=state;input.randomSeed=v.at("seed").get<std::uint32_t>();
        for (auto &host:input.hosts) host.location={v.at("occupied")[0].get<std::int32_t>(),v.at("occupied")[1].get<std::int32_t>()};
        reads.clear();masks=0;
        const auto result=prepareSocialSecurity(content,input,source);
        require(result.socialSecurity && result.socialSecurity->host=="653.76.235.432" && masks==1 &&
                    reads==std::vector<std::string>{"data/wordlist.txt"} && result.randomSeed==v.at("after").get<std::uint32_t>(),
                "Default social role, source cache or ordered RNG differs");
        const auto *computer=result.findComputer(*result.socialSecurity->host);
        const auto *host=result.findHost(computer->address);
        require(computer->revelationVersion == 0.0f, "Default birth omitted native clean Revelation state");
        require(computer->name=="International Social Security Database" && computer->company=="Government" &&
                    computer->security==SecurityComputer{0,15,5,{{1,1,true,false},{4,1,true,false}}} &&
                    computer->loginDifficulty==120 && computer->running && computer->externallyOpen && host &&
                    host->location.x==v.at("x") && host->location.y==v.at("y") && host->listed &&
                    host->display==1 && host->targetable==false && !host->files &&
                    formatSessionText(content,"en",host->name)==computer->name,
                "Default social computer/security/presentation facts differ");
        const auto &bank=computer->records;
        require(bank.entries().size()==7 && bank.nextId()==8,"Social account/data identity counter differs");
        for (std::size_t i=0;i<bank.entries().size();++i)
            require(bank.entries()[i].id==v.at("records")[i].at("id") &&
                        bank.entries()[i].fields==v.at("records")[i].at("fields").get<RecordFields>(),
                    "Social field bytes, lexical sort, equal order or registered insertion differs");
        retains(input,result,content);
        require(prepareSocialSecurity(selected("module-error"),result,unavailable).socialSecurity==result.socialSecurity,
                "Known social role activated changed provider or source");
    }
    reads.clear();
    const auto paths=prepareSocialSecurity(selected("paths"),state,source);
    require(reads==std::vector<std::string>{"data/social-words.txt"} &&
                std::ranges::all_of(paths.findComputer(*paths.socialSecurity->host)->accounts(),[](const auto &a){return a.password=="Lua-password";}),
            "Lua social resource path fell back to retail passwords");
    const auto customContent=selected("custom");
    const auto custom=prepareSocialSecurity(customContent,state,unavailable);
    require(custom.socialSecurity && custom.socialSecurity->host=="lua-social","Lua social endpoint was overridden");
    const auto *computer=custom.findComputer("lua-social");
    require(computer && computer->name=="Lua Civic Store" && computer->company=="Lua Civic Owner" &&
                computer->loginDifficulty==17 && computer->security.systems==std::vector<SecuritySystemState>{{1,2,false,false}},
            "Lua social computer/accounts/security bypassed selection");
    const auto &entries=computer->records.entries();
    require(entries.size()==4 && entries[0].id==4 && entries[1].id==1 && entries[2].id==2 && entries[3].id==3 &&
                entries[0].fields.at("Name")=="Agent" && entries[2].fields.at("Name")=="Zoë Human" &&
                entries[3].fields.at("Name")=="Ada Human" && entries[0].fields.at("Personal Status")=="Lua 99" &&
                entries[2].fields.at("Personal Status")=="Lua 150" && !entries[0].fields.contains("D.O.B"),
            "Lua cohort/filter/sort key, equal insertion order or nested record replacement differs");
    SessionRandom random(state.randomSeed);for (int i=0;i<3;++i) random.draw(7,7);
    require(custom.randomSeed==random.state(),"Nested custom social record draws were not staged in order");
    retains(state,custom,customContent);
    const auto empty=prepareSocialSecurity(selected("empty"),state,unavailable);
    require(empty.socialSecurity && !empty.socialSecurity->host && empty.randomSeed==state.randomSeed,
            "Explicit empty social selection was populated");
    require(prepareSocialSecurity(selected("module-error"),empty,unavailable).socialSecurity==empty.socialSecurity,
            "Known social absence activated changed providers");
    auto noGovernment=state;noGovernment.companyWorld->companies.pop_back();
    const auto absent=prepareSocialSecurity(content,noGovernment,unavailable);
    require(absent.socialSecurity && !absent.socialSecurity->host && absent.randomSeed==noGovernment.randomSeed,
            "Default invented a missing Government company or read source for an absent role");
    const auto original=encodeSessionRecord(state,content);
    for (const auto name:{"module-error","module-host","missing-world","double-world","double-role","old-computer",
                         "old-account","unknown-person","unknown-account","missing-sort","people-host","late-error",
                         "bad-key","budget","feature","retired","signature","schema","missing-export","nested-error"}) {
        const auto count=reads.size();rejects([&]{prepareSocialSecurity(selected(name),state,source);});
        require(encodeSessionRecord(state,content)==original,"Failed social candidate changed caller facts/RNG");
        if (std::string_view(name)=="bad-key") require(reads.size()==count,"Invalid social key reached resource source");
    }
    auto token=std::make_shared<std::atomic_bool>(true);
    rejects([&]{prepareSocialSecurity(content,state,source,token);});
    token->store(false);
    const CompanyWorldSource cancelSource{source.mask,[&](std::string_view key){token->store(true);return source.read(key);}};
    rejects([&]{prepareSocialSecurity(content,state,cancelSource,token);});
    require(encodeSessionRecord(state,content)==original,"Cancelled nested generation published social facts/RNG");
    checkpoint(root/"failed-opening",profile);SessionStorage failed(root/"failed-opening");
    auto missing=state;missing.population.reset();missing.companyWorld->companies.pop_back();missing.generation=0;
    failed.save(missing,content);const auto retained=failed.load(profile,content)->record;
    reads.clear();const auto broken=selected("opening-error");
    rejects([&]{prepareSession(failed,broken,profile,{}, {},&source);});
    require(std::ranges::find(reads,"data/social-stage-complete.txt")!=reads.end() &&
                failed.load(profile,content)->record==retained,
            "Failed social opening did not reach nested population/records or published partial world state");
    checkpoint(root/"saved",profile);SessionStorage storage(root/"saved");
    auto older=state;older.generation=0;storage.save(older,content);
    const auto prior=storage.load(profile,content)->record;
    auto opening=prepareSession(storage,content,profile,{}, {},&source);
    require(opening.state()->socialSecurity && opening.state()->socialSecurity->host &&
                opening.state()->population==state.population && opening.state()->missions==state.missions &&
                storage.load(profile,content)->record==prior,"Missing social preparation changed known facts or wrote storage");
    GameSession game;game.publish(opening,content);
    require(storage.load(profile,content)->record==prior,"Restored social publication saved without an explicit request");
    game.save(storage,content);
    checkpoint(root/"created",profile);SessionStorage fresh(root/"created");
    auto created=prepareSession(fresh,content,profile,[&](ScriptCancellation){auto input=state;input.generation=0;return input;},{},&source);
    require(created.state()->socialSecurity && created.state()->socialSecurity->host,"New opening skipped social preparation");
    GameSession newGame;newGame.publish(created,content);
    require(fresh.load(profile,content)->state.socialSecurity==newGame.state()->socialSecurity,
            "First save omitted the social preparation fact");
    std::cout<<"Independent social position/account/field/RNG vectors, custom worlds, scoped failures and opening publication passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {if(argc!=4 && argc!=5)return 2;run(argv[1],argv[2],argv[3],argc==5);return 0;}
    catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
