// SPDX-License-Identifier: GPL-3.0-or-later
#include "company_world_fixture.h"
#include "debug/log.h"
#include "game/all_file_generation.h"
#include "game/all_file_theft.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <algorithm>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
constexpr auto target = "10.20.30.43";
SessionHost &writableHost(SessionState &state, std::string_view address) {
    return *std::ranges::find(state.hosts,address,&SessionHost::address);
}
SessionComputer &writableComputer(SessionState &state, std::string_view address) {
    return *std::ranges::find(state.companyWorld->computers,address,&SessionComputer::address);
}
Json files(const FileBank &bank) {
    Json result = Json::array();
    for (const auto &entry : bank.entries()) {
        if (!entry) { result.push_back(nullptr); continue; }
        const auto &f = *entry;
        result.push_back({{"id",f.id},{"title",f.data.title},{"size",f.data.size},{"encrypted",f.data.encrypted},
            {"type",f.data.type},{"compressed",f.data.compressed},{"version",f.data.version},{"software",f.data.softwareType},
            {"start",bank.memoryIndex(static_cast<std::int32_t>(result.size()))}});
    }
    return result;
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    IcuData icu(data); const auto defaults = ContentSet::load({base}, &icu);
    OnboardingProfile profile{{"Agent","all-theft-private-marker"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(defaults)};
    auto original = createSession(defaults,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addCompanyWorld(original); original.generation=1;
    auto company=original.companyWorld->companies.front(); company.name="Victim Company";company.mailbox="internal@Victim Company.net";company.publicHost="10.20.30.42";
    original.companyWorld->companies.push_back(company);
    auto computer=original.companyWorld->computers.back();computer.address=target;computer.name="Victim Internal";computer.company=company.name;
    original.companyWorld->computers.push_back(computer);
    auto publicComputer=original.companyWorld->computers.front();publicComputer.address=company.publicHost;
    publicComputer.name="Victim Public";publicComputer.company=company.name;original.companyWorld->computers.push_back(publicComputer);
    auto host=*original.findHost(Test::companyInternal);host.address=target;
    host.name.arguments["company"]=host.owner.arguments["company"]=company.name;original.hosts.push_back(host);
    auto publicHost=*original.findHost(Test::companyPublic);publicHost.address=company.publicHost;original.hosts.push_back(publicHost);
    original.missionBoard.emplace(); original.missionBoard->nextMissionId=2;
    Json cases;std::ifstream(root/"cases.json")>>cases;Json results=Json::array();
    for(const auto &test:cases) {
        const bool deletion=test.value("deletion",false);
        auto state=original;state.randomSeed=test.value("seed",1u);
        writableComputer(state,target).security.type=test.value("kind",2);
        if(test.value("sparse",false)) {
            std::vector<std::int32_t> memory(16,-1);memory[8]=memory[9]=1;
            writableHost(state,target).files=FileBank::restore({{},FileInstance{2,{"background",1,2}}},memory,false,3);
        }
        if(test.value("connected",false)) {state.connected=true;state.route.push_back(target);}
        if(test.value("reuse",false)||test.value("reuse_bank",false)) {
            if(test.value("reuse",false))writableComputer(state,Test::companyPublic).name="Fixture Company File Server";
            writableHost(state,Test::companyPublic).files.emplace(30);
            require(writableHost(state,Test::companyPublic).files->insert({"retained",1,2}).has_value(),"Cannot stage reused delivery file");
        }
        if(test.value("existing",false)) {
            for (const auto date : {state.date, state.date - 10 * 86400}) {
                auto mission=state.missions.front();mission.id=static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
                state.missionBoard->offers.push_back({mission,date,mission.description,0,0});
            }
        }
        if(test.value("full",false))state.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
        try { state.validate(defaults); }
        catch (const std::exception &error) { throw std::runtime_error("ALL fixture case " + std::to_string(results.size()) + ": " + error.what()); }
        const auto before=state;
        std::optional<ContentSet> replacement;const ContentSet *content=&defaults;
        auto cancelled=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        unsigned maps=0,reads=0;CompanyWorldSource source;
        if(!test.value("missing_mask",false))source.mask=[&] {++maps;return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};};
        source.read=[&](std::string_view key) {
            ++reads;require(key=="data/wordlist.txt","Unexpected password resource");
            if(test.value("throw_source",false))throw std::runtime_error("all-theft-private-marker");
            if(test.value("cancel_source",false))cancelled->store(true);
            std::string words=test.value("empty_words",false)?" \n\t":"alpha beta gamma\n";
            if(test.value("long_words",false)){words.clear();for(unsigned i=0;i<1250;++i)words+="alpha bravo charlie\n";}
            return std::vector<std::uint8_t>(words.begin(),words.end());
        };
        Json result;std::optional<SessionState> candidate;bool failed=false;int reason=-1;
        try {
            if(test.contains("provider")) {replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()},&icu));content=&*replacement;}
            candidate=prepareAllFileGeneration(*content,state,{"Fixture Company",target,test.value("initial",false),deletion?AllFileGenerationKind::Deletion:AllFileGenerationKind::Theft},source,cancelled);
        }catch(const ScriptError &error){failed=true;reason=int(error.reason);require(std::string_view(error.what()).find("all-theft-private-marker")==std::string_view::npos,"Private script error leaked");}
        catch(const std::exception &error){failed=true;require(std::string_view(error.what()).find("all-theft-private-marker")==std::string_view::npos,"Private source error leaked");}
        if(failed)result={{"error",true},{"reason",reason}};
        else {
            const auto &after=*candidate;
            const auto found=std::ranges::find(after.missionBoard->offers,state.missionBoard->nextMissionId,
                [](const auto &value){return std::uint64_t(value.mission.id);});
            require(found!=after.missionBoard->offers.end(),"Generated offer has no allocated identity");
            const auto &offer=*found;const auto &mission=offer.mission;
            auto retained=after;retained.randomSeed=state.randomSeed;retained.missionBoard=state.missionBoard;
            writableHost(retained,target).files=state.findHost(target)->files;
            const auto &bank=*after.findHost(target)->files;
            result={{"seed",std::get<std::uint32_t>(after.randomSeed.value())},{"maps",maps},{"reads",reads},{"date",offer.date},{"world_date",state.date},
                {"position",found-after.missionBoard->offers.begin()},
                {"payment",mission.payment},{"difficulty",mission.difficulty},{"minimum",offer.minimumRating},{"accept",offer.acceptRating},
                {"files",files(bank)},{"capacity",bank.memory().size()},
                {"maximum",mission.contactTerms->maximumPayment},{"links",mission.links},
                {"description",formatSessionText(*content,"en",mission.description)},
                {"public",formatSessionText(*content,"en",offer.publicDetails)},
                {"details",formatSessionText(*content,"en",mission.details)},
                {"reason",formatSessionText(*content,"en",*mission.contactTerms->moneyReason)},
                {"target",formatSessionText(*content,"en",*mission.contactTerms->targetInformation)}};
            require(mission.data=="ALL"&&mission.contact=="internal@Fixture Company.net"&&mission.target==target,
                "ALL offer lost common protocol fields");
            if (deletion) {
                require(mission.type==2&&mission.allDeletionCategory&&!mission.allFileTheft&&mission.codes.empty()&&
                    mission.links==std::vector<std::string>{target},"ALL deletion lost scoped protocol fields");
                result["category"]=*mission.allDeletionCategory;
            } else {
                require(mission.type==1&&mission.allFileTheft&&!mission.allDeletionCategory,"ALL theft objective is missing");
                const auto &objective=*mission.allFileTheft;
                if(!state.findComputer(objective.delivery)) {
                    const auto &delivery=*after.findHost(objective.delivery);
                    require(!delivery.listed&&delivery.display==1&&!delivery.targetable.value(),
                        "ALL delivery birth lost its native independent visibility flags");
                    retained.hosts.pop_back();retained.companyWorld->computers.pop_back();
                } else {
                    writableComputer(retained,objective.delivery)=*state.findComputer(objective.delivery);
                    writableHost(retained,objective.delivery)=*state.findHost(objective.delivery);
                }
                const auto account=after.findComputer(objective.delivery)->accounts().back();
                result.update({{"category",objective.category},{"count",objective.fileCount},{"total",objective.totalSize},
                    {"delivery",objective.delivery},{"username",account.name},{"password",account.password},{"security",account.security},
                    {"delivery_capacity",after.findHost(objective.delivery)->files->memory().size()},{"code",mission.codes.front().value}});
                require(mission.codes.front().address==objective.delivery,"ALL theft lost delivery code address");
                FileBank delivered(objective.totalSize);
                const auto firstId=state.findHost(target)->files->nextId();
                for(const auto &file:bank.entries())if(file&&file->id>=firstId) {
                    auto value=file->data;value.encrypted=0;require(delivered.insert(value).has_value(),"Cannot stage ALL delivery");
                }
                const auto completion=evaluateAllFileTheft(*content,{objective.fileCount,objective.totalSize,mission.payment,objective.category,
                    std::string("Victim Company"),delivered});
                require(completion.outcome==AllFileTheftOutcome::Completed&&!completion.payment,"ALL theft completion query failed");
            }
            require(retained.sameWorld(state),"ALL generator changed unrelated world facts");
            const auto bytes=encodeSessionRecord(after,*content);
            require(decodeSessionRecord(bytes,state.profile,*content).sameWorld(after),"ALL candidate changed on restore");
        }
        require(state.sameWorld(before),"ALL generation changed its borrowed state");results.push_back(std::move(result));
    }
    std::cout<<results.dump()<<'\n';
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {if(argc!=4&&argc!=5)return 2;if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3]);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
