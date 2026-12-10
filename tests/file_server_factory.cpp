// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "company_world_fixture.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json=nlohmann::json;
void require(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void run(const std::filesystem::path &data,const std::filesystem::path &base,const std::filesystem::path &root) {
    IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    OnboardingProfile profile{{"Agent","file-server-private-marker"},{3,true},
        OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    auto original=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addCompanyWorld(original);original.generation=1;
    Json cases;std::ifstream(root/"cases.json")>>cases;Json results=Json::array();
    for(const auto &test:cases) {
        auto state=original;state.randomSeed=test.value("seed",1u);
        if(test.contains("company")) {
            const auto name=test.at("company").get<std::string>();state.companyWorld->companies.front().name=name;
            for(auto &computer:state.companyWorld->computers)computer.company=name;
        }
        const auto company=state.companyWorld->companies.front().name;
        if(test.contains("reuse")) {
            const auto index=test.at("reuse").get<unsigned>();
            state.companyWorld->computers.at(index).name=company+test.value("suffix",std::string(" File Server"));
            if(test.contains("reuse_display")) {
                const auto address=state.companyWorld->computers.at(index).address;
                std::ranges::find(state.hosts,address,&SessionHost::address)->display=test.at("reuse_display").get<unsigned>();
            }
        }
        for(const auto &point:test.value("occupied",Json::array())) {
            auto host=*state.findHost(Test::companyPublic);
            host.address="900.900.900."+std::to_string(state.hosts.size());host.location={point[0].get<int>(),point[1].get<int>()};
            state.hosts.push_back(std::move(host));
        }
        if(test.value("full",false))while(state.hosts.size()<maxWorldHosts) {
            auto host=*state.findHost(Test::companyPublic);host.address="900.900.900."+std::to_string(state.hosts.size());
            state.hosts.push_back(std::move(host));
        }
        if(test.value("unknown",false))state.companyWorld.reset();
        state.validate(content);const auto before=state;
        std::optional<ContentSet> replacement;
        const ContentSet *selected=&content;
        unsigned reads=0;auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        CompanyWorldSource source;
        if(!test.value("missing_mask",false))source.mask=[&] {
            ++reads;
            if(test.value("throw_mask",false))throw std::runtime_error("file-server-private-marker");
            if(test.value("cancel_mask",false))cancellation->store(true);
            Image mask{594,315,std::vector<std::uint8_t>(594*315*4,255)};
            for(int y=0;y<315;++y)for(int x=0;x<594;++x)
                if(test.value("water",false)||(test.value("alternating",false)&&(x%2!=0||y%3!=0)))
                    mask.rgba[(y*594+x)*4]=0;
            if(test.value("bad_mask",false))mask.width=593;
            return mask;
        };
        Json result;bool rejected=false;int failure=-1;
        std::optional<ComputerCreation> pending;
        try {
            if(test.contains("provider")) {
                replacement.emplace(ContentSet::load({base,root/test.at("provider").get<std::string>()},&icu));
                selected=&*replacement;
            }
            pending=prepareFileServer(*selected,state,test.value("unknown_company",false)?"Absent Company":company,source,cancellation);
        }
        catch(const ScriptError &error){rejected=true;failure=int(error.reason);require(std::string_view(error.what()).find("file-server-private-marker")==std::string_view::npos,"Factory disclosed private failure");}
        catch(const std::exception &error){rejected=true;require(std::string_view(error.what()).find("file-server-private-marker")==std::string_view::npos,"Factory disclosed private failure");}
        if(rejected)result={{"error",true},{"failure",failure},{"reads",reads}};
        else {
            const auto &after=pending->state;const auto &address=pending->address;
            auto retained=after;retained.randomSeed=state.randomSeed;
            const bool created=!state.findComputer(address);
            if(created) {
                require(retained.hosts.size()==state.hosts.size()+1&&retained.companyWorld->computers.size()==state.companyWorld->computers.size()+1&&
                    retained.hosts.back().address==address&&retained.companyWorld->computers.back().address==address,"Factory replaced or misplaced world owners");
                retained.hosts.pop_back();retained.companyWorld->computers.pop_back();
            }
            require(retained.sameWorld(state),"Factory changed existing facts or unrelated domains");
            const auto &host=*after.findHost(address);const auto &computer=*after.findComputer(address);
            result={{"created",created},{"address",address},{"seed",std::get<std::uint32_t>(after.randomSeed.value())},{"reads",reads},
                {"name",computer.name},{"caption",formatSessionText(*selected,"en",host.name)},
                {"owner",formatSessionText(*selected,"en",host.owner)},{"x",host.location.x},{"y",host.location.y},
                {"listed",host.listed},{"display",host.display},{"targetable",host.targetable.value()},
                {"type",computer.security.type},{"speed",computer.security.speed},{"action",computer.security.action},
                {"difficulty",computer.loginDifficulty},{"running",computer.running},{"open",computer.externallyOpen}};
            if(created) {
                if (!test.contains("provider")) require(computer.revelationVersion == 0.0f, "Default file server omitted clean Revelation state");
                require(host.files&&host.files->entries().empty()&&computer.logs&&computer.logs->entries().empty()&&
                    computer.records.entries().empty()&&computer.security.systems.empty(),"Factory invented files, accounts, logs or systems");
                result["capacity"]=host.files->memory().size();
            }
            const auto bytes=encodeSessionRecord(after,*selected);
            require(decodeSessionRecord(bytes,state.profile,*selected).sameWorld(after),"File server candidate changed on restore");
        }
        require(state.sameWorld(before),"Factory changed its borrowed input");
        result["occupied"]=Json::array();for(const auto &host:state.hosts)result["occupied"].push_back({host.location.x,host.location.y});
        results.push_back(std::move(result));
    }
    std::cout<<results.dump()<<'\n';
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3]);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
