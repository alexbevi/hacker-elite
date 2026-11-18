// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/all_file_theft.h"
#include "debug/log.h"
#include "resources/detail.h"
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::optional<ScriptFailure> reason = {},
        std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const ScriptError &error) {
        require(!reason || error.reason == *reason, "Wrong script failure classification");
        require(std::string_view(error.what()).find("theft-private-marker") == std::string_view::npos,
                "Provider diagnostic leaked private payload");
        return;
    } catch (const std::exception &error) {
        require(!reason, "Typed script failure lost");
        require(std::string_view(error.what()).find("theft-private-marker") == std::string_view::npos,
                "Provider diagnostic leaked private payload");
        return;
    }
    throw std::runtime_error("Expected ALL theft rejection at line " + std::to_string(at.line()));
}
AllFileTheftInput input(const Json &v) {
    AllFileTheftInput result{v.at("count").get<std::int32_t>(),v.at("total").get<std::int32_t>(),
        v.at("payment").get<std::int32_t>(),v.at("category").get<std::string>(),{}, {}};
    if (!v.at("company").is_null()) result.sourceCompany=v.at("company").get<std::string>();
    if (!v.at("files").is_null()) {
        std::vector<std::optional<FileInstance>> files;
        std::vector<std::int32_t> memory;
        FileId next=1;
        for (const auto &row:v.at("files")) {
            if (row.is_null()) { files.emplace_back(); continue; }
            FileData data{row.at("title").get<std::string>(),row.value("type",1),row.at("size").get<std::int32_t>(),row.value("encrypted",0),
                row.value("compressed",0),row.value("version",1.f),row.value("software_type",0)};
            memory.insert(memory.end(),data.size,std::int32_t(files.size()));
            files.emplace_back(FileInstance{next++,std::move(data)});
        }
        result.delivered=FileBank::restore(std::move(files),std::move(memory),false,next);
    }
    return result;
}
void run(const std::filesystem::path &data,const std::filesystem::path &base,const std::filesystem::path &root) {
    IcuData icu(data);
    const auto content=ContentSet::load({base},&icu);
    const auto vectors=Json::parse(Detail::readFile(root/"vectors.json",4*1024*1024));
    for (const auto &v:vectors) {
        const auto captured=input(v), before=captured;
        const auto result=evaluateAllFileTheft(content,captured);
        Json actual{{"outcome",allFileTheftOutcomeName(result.outcome)},
            {"payment",result.payment ? Json(*result.payment) : Json(nullptr)}};
        if(actual!=v.at("expected"))throw std::runtime_error("ALL theft differs: "+v.dump()+" actual "+actual.dump());
        require(result==evaluateAllFileTheft(content,captured),"Query retained VM state");
        require(captured.delivered==before.delivered&&captured.sourceCompany==before.sourceCompany&&
            captured.fileCount==before.fileCount&&captured.totalSize==before.totalSize&&captured.payment==before.payment&&
            captured.category==before.category,"Read-only query changed caller evidence");
    }
    const auto selected=[&](std::string_view name){return ContentSet::load({base,root/name},&icu);};
    AllFileTheftInput unavailable{1,10,1000,"SOFTWARE",{}, {}};
    require(evaluateAllFileTheft(selected("custom"),unavailable)==AllFileTheftResult{AllFileTheftOutcome::Completed,{}},
        "Default eligibility overrode selected policy");
    require(evaluateAllFileTheft(selected("partial"),unavailable)==AllFileTheftResult{AllFileTheftOutcome::Partial,-17},
        "Default payment floor overrode selected policy");
    const auto fresh=selected("fresh");
    require(evaluateAllFileTheft(fresh,unavailable)==evaluateAllFileTheft(fresh,unavailable),"VM was not fresh");
    const auto valid=input(Json{{"count",2},{"total",10},{"payment",1000},{"category","SOFTWARE"},
        {"company","Acme"},{"files",Json::array({nullptr,Json{{"title","Acme-softw 0.dat"},{"size",5}}})}});
    for(const auto name:{"feature","signature","schema","extra-export","unknown","missing-payment",
            "extra-payment","duplicate","overflow","nil","type","late-error","missing-host","hole","outside",
            "negative-index","unknown-source","unknown-delivery","module-host","module-math","budget","heap","calls"}) {
        const auto reason=std::string_view(name)=="budget" ? std::optional{ScriptFailure::Instructions} :
            std::string_view(name)=="heap" ? std::optional{ScriptFailure::Heap} :
            std::string_view(name)=="calls" ? std::optional{ScriptFailure::HostCalls} : std::nullopt;
        rejects([&]{
            const auto provider=selected(name);
            evaluateAllFileTheft(provider,(std::string_view(name).starts_with("unknown-") ? unavailable : valid));
        },reason);
        require(valid.delivered->at(1)->data.size==5,"Failure changed delivery evidence");
    }
    rejects([&]{(void)selected("no-behaviors");});
    auto token=std::make_shared<std::atomic_bool>(true);
    rejects([&]{evaluateAllFileTheft(content,valid,token);},ScriptFailure::Cancelled);
    auto invalid=valid;
    invalid.category=std::string("bad\0category",12);
    rejects([&]{evaluateAllFileTheft(content,invalid);});
    invalid=valid;invalid.sourceCompany=std::string(64,'x');
    rejects([&]{evaluateAllFileTheft(content,invalid);});
    invalid=valid;invalid.sourceCompany="\xff";
    rejects([&]{evaluateAllFileTheft(content,invalid);});
    require(evaluateAllFileTheft(content,valid)==AllFileTheftResult{AllFileTheftOutcome::Partial,500},
        "Failed selection contaminated the default provider");
    std::cout<<vectors.size()<<" ALL theft vectors, scoped failures and selected replacement checks passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {
        if(argc!=4&&argc!=5)return 2;
        if(argc==5)Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
        run(argv[1],argv[2],argv[3]);return 0;
    }catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
