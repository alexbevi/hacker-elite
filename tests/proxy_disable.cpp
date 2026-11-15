// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/proxy_disable.h"
#include <atomic>
#include <cmath>
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace HackerElite;
using Stage = ProxyDisableStage;
using Outcome = ProxyDisableOutcome;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &why) {
        require(std::string_view(why.what()).find("proxy-private-marker") == std::string_view::npos,
                "Provider diagnostic leaked private text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
ProxyDisableProgress native(const ProxyDisableWork &work, std::span<const SecuritySystemState> systems) {
    ProxyDisableProgress result{work.completed + 1, Outcome::Progress, false, {}};
    if (result.completed < work.required) return result;
    if (work.stage == Stage::Analyze) {
        result.outcome = Outcome::Ready;
        for (const auto &system : systems)
            if (system.type == 4 && system.enabled && !system.bypassed) result.trace = true;
    } else {
        result.outcome = Outcome::Succeeded;
        for (std::size_t i = 0; i < systems.size(); ++i) {
            const auto &s = systems[i];
            if (s.type != 1 || !s.enabled || s.bypassed) continue;
            if (static_cast<double>(s.level) <= work.version) result.disabled.push_back(i);
            else result.outcome = Outcome::Failed;
        }
    }
    return result;
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data); const auto content = ContentSet::load({base}, &icu);
    ProxyDisableRule rule(content);
    for (int count = 0; count <= 64; ++count)
        require(rule.required(Stage::Analyze, count) == count * 50 &&
                    rule.required(Stage::Disable, count) == count * 100, "Native all-system budgets differ");
    std::vector<std::vector<SecuritySystemState>> cases{
        {}, {{1,1}}, {{4,1}}, {{1,1},{1,3},{4,1}},
        {{1,1,false,false},{1,3,true,true},{4,1,false,false},{4,1,true,true}},
        {{1,3},{1,1},{0,0},{1,2},{4,2},{1,INT32_MAX}},
    };
    cases.emplace_back();
    for (int i = 0; i < 64; ++i) cases.back().push_back({i % 5, i % 7, i % 3 != 0, i % 4 == 0});
    unsigned vectors = 0;
    for (const auto &systems : cases)
        for (const auto stage : {Stage::Analyze, Stage::Disable})
            for (const auto required : {0, 100, 6400}) {
                const std::vector<int> completedValues = required ? std::vector{0,required-1,required} : std::vector{0};
                for (const auto completed : completedValues)
                    for (const auto units : {0, 1, INT32_MAX})
                        for (const auto version : {.5f, 1.f, std::nextafter(2.f, 0.f), 2.f,
                                                   std::nextafter(2.f, 3.f), 1000.f}) {
                            const ProxyDisableWork work{stage, required, completed, units, version};
                            require(rule.advance(work, systems) == native(work, systems),
                                    "Native one-unit crossing, trace request or partial disable differs");
                            ++vectors;
                        }
            }
    const std::vector<SecuritySystemState> systems{{1,3},{1,1},{4,1}};
    const auto original = systems;
    require(rule.advance({Stage::Disable,1,0,999,1}, systems) ==
                ProxyDisableProgress{1,Outcome::Failed,false,{1}} && systems == original,
            "Higher-level failure undid lower-level disable or changed captured systems");
    rejects([&] { rule.required(Stage::Analyze,-1); }); rejects([&] { rule.required(Stage::Analyze,65); });
    rejects([&] { rule.required(static_cast<Stage>(99),1); });
    rejects([&] { rule.advance({Stage::Disable,-1,0,1,1},systems); });
    rejects([&] { rule.advance({Stage::Disable,1,-1,1,1},systems); });
    rejects([&] { rule.advance({Stage::Disable,1,0,-1,1},systems); });
    for (const auto version : {0.f,-1.f,1001.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
        rejects([&] { rule.advance({Stage::Disable,1,0,1,version},systems); });
    auto invalid=systems;invalid[0].level=-1;
    rejects([&] { rule.advance({Stage::Disable,1,0,1,1},invalid); });
    invalid=systems;invalid[0].type=-1;
    rejects([&] { rule.advance({Stage::Disable,1,0,1,1},invalid); });
    invalid.resize(65);
    rejects([&] { rule.advance({Stage::Disable,1,0,1,1},invalid); });
    require(rule.checkActive(),"Caller validation retired a healthy rule");
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    {
        const auto content=selected("custom");ProxyDisableRule custom(content);
        const std::vector<SecuritySystemState> other{{4,99}};
        require(custom.required(Stage::Analyze,3)==9 && custom.required(Stage::Disable,3)==9 &&
            custom.advance({Stage::Disable,99,2,3,.5f},other)==ProxyDisableProgress{8,Outcome::Failed,true,{0}} &&
            custom.advance({Stage::Analyze,99,2,3,.5f},other)==ProxyDisableProgress{8,Outcome::Ready,true,{0}},
            "C++ imposed native cost, work, system-type, version, trace or disable-phase policy");
    }
    for (const auto name:{"hold","early","fresh"}) {
        const auto content=selected(name);ProxyDisableRule custom(content);
        if (name==std::string_view("hold")) require(custom.required(Stage::Disable,1)==0 &&
            custom.advance({Stage::Disable,0,0,0,1},systems)==ProxyDisableProgress{9,Outcome::Progress,false,{}},
            "C++ inferred completion above required work");
        if (name==std::string_view("early")) require(
            custom.advance({Stage::Disable,99,0,0,.5f},systems)==ProxyDisableProgress{0,Outcome::Succeeded,false,{}},
            "C++ imposed a work/version completion threshold");
        if (name==std::string_view("fresh")) require(custom.required(Stage::Analyze,1)==1 &&
            custom.required(Stage::Analyze,1)==1 &&
            custom.advance({Stage::Disable,1,0,1,1},systems)==ProxyDisableProgress{1,Outcome::Progress,false,{}} &&
            custom.advance({Stage::Disable,1,0,1,1},systems)==ProxyDisableProgress{1,Outcome::Progress,false,{}},
            "Fresh Proxy exports retained VM locals");
    }
    for (const auto name:{"feature","schema","signature","extra-export","no-gameplay"}) rejects([&] {
        const auto content=selected(name);ProxyDisableRule broken(content);
    });
    for (const auto name:{"required-negative","required-overflow","required-type","required-host","module-host"}) {
        const auto content=selected(name);ProxyDisableRule broken(content);
        rejects([&]{broken.required(Stage::Analyze,1);});
        require(!broken.checkActive(),"Failed requirement provider stayed active");
        rejects([&]{broken.advance({Stage::Disable,1,0,1,1},systems);});
    }
    for (const auto name:{"missing","duplicate","negative","overflow","unknown","wrong-stage","trace-type","result",
                         "bad-index","negative-index","duplicate-disable","after-publish","query-after-publish",
                         "late-error","random","bank","ux","budget","heap","module-host"}) {
        const auto content=selected(name);ProxyDisableRule broken(content);
        rejects([&]{broken.advance({Stage::Disable,1,0,1,1},systems);});
        require(!broken.checkActive(),"Failed progress provider stayed active");
        rejects([&]{broken.required(Stage::Analyze,1);});
    }
    auto token=std::make_shared<std::atomic_bool>(false);ProxyDisableRule cancelled(content,token);
    require(cancelled.required(Stage::Analyze,1)==50,"Cancellable requirement query failed");
    token->store(true);rejects([&]{cancelled.advance({Stage::Disable,1,0,1,1},systems);});
    token->store(false);rejects([&]{cancelled.required(Stage::Analyze,1);});
    std::cout<<vectors<<" independent native Proxy work/system vectors, custom outcomes and scoped guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {if(argc!=4)return 2;run(argv[1],argv[2],argv[3]);return 0;}
    catch(const std::exception &why){std::cerr<<why.what()<<'\n';return 1;}
}
