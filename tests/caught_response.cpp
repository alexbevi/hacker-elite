// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_response.h"
#include "game/mail_response.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "game/session_storage.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
std::string stage;
constexpr auto target = "10.20.30.99";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
SessionActorReference actor(std::string_view kind) {
    if (kind == "player") return PlayerActor{};
    if (kind == "mailbox") return MailboxActor{"Fixture Company"};
    return PersonActor{7};
}
OnboardingProfile profile(const ContentSet &content) {
    return {{"Agent","response-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
}
SessionState fixture(const ContentSet &content) {
    auto state = createSession(content,profile(content),{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
    Test::addFinancialWorld(state); Test::addActorWorld(state);
    // Both synthetic banks participate in the destination-selection oracle.
    for(const auto &bank:state.companyWorld->computers)if(bank.security.type&8)
        std::ranges::find(state.hosts,bank.address,&SessionHost::address)->targetable=true;
    for (auto &person : state.population->people) person.incomingMail.emplace();
    state.actorWorld->mailboxes[0].incomingMail.emplace();
    auto computer = Test::companyFacts().computers[1]; computer.address=target; computer.name="Caught target";
    computer.records={};
    for (const auto name : {"reader","admin","readwrite","readonly"}) computer.addAccount({name,std::string("original-")+name,1});
    computer.security.systems={{1,2,false,false},{4,1,true,false},{8,3,false,false}};
    const AccessLog log{state.date,"relay","PLAYER",2,2,{}};
    computer.logs=AccessLogBank::restore({{log,log}});
    state.companyWorld->computers.push_back(std::move(computer));
    auto host=*state.findHost(Test::companyPublic);host.address=target;state.hosts.push_back(std::move(host));
    state.generation=1;state.validate(content);return state;
}
void configure(SessionState &state,const Json &test) {
    auto &computer=state.companyWorld->computers.back();
    computer.security.action=test.value("action",2);computer.security.type=test.value("type",2);
    computer.running=!test.value("offline",false);state.randomSeed=test.value("seed",12345u);
    state.date=test.value("now",state.date);state.companyWorld->companies.front().size=test.value("size",3);
    if(test.value("no_banks",false))for(auto &value:state.companyWorld->computers)
        if(value.security.type&8)value.running=false;
    if(test.value("empty_bank",false)) {
        state.financial->people.clear();state.companyWorld->computers[2].running=false;
        state.financial->banks[0].accounts=FinancialBank{};state.companyWorld->computers[1].records={};
    }
    if(test.value("full_missions",false))while(state.missions.size()<256) {
        auto mission=state.missions.front();mission.id=std::uint32_t(state.missionBoard->nextMissionId++);
        state.missions.push_back(std::move(mission));
    }
    if(test.value("mission_exhausted",false))state.missionBoard->nextMissionId=std::uint64_t(UINT32_MAX)+1;
    if(test.value("last_identity",false))state.missionBoard->nextMissionId=UINT32_MAX;
    if(test.value("enabled",false))for(auto &system:computer.security.systems)system.enabled=true;
    if(test.value("database",false))state.criminal=SessionCriminalDatabase{target};
    if(test.value("agent",false)) {
        state.population->people[0].agent=SessionAgentFacts{"Saved alias"};state.population->people[0].ratings.uplink=0;
    }
    const auto recipient=actor(test.value("actor","person"));
    if(!std::holds_alternative<PlayerActor>(recipient)) {
        auto &inbox=**state.findIncomingMail(recipient);
        auto message=state.messages.front();message.id=inbox.nextMessageId++;
        message.to=std::string(state.actorFacts(recipient)->name);message.sender="OLD";inbox.messages.push_back(message);
        if(test.value("pending",false)) {
            inbox.messages.clear();inbox.nextMessageId=1;
            const auto name=std::string(state.actorFacts(recipient)->name);
            state.mail->pending.push_back({state.mail->nextQueueId++,state.date,"PLAYER",name,{name,"Subject","Body",{},{}},{}});
        }
        if(test.value("unknown",false))state.findIncomingMail(recipient)->reset();
    }
    if(test.value("full",false)||test.value("exhausted",false)) {
        auto &messages=std::holds_alternative<PlayerActor>(recipient)?state.messages:(*state.findIncomingMail(recipient))->messages;
        auto &next=std::holds_alternative<PlayerActor>(recipient)?state.mail->nextMessageId:(*state.findIncomingMail(recipient))->nextMessageId;
        if(test.value("full",false))while(messages.size()<256) {
            auto message=messages.back();message.id=next++;messages.push_back(std::move(message));
        }
        if(test.value("exhausted",false))next=UINT32_MAX;
    }
}
Json observe(const ContentSet &content,const SessionState &before,const SessionState &after,const Json &test) {
    const auto recipient=actor(test.value("actor","person"));
    const auto *old=before.findComputer(target);const auto *computer=after.findComputer(target);
    Json passwords=Json::object(),systems=Json::array(),messages=Json::array(),fines=Json::array();
    for(const auto &account:computer->accounts())passwords[account.name]=account.password;
    for(const auto &system:computer->security.systems)systems.push_back({system.enabled,system.bypassed});
    const std::vector<SessionMessage> empty;
    const auto messagesFor=[&](const SessionState &state)->const std::vector<SessionMessage> & {
        if(std::holds_alternative<PlayerActor>(recipient))return state.messages;
        const auto *inbox=state.findIncomingMail(recipient);return inbox&&*inbox?(*inbox)->messages:empty;
    };
    const auto nextFor=[&](const SessionState &state) {
        if(std::holds_alternative<PlayerActor>(recipient))return state.mail->nextMessageId;
        const auto *inbox=state.findIncomingMail(recipient);return inbox&&*inbox?(*inbox)->nextMessageId:0u;
    };
    const auto &previous=messagesFor(before);const auto &notices=messagesFor(after);
    require(notices.size()>=previous.size()&&std::equal(previous.begin(),previous.end(),notices.begin()),"Caught warning consumed or changed an earlier message");
    auto next=nextFor(before);
    for(std::size_t i=previous.size();i<notices.size();++i) {
        const auto &message=notices[i];
        require(message.id==next++&&message.to==after.actorFacts(recipient)->name&&message.sender=="Fixture Company"&&message.date==after.date&&
            message.links.empty()&&message.codes.empty()&&message.body.behavior==caughtResponseTarget,
            "Caught warning lost canonical recipient, sender, date, producer or notice scope");
        messages.push_back({{"from",formatMailText(content,"en",message.from)},
            {"subject",formatMailText(content,"en",message.subject)},{"body",formatMailText(content,"en",message.body)}});
    }
    require(next==nextFor(after),"Caught notice lost its next identity");
    require(after.missions.size()>=before.missions.size()&&std::equal(before.missions.begin(),before.missions.end(),after.missions.begin()),
        "Caught fine changed an earlier assignment");
    auto board=before.missionBoard;
    for(std::size_t i=before.missions.size();i<after.missions.size();++i) {
        const auto &mission=after.missions[i];
        require(std::holds_alternative<PlayerActor>(recipient)&&mission.type==20&&mission.fine&&mission.id==board->nextMissionId++&&
            mission.links.empty()&&mission.codes.empty(),"Caught fine lost Player assignment, shared identity or grant scope");
        const auto &fine=*mission.fine;
        fines.push_back({{"id",mission.id},{"bank",fine.destination.bank},{"account",fine.destination.number},
            {"amount",fine.amount},{"due",fine.dueDate},{"payer",fine.payer},{"offence",formatSessionText(content,"en",fine.offence)},
            {"offence_behavior",fine.offence.behavior},{"offence_key",fine.offence.key},
            {"payment",mission.payment},{"payment_status",mission.paymentStatus},{"difficulty",mission.difficulty}});
    }
    require(after.missionBoard==board,"Caught fine changed offers or lost its next identity");
    auto isolated=after;auto changed=std::ranges::find(isolated.companyWorld->computers,target,&SessionComputer::address);
    changed->records=old->records;changed->security.systems=old->security.systems;
    isolated.randomSeed=before.randomSeed;isolated.mail=before.mail;
    isolated.missions=before.missions;isolated.missionBoard=before.missionBoard;
    const auto advance=test.value("advance",0);
    require(after.account.loan==before.account.loan && after.account.balance==before.account.balance+advance &&
        after.account.logs.size()==before.account.logs.size()+std::size_t(test.contains("advance")),"Caught fine lost its selected advance");
    require(std::equal(before.account.logs.entries().begin(),before.account.logs.entries().end(),after.account.logs.entries().begin()),
        "Caught fine changed earlier account history");
    if(!test.contains("advance"))require(after.account==before.account,"Caught response changed an unrelated account");
    isolated.account=before.account;
    if(std::holds_alternative<PlayerActor>(recipient))isolated.messages=before.messages;
    else *isolated.findIncomingMail(recipient)=*before.findIncomingMail(recipient);
    require(isolated.sameWorld(before)&&isolated.generation==before.generation,"Caught response changed logs, counters, grants, scores, events or another host");
    Json position=nullptr;
    if(!after.mail->pending.empty()&&after.mail->pending.front().afterIncoming)position=*after.mail->pending.front().afterIncoming;
    return {{"passwords",passwords},{"systems",systems},{"seed",std::get<std::uint32_t>(after.randomSeed.value())},{"messages",messages},{"position",position},
        {"fines",fines},{"next",after.missionBoard->nextMissionId}};
}
void connections(const ContentSet &content, const fs::path &root, const Json &cases) {
    Json results = Json::array();
    for (const auto &test : cases) {
        auto state = fixture(content); configure(state,test);
        for (auto &computer : state.companyWorld->computers) if (!computer.logs) computer.logs.emplace();
        const auto reference = actor(test.value("actor","person"));
        if(test.value("player_connected",false)) {state.connected=true;state.route={"127.0.0.1",target};}
        const auto trace = test.value("trace",1), cursor = test.value("cursor",0);
        const auto route = test.value("route",std::vector<std::string>{Test::companyPublic,target});
        if (auto *value = state.findActorConnection(reference); value && !test.value("unknown_connection",false))
            *value = SessionActorConnection{std::uint8_t(trace),cursor,route};
        if (test.value("unknown_local",false)) state.actorWorld->mailboxes[0].localHost.reset();
        if (test.value("remote_known",false)) state.actorWorld->mailboxes[0].remoteHost = target;
        const auto name = std::string(state.actorFacts(reference)->name);
        AccessLogBank logs;
        logs.append({state.date-300,Test::companyPublic,name,2,0,{}});
        logs.append({state.date,Test::companyPublic,"PLAYER",2,0,{}});
        if (test.value("full_logs",false)) while (logs.entries().size()<AccessLogBank::maxSlots)
            logs.append({state.date,Test::companyPublic,"other",1,0,{}});
        state.companyWorld->computers.back().logs = logs;
        state.validate(content);
        const auto before = encodeSessionRecord(state,content);
        Json result{{"before",Json::parse(before.begin()+8,before.end()-4)["state"]}};
        auto token = std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        try {
            const auto after = prepareCaughtConnection(content,state,reference,target,{},token);
            const auto bytes = encodeSessionRecord(after,content);
            require(decodeSessionRecord(bytes,state.profile,content).sameWorld(after),"Caught connection round trip changed its result");
            result["after"] = Json::parse(bytes.begin()+8,bytes.end()-4)["state"];
        } catch (const ScriptError &error) { result["error"] = true; result["failure"] = int(error.reason); }
        catch (const std::exception &error) {
            require(std::string_view(error.what()).find("connection-private-marker")==std::string_view::npos,"Private connection error escaped");
            result["error"] = true;
        }
        require(encodeSessionRecord(state,content)==before,"Caught connection preparation changed its input");
        results.push_back(std::move(result));
    }
    std::ofstream(root/"observed.json") << results.dump();
}
void run(const ContentSet &content,const fs::path &root,const std::string &variant,const std::string &mode) {
    Json cases;std::ifstream(root/"cases.json")>>cases;
    stage="fixture";const auto seed=fixture(content);Json result=Json::array();
    if(mode=="connection") {connections(content,root,cases);return;}
    std::ofstream(root/"facts.json")<<Json{{"date",seed.date},{"current_bank",seed.account.bank},
        {"current_account",seed.account.number},{"next",seed.missionBoard->nextMissionId}};
    if(mode=="inspect") {
        std::ifstream file(root/cases.front().at("candidate").get<std::string>(),std::ios::binary);
        const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(file),{});
        const auto restored=decodeSessionRecord(bytes,seed.profile,content);
        require(std::ranges::any_of(restored.missions,[](const auto &mission){return mission.type==20;}),"Captured response lost its fine");
        require(encodeSessionRecord(restored,content)==bytes,"Inspection rewrote fine assignments, identity or RNG");
        return;
    }
    const auto sourceFor=[&](const Json &test,unsigned &reads,const std::shared_ptr<std::atomic_bool> &token) {
        return SecurityResetSource([&,test,token](std::string_view key) {
            require(key=="data/wordlist.txt","Caught code changes escaped their selected resource scope");++reads;
            if(test.value("resource_error",false))throw std::runtime_error("response-private-marker");
            if(test.value("cancel_source",false))token->store(true);
            const std::string pool="amber birch cedar dawn ember";return std::vector<std::uint8_t>(pool.begin(),pool.end());
        });
    };
    if(mode!="vectors") {
        const auto home=root/(variant+"-"+cases.front().value("actor","person")+"-saved");SessionStorage storage(home);const auto p=profile(content);
        auto state=seed;configure(state,cases.front());
        const auto expected=root/(variant+"-expected.bin");
        if(mode=="save") {
            fs::create_directory(home);auto checkpoint=p;checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
            OnboardingProfiles profiles(home);require(profiles.create(checkpoint).succeeded()&&profiles.complete(checkpoint).succeeded(),"Response save profile setup failed");
            state.generation=0;storage.save(state,content);
        } else { const auto saved=storage.load(p,content);require(saved.has_value(),"Response save is missing");state=saved->state; }
        unsigned reads=0;auto token=std::make_shared<std::atomic_bool>(false);const auto source=sourceFor(cases.front(),reads,token);
        const auto after=prepareCaughtResponse(content,state,actor(cases.front().value("actor","person")),target,source,token);
        const auto encoded=encodeSessionRecord(after,content);
        if(mode=="save") {std::ofstream file(expected,std::ios::binary);file.write(reinterpret_cast<const char *>(encoded.data()),encoded.size());}
        else {std::ifstream file(expected,std::ios::binary);const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(file),{});require(bytes==encoded,"Fresh-process response lost notices, credentials, RNG or captured facts");}
        return;
    }
    for(const auto &test:cases) {
        stage="response vector "+std::to_string(result.size());
        auto state=seed;configure(state,test);state.validate(content);const auto original=state;
        const auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));unsigned reads=0;
        const auto source=sourceFor(test,reads,token);Json value;
        try {
            const auto reference=test.value("missing_actor",false)?SessionActorReference(PersonActor{999}):actor(test.value("actor","person"));
            auto after=prepareCaughtResponse(content,state,reference,test.value("missing_target",false)?"Unresolved":target,source,token);
            value=observe(content,state,after,test);
            const auto record=encodeSessionRecord(after,content);
            require(decodeSessionRecord(record,after.profile,content).sameWorld(after),"Response record round trip changed the candidate");
        } catch(const ScriptError &error) {
            require(!test.contains("failure")||test["failure"]==int(error.reason),"Nested fine failure lost its category");
            require(!token->load()||error.reason==ScriptFailure::Cancelled,"Nested response lost its cancellation category");
            require(!test.value("unsupported",false),"Expected explicit unsupported outcome, not a provider failure");
            require(std::string_view(error.what()).find("response-private-marker")==std::string_view::npos,"Private caught response text escaped");
            value={{"error",true}};
        } catch(const std::exception &error) {
            require(!test.contains("failure"),"Nested fine failure lost its typed error");
            require(!token->load(),"Nested response lost its cancellation category");
            require(!test.value("unsupported",false)||std::string_view(error.what()).find("Selected caught response is unsupported:")!=std::string_view::npos,
                "Unsupported fine was reported as an unrelated failure");
            require(std::string_view(error.what()).find("response-private-marker")==std::string_view::npos,"Private caught response text escaped");
            value={{"error",true}};
        }
        require(state.sameWorld(original)&&state.generation==original.generation,"Failed or prepared caught response changed its source world");
        value["reads"]=reads;result.push_back(std::move(value));
    }
    std::ofstream(root/"observed.json")<<result.dump();
}
}
int main(int argc,char **argv) {
    try {
        require(argc==6||argc==7,"Expected DATA BASE ROOT VARIANT MODE [EXTRA]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(std::string_view(argv[4])!="default")packs.push_back(fs::path(argv[3])/argv[4]);
        if(argc==7)packs.emplace_back(argv[6]);
        const auto content=ContentSet::load(packs,&data);run(content,argv[3],argv[4],argv[5]);return 0;
    } catch(const std::exception &error){std::cerr<<stage<<": "<<error.what()<<'\n';return 1;}
}
