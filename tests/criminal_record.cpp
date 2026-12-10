// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/criminal_record.h"
#include "game/session_random.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>
#include <utility>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
void require(bool value, std::string_view why) { if (!value) throw std::runtime_error(std::string(why)); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("criminal-private-marker")==std::string_view::npos,
                "Criminal provider leaked its private error");return;
    }
    throw std::runtime_error("Expected rejection at line "+std::to_string(at.line()));
}
void run(const std::filesystem::path &data,const std::filesystem::path &base,const std::filesystem::path &root) {
    const IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    CriminalRecordRule rule(content);Json vectors;std::ifstream(root/"vectors.json")>>vectors;
    for(const auto &v:vectors) {
        const auto candidate=rule.generate("Zoë O'Connor",v.at("age").get<std::int32_t>(),
            v.at("rating").get<std::int32_t>(),v.at("seed").get<std::uint32_t>());
        require(candidate.fields==v.at("fields").get<RecordFields>() && candidate.randomSeed==v.at("after").get<std::uint32_t>(),
                "Criminal fields/conditional draws differ at seed "+v.at("seed").dump());
    }
    require(rule.registered("Registered Agent",12345)==CriminalRecordCandidate{
                {{"Name","Registered Agent"},{"Convictions","None"}},12345},
            "Registered criminal fields changed or consumed RNG");
    rejects([&]{rule.generate("Agent",-1,0,1);});rejects([&]{rule.generate("Agent",151,0,1);});
    rejects([&]{rule.generate("Agent",21,-1,1);});rejects([&]{rule.generate("Agent",21,0,0);});
    require(rule.checkActive(),"Bad caller input retired a healthy criminal rule");
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    {
        const auto c=selected("custom");CriminalRecordRule custom(c);SessionRandom random(17);random.draw(7,7);
        const RecordFields fields{{"Name","Agent"},{"Convictions","Lua 21/2147483647"},{"Extra","Résumé\r\n"}};
        require(custom.generate("Agent",21,INT32_MAX,17)==CriminalRecordCandidate{fields,random.state()},
                "Custom criminal name/age/rating/fields/RNG were not authoritative");
        auto player=fields;player["Convictions"]="Lua 99/7";
        require(custom.registered("Agent",17)==CriminalRecordCandidate{player,random.state()},
                "Registered criminal fields bypassed selected Lua");
    }
    {
        const auto c=selected("lists");CriminalRecordRule lists(c);unsigned changed=0;
        for(const auto &v:vectors) {
            auto fields=v.at("fields").get<RecordFields>();auto &text=fields.at("Convictions");
            for(const auto &[before,after]:{std::pair{"Murder\n","Lua civil é\n"},std::pair{"High tech fraud\n","Lua agent é\n"}})
                for(std::size_t pos=0;(pos=text.find(before,pos))!=text.npos;pos+=std::string_view(after).size()) {
                    text.replace(pos,std::string_view(before).size(),after);++changed;
                }
            require(lists.generate("Zoë O'Connor",v.at("age").get<std::int32_t>(),
                        v.at("rating").get<std::int32_t>(),v.at("seed").get<std::uint32_t>())==
                        CriminalRecordCandidate{fields,v.at("after").get<std::uint32_t>()},
                    "Custom conviction lists changed draws or fell back");
        }
        require(changed>1,"Custom raw lists were not exercised");
    }
    {
        const auto c=selected("minimal");CriminalRecordRule minimal(c);
        require(minimal.generate("Agent",0,0,17)==CriminalRecordCandidate{{{"Name","Agent"}},17},
                "C++ required the default conviction vocabulary");
    }
    {
        const auto c=selected("fresh");CriminalRecordRule fresh(c);
        for(unsigned i=0;i<2;++i)require(fresh.generate("Agent",21,1,17).fields.at("Count")=="1" &&
                fresh.registered("Agent",17).fields.at("Count")=="1","Criminal exports retained VM locals");
    }
    for(const auto name:{"feature","schema","signature","registered-signature","extra-export","no-gameplay"})
        rejects([&]{const auto c=selected(name);CriminalRecordRule invalid(c);});
    for(const auto name:{"module-host","module-random","late-error"}) {
        const auto c=selected(name);CriminalRecordRule invalid(c);
        rejects([&]{invalid.generate("Agent",21,1,12345);});
        require(!invalid.checkActive(),"Failed criminal owner remained active");
        rejects([&]{invalid.registered("Agent",12345);});
    }
    Json budget;std::ifstream(root/"budget.json")>>budget;CriminalRecordRule bounded(content);
    rejects([&]{bounded.generate("Agent",21,INT32_MAX,budget.get<std::uint32_t>());});
    require(!bounded.checkActive(),"Unbounded default work did not retire its failed owner");
    auto token=std::make_shared<std::atomic_bool>(false);CriminalRecordRule cancelled(content,token);
    require(cancelled.registered("Agent",17).randomSeed==17,"Cancellable criminal query failed");
    token->store(true);rejects([&]{cancelled.generate("Agent",21,1,17);});token->store(false);
    require(!cancelled.checkActive(),"Cleared cancellation revived criminal owner");
    std::cout<<vectors.size()<<" independent criminal field/RNG vectors, selected raw lists and guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {if(argc!=4)return 2;run(std::filesystem::path(argv[1]),std::filesystem::path(argv[2]),std::filesystem::path(argv[3]));return 0;}
    catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
