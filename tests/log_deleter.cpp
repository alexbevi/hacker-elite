// SPDX-License-Identifier: GPL-3.0-or-later
#include "log_deleter_fixture.h"
#include <fstream>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
using namespace LogDeleterFixture;
std::string scenario = "native vectors";
void require(bool value, std::string_view why) { if (!value) throw std::runtime_error(std::string(why)); }
template<class F> void rejects(F action, std::source_location at = std::source_location::current()) {
    try { action(); } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("log-deleter-private-marker")==std::string_view::npos,"Provider error leaked private text"); return;
    }
    throw std::runtime_error("Expected rejection at line "+std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data); const auto content=ContentSet::load({base},&icu);
    Json vectors; std::ifstream(root/"vectors.json")>>vectors;
    std::size_t count=0;
    for (const auto &v:vectors) {
        const auto before = bank(v.at("bank"));
        const auto result = evaluate(content, before, v);
        const auto &expected = v.at("expected");
        require(result.bank == bank(expected.at("bank")) && result.randomSeed == expected.at("seed").get<std::uint32_t>(),
                "Bank or RNG differs at adapter vector " + std::to_string(count));
        if (before.entries().size() == AccessLogBank::maxSlots) {
            require(gameplayResult(result) == Json::array({expected.at("work"), expected.at("outcome"), expected.at("edits")}).dump(),
                    "Unexpected work or edits at the adapter slot limit");
        }
        require(before==bank(v.at("bank")),"Rule changed its input bank"); ++count;
    }
    const auto before=bank(vectors.at(0).at("bank"));
    scenario="declaration rejection";
    for (const auto name:{"feature","schema","signature","extra-export"}) rejects([&] {
        const auto selected=ContentSet::load({base,root/name},&icu); LogDeleterRule rule(selected);
    });
    for (const auto name:{"module-host","missing","duplicate","invalid-phase","invalid-slot","invalid-outcome","late-error",
                         "clear-outside","shift-occupied","grow","set-original","target-edit","budget","heap","wrong-result"}) {
        scenario=name;
        const auto selected=ContentSet::load({base,root/name},&icu); LogDeleterRule rule(selected);
        if (std::string_view(name)=="target-edit") rejects([&] { rule.target(before,{},1,0); });
        else rejects([&] { rule.advance(before,{LogDeletionPhase::Removing,0,0,60,59,0},1,1,true,123,{}); });
        require(!rule.checkActive(),"Failed deletion rule remained active");
        rejects([&] { rule.target(before,{},1,0); });
        require(before==bank(vectors.at(0).at("bank")),"Failed provider modified original evidence");
    }
    {
        scenario="custom";
        const auto selected=ContentSet::load({base,root/"custom"},&icu); LogDeleterRule rule(selected);
        const auto target=rule.target(before,{},1,0);
        require(target.work.required==2 && target.outcome==LogDeletionOutcome::Admitted,"Custom work admission fell back to 60");
        const auto result=rule.advance(before,{LogDeletionPhase::Removing,0,0,2,1,0},1,1,true,123,{});
        require(result.bank.entries()[0].visible->source=="Replacement" && result.bank.entries()[0].original==before.entries()[0].original,
            "Custom deletion did not replace only its visible entry");
    }
    {
        scenario="suppress";
        const auto selected=ContentSet::load({base,root/"suppress"},&icu); LogDeleterRule rule(selected);
        const auto result=rule.advance(before,{LogDeletionPhase::Removing,0,0,1,1,0},1,INT32_MAX,true,123,{});
        require(result.bank==before && result.edits.empty() && result.work.completed==1,"C++ inferred a default deletion outcome");
    }
    {
        scenario="fresh";
        const auto selected=ContentSet::load({base,root/"fresh"},&icu); LogDeleterRule rule(selected);
        require(rule.target(before,{},1,0).work.required==1 && rule.target(before,{},1,0).work.required==1,
                "Deletion calls retained VM locals");
    }
    LogDeleterRule rule(content);
    scenario="caller validation";
    rejects([&] { rule.advance(before,{},1,-1,true,1,{}); });
    rejects([&] { rule.target(before,{LogDeletionPhase::Target,4096},1,0); });
    require(rule.checkActive(),"Caller validation poisoned deletion rule");
    auto cancelled=std::make_shared<std::atomic_bool>(false); LogDeleterRule stopping(content,cancelled);
    cancelled->store(true); rejects([&] { stopping.target(before,{},1,0); }); require(!stopping.checkActive(),"Cancelled rule remained active");
    std::cout<<count<<" bank and RNG adapter vectors, selected replacements, atomic failure and cancellation passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc!=4) return 2;
        run(std::filesystem::path(argv[1]),std::filesystem::path(argv[2]),std::filesystem::path(argv[3])); return 0;
    } catch (const std::exception &why) { std::cerr<<scenario<<": "<<why.what()<<'\n'; return 1; }
}
