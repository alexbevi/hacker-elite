// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/security_reset.h"
#include "game/session_random.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <source_location>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, std::string_view reason) {
    if (!value) throw std::runtime_error(std::string(reason));
}
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &why) {
        require(std::string_view(why.what()).find("reset-private-marker") == std::string_view::npos,
                "Provider diagnostic exposed private text");
        return;
    }
    throw std::runtime_error("Expected reset rejection at line " + std::to_string(at.line()));
}
std::vector<std::uint8_t> bytes(std::string_view value) { return {value.begin(),value.end()}; }
Json read(const fs::path &path) { Json result; std::ifstream(path) >> result; return result; }
std::vector<SecurityResetComputer> computers(const Json &values) {
    std::vector<SecurityResetComputer> result;
    for (const auto &v : values) {
        SecurityResetComputer c{v.at("address").get<std::string>(),v.at("name").get<std::string>(),
            v.at("role").get<std::string>(),v.at("type").get<std::int32_t>(),v.at("running").get<bool>(),v.at("writable").get<bool>(),{}, {}};
        for (const auto &s : v.at("systems"))
            c.systems.push_back({s[0].get<std::int32_t>(),s[1].get<std::int32_t>(),s[2].get<bool>(),s[3].get<bool>()});
        for (const auto &a : v.at("accounts")) c.accounts.push_back({a[0].get<RecordId>(),a[1].get<std::string>()});
        result.push_back(std::move(c));
    }
    return result;
}
Json encoded(const SecurityResetCandidate &candidate) {
    Json passwords=Json::array(), enabled=Json::array();
    for (const auto &p : candidate.passwords) passwords.push_back({p.computer,p.record,p.password});
    for (const auto &s : candidate.enabled) enabled.push_back({s.computer,s.system});
    return {{"passwords",passwords},{"enabled",enabled},{"lost",candidate.lostLogins},{"after",std::get<std::uint32_t>(candidate.randomSeed.value())}};
}
void breachRules(const ContentSet &content,SecurityResetComputer computer,const SecurityResetSource &source) {
    for(auto &system:computer.systems)system.enabled=true;
    const AccessLog player{100,"relay","PLAYER",2,1,{}};
    auto npc=player;npc.owner="NPC";
    auto ready=player;ready.suspicious=2;ready.data[0]="retained-private-evidence";
    auto original=ready;original.suspicious=9;
    auto consumed=player;consumed.suspicious=3;
    computer.logs=AccessLogBank::restore({{player,player},{npc,npc},{ready,original},{{},player},{consumed,consumed}});
    const auto before=*computer.logs;
    const std::array missions{SecurityResetMission{6,computer.address}};
    SecurityResetRule rule(content);unsigned calls=0;
    const auto result=rule.sweep(std::span(&computer,1),12345,source,missions,[&](const SecurityBreachRequest &request) {
        require(request.computer==0&&request.slot==2&&request.incident==ready&&request.randomSeed==12345&&
            request.prefix.passwords.empty()&&request.prefix.logs.empty(),"Breach admission ignored slot order or reset after-scan ordering");
        ++calls;SessionRandom next(request.randomSeed);next.draw(7,7);
        return TraceAdmissionResult{TraceAdmissionOutcome::Declined,next.state(),0,false};
    });
    auto expected=before.entries();expected[0].visible->suspicious=0;
    expected[1].visible->suspicious=expected[1].original->suspicious=2;
    expected[2].visible->suspicious=expected[2].original->suspicious=3;
    require(calls==1&&*computer.logs==before&&result.logs==std::vector<SecurityLogChange>{{0,AccessLogBank::restore(expected)}}&&
        result.passwords.size()==1&&result.observations.size()==4&&
        std::holds_alternative<SecurityLogFlag>(result.observations[0])&&
        std::holds_alternative<SecurityLogFlag>(result.observations[1])&&
        std::holds_alternative<SecurityHackAdmission>(result.observations[2])&&
        std::holds_alternative<SecurityLogFlag>(result.observations[3]),
        "Breach scan lost paired flags, original-only holes, untouched data or observation order");
    computer.logs=AccessLogBank::restore({{player,player}});
    const auto exemption=rule.sweep(std::span(&computer,1),12345,source,missions);
    require(exemption.passwords.empty()&&exemption.enabled.empty()&&exemption.randomSeed==12345&&
        exemption.logs.size()==1&&exemption.logs[0].bank.entries()[0].visible->suspicious==0&&
        exemption.logs[0].bank.entries()[0].original->suspicious==1,"Held trace exemption reset credentials or cleared original suspicion");
    const std::array unrelated{SecurityResetMission{6,"different-host"}};
    const auto ordinary=rule.sweep(std::span(&computer,1),12345,source,unrelated);
    require(ordinary.passwords.size()==1&&ordinary.logs[0].bank.entries()[0].visible->suspicious==2,
        "Unrelated held job exempted evidence from detection");
    computer.logs=AccessLogBank::restore({{ready,ready}});
    computer.deletion=SecurityDeletionFacts{true,"Fixture Company",2,100};calls=0;
    const auto deletion=rule.sweep(std::span(&computer,1),12345,source,{},[&](const SecurityBreachRequest &request) {
        require(request.randomSeed==12345 && request.prefix.passwords.empty() && request.prefix.observations.empty(),
            "Deletion news/category preceded ordered log admission");
        ++calls;SessionRandom next(request.randomSeed);next.draw(7,7);
        return TraceAdmissionResult{TraceAdmissionOutcome::Declined,next.state()};
    });
    require(calls==1 && deletion.passwords.size()==1 && deletion.observations.size()==3 &&
        std::holds_alternative<SecurityHackAdmission>(deletion.observations[0]) &&
        std::holds_alternative<SecurityLogFlag>(deletion.observations[1]) &&
        std::holds_alternative<SecurityDeletionNews>(deletion.observations[2]),"Deletion lost log/news/reset order");
    const auto &news=std::get<SecurityDeletionNews>(deletion.observations[2]).news;
    require(news.type==3 && news.data1==computer.address && news.date==100 &&
        std::get<std::string>(std::get<SessionText>(news.headline).arguments.at("category"))=="CORPORATE",
        "Deletion news lost category draw or captured metadata");
    computer.deletion.reset();
    computer.logs=AccessLogBank::restore(std::vector<AccessLogPair>(AccessLogBank::maxSlots,{ready,ready}));calls=0;
    const auto maximum=rule.sweep(std::span(&computer,1),12345,{}, {},[&](const SecurityBreachRequest &request) {
        require(request.slot==std::int32_t(calls)&&request.randomSeed==12345,"Maximum bank reordered or redrew an admission");
        ++calls;return TraceAdmissionResult{TraceAdmissionOutcome::Declined,request.randomSeed,0,false};
    });
    require(calls==4096&&maximum.passwords.empty()&&maximum.randomSeed==12345&&maximum.logs.size()==1&&
        maximum.observations.size()==8192,"Maximum breach bank exceeded its bounded per-computer context or lost edits");
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root) {
    const IcuData data(dataPath); const auto content=ContentSet::load({base},&data);
    const auto vectors=read(root/"vectors.json");
    SecurityResetRule rule(content);
    std::size_t count=0;
    for (const auto &v : vectors) {
        auto cs=computers(v.at("computers")); unsigned reads=0;
        const SecurityResetSource source=[&](std::string_view key) {
            require(key=="data/wordlist.txt","Default reset read another resource");
            ++reads;return bytes(v.at("words").get<std::string>());
        };
        SecurityResetCandidate result;
        if (!v.at("target").is_null()) {
            const auto target=v.at("target").get<std::size_t>();
            result=rule.changeCodes(cs,target,v.at("seed").get<std::uint32_t>(),source);
            require(result.logs.empty()&&result.observations.empty()&&result.lostLogins.empty(),
                "Direct code change staged sweep or disconnect effects");
            auto staged=cs;for(auto &system:staged[target].systems)system.enabled=true;
            const auto second=rule.changeCodes(staged,target,result.randomSeed,source);
            require(encoded(second)==v.at("second"),"Repeated code changes coalesced password draws");
        }
        else if (v.at("route").is_null()) result=rule.sweep(cs,v.at("seed").get<std::uint32_t>(),source);
        else {
            std::vector<SecurityResetHop> route;
            for (const auto &hop : v.at("route"))
                route.push_back({hop[0].is_null() ? std::nullopt : std::optional(hop[0].get<std::size_t>()),hop[1].get<std::int32_t>()});
            result=rule.disconnect(cs,route,v.at("cursor").get<std::int32_t>(),v.at("seed").get<std::uint32_t>(),source);
        }
        require(encoded(result)==v.at("expected"),"Independent reset/password/RNG vector differs at " + std::to_string(count));
        require(reads==(result.passwords.empty() ? 0u : v.at("target").is_null() ? 1u : 2u),
            "Word pool was not lazy, invocation-cached or fresh for the second call");
        for (std::size_t i=0;i<cs.size();++i)
            for (std::size_t s=0;s<cs[i].systems.size();++s)
                require(cs[i].systems[s].enabled==v.at("computers")[i].at("systems")[s][2] &&
                        cs[i].systems[s].bypassed==v.at("computers")[i].at("systems")[s][3],
                        "Candidate preparation changed captured systems");
        ++count;
    }
    require(rule.nextDeadline(12345,true)==12345 && rule.nextDeadline(12345)==41145 &&
            rule.nextDeadline(UINT32_MAX,true)==UINT32_MAX && rule.nextDeadline(UINT32_MAX-28800)==UINT32_MAX,
            "Native initial/eight-hour deadlines differ");
    rejects([&]{rule.nextDeadline(0);});
    require(rule.checkActive(),"Invalid caller date retired a healthy provider");
    SecurityResetRule overflow(content);rejects([&]{overflow.nextDeadline(UINT32_MAX);});
    require(!overflow.checkActive(),"Unrepresentable deadline retained its owner");

    const auto cs=computers(vectors[0].at("computers"));
    const std::vector<SecurityResetHop> route{{{},-1},{0,1}};
    const SecurityResetSource source=[](std::string_view key) {
        require(key=="data/wordlist.txt","Unexpected default pool");return bytes("abcdefgh ab password x");
    };
    {
        auto bank = cs;
        bank[0].type = 8;
        bank[0].accounts = {{1,"Shared owner"},{2,"Shared owner"}};
        bank[0].systems = {{4,2,false,true}};
        const auto changed = rule.changeCodes(bank,0,12345,{});
        require(changed.passwords.empty() && changed.randomSeed == 12345 &&
                    changed.enabled == std::vector<SecurityEnableChange>{{0,0}},
                "Duplicate bank Names blocked recovery or rotated bank passwords/RNG");
        bank[0].accounts[1].id = 1;
        rejects([&] { rule.changeCodes(bank,0,12345,{}); });
        bank[0].accounts[1].id = 2;
        bank[0].type = 2;
        rejects([&] { rule.changeCodes(bank,0,12345,{}); });
    }
    {
        std::vector<SecurityResetComputer> large;
        for(std::size_t i=0;i<maxWorldHosts;++i)
            large.push_back({"capacity-"+std::to_string(i),"Capacity computer","",2,true,true,{},{{77,"admin"}}});
        SecurityResetRule expanded(content);
        const auto changed=expanded.changeCodes(large,maxWorldHosts-1,12345,source);
        require(changed.passwords.size()==1&&changed.passwords[0].computer==maxWorldHosts-1&&changed.passwords[0].record==77,
            "Large-world direct reset could not address the last computer");
    }
    {
        const AccessLog clean{100,"relay","NPC",2,0,{}};
        const auto logs = AccessLogBank::restore(std::vector<AccessLogPair>(16, {clean, clean}));
        std::vector<SecurityResetComputer> chain;
        for (unsigned i = 0; i < 320; ++i)
            chain.push_back({"bank-" + std::to_string(i), "Same name", "", 8, true, true, {}, {}, logs});
        chain.front().logs = AccessLogBank{};
        chain.front().systems.push_back({4, 2, false, false});
        chain.back().logs->setSuspicious(15, 1);
        const auto result = rule.sweep(chain, 12345);
        require(result.enabled == std::vector<SecurityEnableChange>{{0, 0}} && result.randomSeed == 12345 &&
                    result.logs.size() == 1 && result.logs.front().computer == 319 &&
                    result.logs.front().bank.entries().back().visible->suspicious == 2,
                "Deep sweep lost a disabled system or the last suspicious log");
    }
    breachRules(content,cs[0],source);
    const auto variant=[&](const char *name){return ContentSet::load({base,root/name},&data);};
    {
        const auto pack = variant("restore-flag");
        SecurityResetRule restore(pack);
        auto captured = cs;
        const AccessLog clean{100, "relay", "NPC", 2, 0, {}};
        captured[0].logs = AccessLogBank::restore({{clean, clean}});
        const auto result = restore.sweep(captured, 12345);
        require(result.logs.empty() && result.observations.size() == 2 &&
                    captured[0].logs->entries()[0].visible == clean,
                "Restoring a staged flag lost its history or published an unchanged log bank");
    }
    const auto custom=variant("custom"); SecurityResetRule selected(custom);
    SessionRandom draw(12345);(void)draw.draw(7,7);
    const SecurityResetCandidate expected{{{0,900,"Lua β"}},{{0,2}},{},draw.state()};
    require(selected.sweep(cs,12345)==expected,"Custom policy used default accounts, systems or RNG");
    require(selected.changeCodes(cs,0,12345)==expected,"Direct code change repeated native account policy after replacement");
    auto disconnected=expected;disconnected.lostLogins={0};
    require(selected.disconnect(cs,route,0,12345)==disconnected && selected.nextDeadline(100,true)==103 &&
            selected.nextDeadline(100)==107,"Custom disconnect/cadence fell back to native policy");
    const auto paths=variant("paths"); SecurityResetRule pathRule(paths);unsigned reads=0;
    require(encoded(pathRule.sweep(cs,12345,[&](std::string_view key){
        require(key=="data/lua-reset.txt","Lua path replacement read native pool");++reads;return bytes("lua");
    }))==read(root/"paths.json") && reads==1,"Custom source/path/password order differs");
    auto offline=cs;offline[0].running=false;
    const auto empty=variant("empty");SecurityResetRule emptyRule(empty);
    require(emptyRule.sweep(offline,12345)==SecurityResetCandidate{{},{},{},12345},
            "Custom provider was forced through native offline/reset policy");
    require(emptyRule.changeCodes(offline,0,12345)==SecurityResetCandidate{{},{},{},12345},
            "Direct custom no-op was forced through native reset policy");
    const auto fresh=variant("fresh");SecurityResetRule freshRule(fresh);
    for (int i=0;i<3;++i)
        require(freshRule.sweep(cs,12345).passwords==std::vector<SecurityPasswordChange>{{0,900,"1"}} &&
                freshRule.disconnect(cs,route,0,12345).passwords==std::vector<SecurityPasswordChange>{{0,900,"1"}} &&
                freshRule.changeCodes(cs,0,12345).passwords==std::vector<SecurityPasswordChange>{{0,900,"1"}} &&
                freshRule.nextDeadline(100)==101,"Reset exports retained a Lua heap between calls");

    // Role-based custom addresses are a standalone extension, not native address evidence.
    for (const auto role : {"social-security","academic"}) {
        auto extension=cs;extension[0].type=0;extension[0].role=role;
        auto native=extension;native[0].role="";native[0].address="653.76.235.432";
        require(rule.sweep(extension,12345,source)==rule.sweep(native,12345,source),
                "Custom role did not select the three-account reset policy");
    }
    const auto retirement=[&](auto operation) {
        SecurityResetRule failed(content);rejects([&]{operation(failed);});
        require(!failed.checkActive(),"Failed provider did not retire");
        rejects([&]{failed.sweep(cs,12345,source);});
    };
    retirement([&](auto &r){r.sweep(offline,12345,source);});
    auto readOnly=cs;readOnly[0].writable=false;
    retirement([&](auto &r){r.sweep(readOnly,12345,source);});
    auto missing=cs;missing[0].accounts.erase(missing[0].accounts.begin()+1);
    retirement([&](auto &r){r.sweep(missing,12345,source);});
    retirement([&](auto &r){r.changeCodes(missing,0,12345,source);});
    const std::vector<SecurityResetHop> unknown{{{},-1},{{},0}};
    retirement([&](auto &r){r.disconnect(cs,unknown,0,12345,source);});
    for (const auto &pool : {std::string(""),std::string("a\0b",3),std::string("123456789")})
        retirement([&](auto &r){r.sweep(cs,12345,[&](auto){return bytes(pool);});});
    retirement([&](auto &r){r.sweep(cs,12345);});
    retirement([&](auto &r){r.changeCodes(cs,0,12345);});
    retirement([&](auto &r){r.sweep(cs,12345,[](auto)->std::vector<std::uint8_t>{
        throw std::runtime_error("reset-private-marker");});});

    // Caller fact/reference errors precede provider activation and can be corrected.
    const auto invalid=[&](auto change){auto bad=cs;change(bad);rejects([&]{rule.sweep(bad,12345,source);});
        require(rule.checkActive(),"Invalid captured facts retired a healthy rule");};
    invalid([](auto &c){c[0].name=std::string(1,char(255));});
    invalid([](auto &c){c.push_back(c[0]);});
    invalid([](auto &c){c[0].accounts.push_back(c[0].accounts[0]);});
    invalid([](auto &c){c[0].systems[0].level=-1;});
    invalid([](auto &c){c[0].systems.resize(65);});
    invalid([](auto &c){c.resize(257);});
    rejects([&]{rule.sweep(cs,0,source);});
    rejects([&]{rule.disconnect(cs,route,-1,12345,source);});
    rejects([&]{rule.disconnect(cs,route,2,12345,source);});
    auto badRoute=route;badRoute[0].computer=0;
    rejects([&]{rule.disconnect(cs,badRoute,0,12345,source);});
    badRoute=route;badRoute[1].account=-2;
    rejects([&]{rule.disconnect(cs,badRoute,0,12345,source);});
    badRoute=route;badRoute[1].computer=1;
    rejects([&]{rule.disconnect(cs,badRoute,0,12345,source);});
    require(rule.checkActive(),"Invalid caller route retired healthy rule");
    rejects([&]{rule.changeCodes(cs,cs.size(),12345,source);});
    rejects([&]{rule.changeCodes(readOnly,0,12345,source);});
    require(rule.checkActive(),"Invalid direct target retired a healthy rule");
    auto scoped=cs;auto other=cs.front();other.address="other-host";other.name="Other";scoped.push_back(other);
    const AccessLog evidence{100,"relay","PLAYER",2,2,{}};
    scoped[0].logs=AccessLogBank::restore({{evidence,evidence}});
    const auto original=*scoped[0].logs;
    const auto direct=rule.changeCodes(scoped,0,12345,source);
    require(direct.logs.empty()&&direct.observations.empty()&&direct.lostLogins.empty()&&*scoped[0].logs==original,
            "Direct rotation scanned evidence, admitted an investigation or invalidated a remembered login");
    for(const auto name:{"codes-other","codes-logs","codes-route","codes-lost","codes-late","codes-budget","codes-return","codes-missions","codes-child"}) {
        const auto bad=variant(name);SecurityResetRule failed(bad);
        rejects([&]{failed.changeCodes(scoped,0,12345,source);});
        require(!failed.checkActive()&&*scoped[0].logs==original,"Failed code change retained its owner or changed input evidence");
    }
    auto unknownName=cs;unknownName[0].name="";unknownName[0].writable=false;unknownName[0].type=0;
    for(auto &s:unknownName[0].systems)s.enabled=true;
    rejects([&]{rule.sweep(unknownName,12345);});
    require(rule.checkActive()&&rule.disconnect(unknownName,route,0,12345)==SecurityResetCandidate{{},{},{},12345},
            "Unknown read-only adapter name prevented a confirmed disconnect no-op");
    for(const auto name:{"unknown-name","unknown-compare"}) {
        const auto bad=variant(name);SecurityResetRule failed(bad);
        rejects([&]{failed.disconnect(unknownName,route,0,12345);});
        require(!failed.checkActive(),"Unknown raw-name observation was fabricated or ignored");
    }

    for (const auto name : {"feature","old-feature","missing-codes","codes-signature","schema","signature","extra-export","no-gameplay"})
        rejects([&]{const auto bad=variant(name);SecurityResetRule r(bad);});
    for (const auto name : {"module-host","bad-computer","bad-account","bad-system","duplicate-password",
        "duplicate-enable","empty-password","large-password","nul-password","utf8-password","sweep-route","sweep-lost",
        "late-error","bad-key","outside-key","absolute-key","big-resource","resource-limit","ui","bank",
        "random-range","random-overflow","budget","heap","return"}) {
        const auto bad=variant(name);SecurityResetRule failed(bad);unsigned called=0;
        rejects([&]{failed.sweep(cs,12345,[&](std::string_view key){
            ++called;return key=="data/large.txt" ? std::vector<std::uint8_t>(65537,'x') : bytes("abc");
        });});
        require(!failed.checkActive(),"Malformed provider retained its owner");
        rejects([&]{failed.sweep(cs,12345,source);});
        if (std::string_view(name)=="bad-key" || std::string_view(name)=="outside-key" || std::string_view(name)=="absolute-key")
            require(called==0,"Invalid resource path reached the source");
        if (std::string_view(name)=="resource-limit") require(called==8,"Ninth resource reached source");
        SecurityResetRule direct(bad);
        rejects([&]{direct.changeCodes(cs,0,12345,[&](std::string_view key){
            return key=="data/large.txt"?std::vector<std::uint8_t>(65537,'x'):bytes("abc");
        });});
        require(!direct.checkActive(),"Malformed direct provider retained its owner");
    }
    for (const auto name : {"deadline-zero","deadline-equal","deadline-overflow","deadline-host","module-host"}) {
        const auto bad=variant(name);SecurityResetRule failed(bad);
        rejects([&]{failed.nextDeadline(100);});require(!failed.checkActive(),"Malformed deadline retained owner");
    }
    auto cancelled=std::make_shared<std::atomic_bool>(true);
    SecurityResetRule cancellation(content,cancelled);unsigned called=0;
    rejects([&]{cancellation.sweep(cs,12345,[&](auto){++called;return bytes("abc");});});
    require(called==0,"Cancelled rule reached source");
    SecurityResetRule cancelledCodes(content,cancelled);
    rejects([&]{cancelledCodes.changeCodes(cs,0,12345,[&](auto){++called;return bytes("abc");});});
    require(called==0,"Cancelled direct rule reached source");
    cancelled->store(false);rejects([&]{cancellation.sweep(cs,12345,source);});
    SecurityResetRule during(content,cancelled);
    rejects([&]{during.sweep(cs,12345,[&](auto){cancelled->store(true);return bytes("abc");});});
    cancelled->store(false);rejects([&]{during.nextDeadline(100);});
    SecurityResetRule duringCodes(content,cancelled);
    rejects([&]{duringCodes.changeCodes(cs,0,12345,[&](auto){cancelled->store(true);return bytes("abc");});});
    cancelled->store(false);require(!duringCodes.checkActive(),"Late direct cancellation retained its owner");
    std::weak_ptr<int> borrowed;
    {
        auto marker=std::make_shared<int>(0);borrowed=marker;
        const SecurityResetSource scoped=[marker](auto){++*marker;return bytes("abc");};
        (void)rule.sweep(cs,12345,scoped);(void)rule.changeCodes(cs,0,12345,scoped);
        require(*marker==2,"Source was not cached per query");
    }
    require(borrowed.expired(),"Rule retained a borrowed resource callback");
    std::cout<<count<<" independent reset/password/RNG vectors; custom policy, deadlines, isolation and failure guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try { if(argc!=4)throw std::runtime_error("Expected ICU data, base pack and fixture root");run(argv[1],argv[2],argv[3]);return 0; }
    catch(const std::exception &why){std::cerr<<why.what()<<'\n';return 1;}
}
