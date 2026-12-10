// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_deleter.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
std::string scenario = "native vectors";
void require(bool value, std::string_view why) { if (!value) throw std::runtime_error(std::string(why)); }
template<class F> void rejects(F action, std::source_location at = std::source_location::current()) {
    try { action(); } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("log-deleter-private-marker")==std::string_view::npos,"Provider error leaked private text"); return;
    }
    throw std::runtime_error("Expected rejection at line "+std::to_string(at.line()));
}
std::optional<AccessLog> log(const Json &value) {
    if (value.is_null()) return {};
    AccessLog result{value.at("date").get<std::uint32_t>(),value.at("source").get<std::string>(),value.at("owner").get<std::string>(),
        value.at("type").get<std::int32_t>(),value.at("suspicious").get<std::int32_t>(),{}};
    for (unsigned i=0;i<3;++i) if (!value.at("data").at(i).is_null()) result.data[i]=value.at("data").at(i).get<std::string>();
    return result;
}
AccessLogBank bank(const Json &value) {
    std::vector<AccessLogPair> entries;
    for (const auto &pair:value) entries.push_back({log(pair.at(0)),log(pair.at(1))});
    return AccessLogBank::restore(std::move(entries));
}
LogDeletionWork work(const Json &value) {
    return {LogDeletionPhase(value.at(0).get<int>()),value.at(1).get<std::int32_t>(),value.at(2).get<std::int32_t>(),
        value.at(3).get<std::int32_t>(),value.at(4).get<std::int32_t>(),value.at(5).get<std::int32_t>()};
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data); const auto content=ContentSet::load({base},&icu);
    Json vectors; std::ifstream(root/"vectors.json")>>vectors;
    std::size_t count=0;
    for (const auto &v:vectors) {
        LogDeleterRule rule(content);
        const auto before=bank(v.at("bank")); const auto state=work(v.at("work"));
        const auto locations=v.at("locations").get<std::vector<std::string>>();
        const auto version=v.at("version").get<float>(); const auto units=v.at("value").get<std::int32_t>();
        auto result=LogDeletionResult{before,state,0,LogDeletionOutcome::Unchanged,{}};
        if (v.at("operation")=="target") {
            const auto admitted=rule.target(before,state,version,units); result.work=admitted.work; result.outcome=admitted.outcome;
        } else result=rule.advance(before,state,version,units,v.at("connected").get<bool>(),v.at("seed").get<std::uint32_t>(),locations);
        const auto &expected=v.at("expected");
        require(result.bank==bank(expected.at("bank")) && result.work==work(expected.at("work")) &&
            result.randomSeed==expected.at("seed").get<std::uint32_t>() && int(result.outcome)==expected.at("outcome"),
            "Native deletion oracle differs at vector "+std::to_string(count));
        std::vector<LogDeletionEdit> edits;
        for (const auto &edit:expected.at("edits")) edits.push_back({LogDeletionEdit::Kind(edit.at(0).get<int>()),
            edit.at(1).get<std::int32_t>(),edit.at(2).get<std::int32_t>()});
        require(result.edits==edits,"Deletion edit order differs at vector "+std::to_string(count));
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
    std::cout<<count<<" independent deletion vectors, selected replacements, atomic failure and cancellation passed\n";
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
