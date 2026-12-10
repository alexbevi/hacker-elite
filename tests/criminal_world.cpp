// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "game/world_population.h"
#include "game/session_creation.h"
#include "game/session_storage.h"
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
        require(std::string_view(e.what()).find("criminal-world-private-marker") == std::string_view::npos,
                "Criminal failure exposed private script errors");
        return;
    }
    throw std::runtime_error("Expected criminal preparation rejection");
}
Image mask() { return {594,315,std::vector<std::uint8_t>(594*315*4,255)}; }
std::vector<std::uint8_t> bytes(std::string_view s) { return {s.begin(),s.end()}; }
void checkpoint(const fs::path &root, OnboardingProfile profile) {
    fs::create_directory(root); profile.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(root);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(), "Cannot create criminal checkpoint");
}
void retains(const SessionState &before, SessionState after, const ContentSet &content) {
    after.hosts.resize(before.hosts.size());
    after.companyWorld->computers.resize(before.companyWorld->computers.size());
    after.companyWorld->companies.resize(before.companyWorld->companies.size());
    after.criminal=before.criminal;after.randomSeed=before.randomSeed;
    require(encodeSessionRecord(after,content)==encodeSessionRecord(before,content),
            "Criminal generation changed existing people/roles/banks/mission facts");
}
void run(const fs::path &data,const fs::path &base,const fs::path &root,bool restart) {
    IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    const OnboardingProfile profile{{"Agent","criminal-world-private-key"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    const CompanyWorldSource unavailable{
        []()->Image{throw std::runtime_error("Known criminal facts read a map");},
        [](std::string_view)->std::vector<std::uint8_t>{throw std::runtime_error("Known criminal facts read resources");}};
    if (restart) {
        const auto changed=selected("module-error");
        for (const auto name:{"default","custom","absent"}) {
            SessionStorage storage(root/"saved"/name);
            const auto saved=storage.load(profile,changed);
            require(saved && saved->state.criminal,"Fresh process lost criminal preparation");
            const auto restored=prepareCriminalWorld(changed,saved->state,unavailable);
            require(encodeSessionRecord(restored,changed)==saved->record &&
                        storage.load(profile,changed)->record==saved->record,
                    "Fresh process activated known criminal rules or changed bank/RNG/storage");
        }
        std::cout<<"Fresh process retained criminal roles/banks/RNG under changed providers without source access or writes\n";
        return;
    }
    auto state=createSession(content,profile,mask(),SessionRandom(12345));
    Test::addCompanyWorld(state);state.generation=1;state.randomSeed=12345;state.playerConvictions.reset();
    state.companyWorld->companies.push_back({"Government","","",1,5,10,-20,false});
    state.population=SessionPopulation{31,{
        {9,"Zed Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,0,0,0,true,{}, {.uplink=8}},
        {2,"Ada Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,21,1,1,true,SessionAgentFacts{"Ada alias"}, {.uplink=16}},
        {17,"Zoë Human",Test::companyInternal,Test::companyInternal,Test::companyPublic,150,2,2,false,SessionAgentFacts{"Zoë alias"}, {.uplink=1}}},Test::companyInternal};
    state.socialSecurity.emplace();state.initializedWorld.emplace();
    state.companyWorld->computers[1].cypherDifficulty=91;
    auto &existing=state.companyWorld->computers[1].records;
    const auto removed=existing.append({{"Name","Retired"}});existing.erase(removed);
    existing.append({{"Name","Existing Academic"},{"Other","Preserve é\r\n"}});
    std::vector<std::string> reads;int masks=0;bool shortWords=false;
    const CompanyWorldSource source{[&]{++masks;return mask();},[&](std::string_view key){
        reads.emplace_back(key);
        if (key=="data/wordlist.txt") return bytes(shortWords ? "a\nbravo\ncharlie\n" : "alpha\nbravo\ncharlie\n");
        if (key=="data/criminal-words.txt") return bytes("lua\n");
        throw std::runtime_error("Unexpected criminal resource");
    }};
    Json vectors;std::ifstream(root/"vectors.json")>>vectors;
    for (const auto &v:vectors) {
        auto input=state;input.randomSeed=v.at("seed").get<std::uint32_t>();shortWords=v.at("short").get<bool>();
        for (auto &host:input.hosts) host.location={v.at("occupied")[0].get<std::int32_t>(),v.at("occupied")[1].get<std::int32_t>()};
        reads.clear();masks=0;
        const auto result=prepareCriminalWorld(content,input,source);
        require(result.criminal && result.criminal->host=="785.234.87.124" && masks==1 &&
                    reads==std::vector<std::string>{"data/wordlist.txt"} && result.randomSeed==v.at("after").get<std::uint32_t>(),
                "Default criminal role, source cache or ordered RNG differs");
        const auto *computer=result.findComputer(*result.criminal->host);
        const auto *host=result.findHost(computer->address);
        require(computer->revelationVersion == 0.0f, "Default birth omitted native clean Revelation state");
        require(computer->name=="Global Criminal Database" && computer->company=="Government" &&
                    computer->security==SecurityComputer{0,10,9,{{1,1,true,false},{4,1,true,false}}} &&
                    computer->loginDifficulty==180 && computer->cypherDifficulty==180 &&
                    computer->running && computer->externallyOpen && host &&
                    host->location.x==v.at("x") && host->location.y==v.at("y") && host->listed &&
                    host->display==1 && host->targetable==false && !host->files &&
                    formatSessionText(content,"en",host->name)==computer->name,
                "Default criminal metadata, challenge setup or display facts differ");
        const auto &bank=computer->records;
        require(bank.entries().size()==7 && bank.nextId()==8,"Criminal account/data identity counter differs");
        for (std::size_t i=0;i<bank.entries().size();++i)
            require(bank.entries()[i].id==v.at("records")[i].at("id") &&
                        bank.entries()[i].fields==v.at("records")[i].at("fields").get<RecordFields>(),
                    "Criminal passwords, conviction bytes, Name sorting or registered insertion differs");
        retains(input,result,content);
        require(prepareCriminalWorld(selected("module-error"),result,unavailable).criminal==result.criminal,
                "Known criminal role activated changed provider or source");
    }
    reads.clear();shortWords=false;
    const auto paths=prepareCriminalWorld(selected("paths"),state,source);
    require(reads==std::vector<std::string>{"data/criminal-words.txt"} &&
                paths.findComputer(*paths.criminal->host)->records.first("Name","readonly")->fields.at("Password")=="lua",
            "Lua criminal resource path fell back to retail passwords");
    const auto customContent=selected("custom");
    const auto custom=prepareCriminalWorld(customContent,state,unavailable);
    require(custom.criminal && custom.criminal->host=="lua-criminal","Lua criminal endpoint was overridden");
    const auto *computer=custom.findComputer("lua-criminal");
    require(computer && computer->name=="Lua Justice Store" && computer->company=="Lua Justice Owner" &&
                computer->loginDifficulty==17 && computer->cypherDifficulty==23 &&
                computer->security.systems==std::vector<SecuritySystemState>{{1,2,false,false}},
            "Lua criminal metadata/challenges bypassed selection");
    const auto &entries=computer->records.entries();
    require(entries.size()==4 && entries[0].id==4 && entries[1].id==1 && entries[2].id==2 && entries[3].id==3 &&
                entries[0].fields.at("Name")=="Agent" && entries[2].fields.at("Name")=="Zoë Human" &&
                entries[3].fields.at("Name")=="Ada Human" && entries[0].fields.at("Convictions")=="Lua 99/7" &&
                entries[0].fields.at("Extra")=="custom field" && entries[2].fields.at("Convictions")=="Lua 150/1" &&
                entries[3].fields.at("Convictions")=="Lua 21/16",
            "Lua cohort/rating/filter/sort, new-record patch or nested replacement differs");
    SessionRandom random(state.randomSeed);for (int i=0;i<3;++i) random.draw(7,7);
    require(custom.randomSeed==random.state(),"Nested custom criminal draws were not staged in order");
    retains(state,custom,customContent);
    auto unknownCompanies=state;unknownCompanies.companyWorld.reset();unknownCompanies.population.reset();
    rejects([&]{prepareCriminalWorld(content,unknownCompanies,unavailable);});
    unknownCompanies.criminal.emplace();
    require(prepareCriminalWorld(selected("module-error"),unknownCompanies,unavailable).criminal==unknownCompanies.criminal,
            "Known criminal absence required unrelated missing phases");
    auto unknownPeople=state;unknownPeople.population.reset();
    rejects([&]{prepareCriminalWorld(content,unknownPeople,unavailable);});
    const auto empty=prepareCriminalWorld(selected("empty"),state,unavailable);
    require(empty.criminal && !empty.criminal->host && empty.randomSeed==state.randomSeed,
            "Explicit empty criminal selection was populated");
    require(prepareCriminalWorld(selected("module-error"),empty,unavailable).criminal==empty.criminal,
            "Known criminal absence activated changed providers");
    auto noGovernment=state;noGovernment.companyWorld->companies.pop_back();
    const auto absent=prepareCriminalWorld(content,noGovernment,unavailable);
    require(absent.criminal && !absent.criminal->host && absent.randomSeed==noGovernment.randomSeed,
            "Default invented Government or read sources for an absent role");
    for (const std::string &history:{"", "Known é\r\nhistory", "None"}) {
        auto legacy=state;legacy.playerConvictions=history;
        const auto prepared=prepareCriminalWorld(content,legacy,source);
        require(prepared.playerConvictions==legacy.playerConvictions &&
                    prepared.findComputer(*prepared.criminal->host)->records.first("Name","Agent")->fields.at("Convictions")==history,
                "Default initialization overwrote known legacy registered history");
        const auto before = encodeSessionRecord(legacy, content);
        rejects([&]{prepareCriminalWorld(customContent, legacy, unavailable);});
        require(encodeSessionRecord(legacy, content) == before, "Rejected migration changed known history or caller state");
        const auto preserved = prepareCriminalWorld(selected("preserve"), legacy, unavailable);
        require(preserved.playerCriminalHistory() == history && preserved.playerConvictions == history,
                "Custom migration could not preserve known legacy history through public hosts");
        auto edited = prepared;
        const auto id = edited.findComputer(*edited.criminal->host)->records.first("Name", "Agent")->id;
        edited.companyWorld->computers.back().records.setField(id, "Convictions", "Later edit\n");
        require(prepareCriminalWorld(selected("module-error"), edited, unavailable).playerCriminalHistory() == "Later edit\n",
                "Known canonical history was revalidated against a stale compatibility carrier");
    }
    const auto original=encodeSessionRecord(state,content);
    for (const auto name:{"module-error","module-host","missing-world","double-world","double-role","old-computer",
                         "old-cypher","double-cypher","negative-cypher","old-record","unknown-record","unknown-person",
                         "missing-sort","people-host","unknown-history","late-error","bad-key","budget","feature",
                         "signature","schema","missing-export","nested-error","nested-budget"}) {
        const auto count=reads.size();rejects([&]{prepareCriminalWorld(selected(name),state,source);});
        require(encodeSessionRecord(state,content)==original,"Failed criminal candidate changed caller facts/RNG");
        if (std::string_view(name)=="bad-key") require(reads.size()==count,"Invalid criminal key reached resource source");
    }
    auto conflict=state;
    auto duplicate=state.hosts.front();duplicate.address="785.234.87.124";conflict.hosts.push_back(duplicate);
    const auto conflicting=encodeSessionRecord(conflict,content);
    rejects([&]{prepareCriminalWorld(content,conflict,source);});
    require(encodeSessionRecord(conflict,content)==conflicting,"Conflicting endpoint published partial criminal state");
    auto token=std::make_shared<std::atomic_bool>(true);
    rejects([&]{prepareCriminalWorld(content,state,source,token);});
    token->store(false);
    const CompanyWorldSource cancelSource{source.mask,[&](std::string_view key){token->store(true);return source.read(key);}};
    rejects([&]{prepareCriminalWorld(content,state,cancelSource,token);});
    require(encodeSessionRecord(state,content)==original,"Cancelled criminal generation published facts/RNG");
    fs::create_directory(root/"saved");
    for (const auto &[name, value]:std::vector<std::pair<std::string,SessionState>>{
            {"default",prepareCriminalWorld(content,state,source)}, {"custom",custom}, {"absent",absent}}) {
        checkpoint(root/"saved"/name,profile);SessionStorage storage(root/"saved"/name);
        const auto &savingContent=name=="custom" ? customContent : content;
        auto saved=value;saved.generation=0;storage.save(saved,savingContent);
        require(storage.load(profile,savingContent)->state.criminal==value.criminal,"Explicit save lost criminal preparation");
    }
    std::cout<<"Nine independent criminal world/password/record/RNG vectors, custom selection and failure/legacy storage passed\n";
}
}
int main(int argc,char **argv) {
    try {
        if (argc!=4 && argc!=5) throw std::runtime_error("Expected ICU, base, fixture root and optional restart");
        run(argv[1],argv[2],argv[3],argc==5);return 0;
    } catch (const std::exception &e) { std::cerr<<"Criminal world contract: "<<e.what()<<'\n';return 1; }
}
