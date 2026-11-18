// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/caught_immediate.h"
#include "game/rating_change.h"
#include "game/mail_response.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("caught-private-marker") == std::string_view::npos,
                "Caught provider exposed private text"); return;
    }
    throw std::runtime_error("Expected caught prefix rejection");
}
SessionActorReference actor(std::string_view kind) {
    if (kind == "player") return PlayerActor{};
    if (kind == "mailbox") return MailboxActor{"Fixture Company"};
    return PersonActor{7};
}
SessionState fixture(const ContentSet &content, const Json &test) {
    OnboardingProfile profile{{"Agent", "caught-private-key"}, {3,true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addFinancialWorld(state); Test::addActorWorld(state); state.generation = 1;
    const auto kind = test.at("kind").get<std::string>(); const auto recipient = actor(kind);
    if (test.contains("name")) state.population->people[0].name = test.at("name").get<std::string>();
    const auto r = test.at("ratings").get<std::array<std::int32_t,5>>();
    SessionRatings ratings{r[0],r[1],r[2],r[3],r[4]};
    if (kind == "player") {
        state.uplinkRating = r[0]; state.neuromancerRating = r[1]; state.creditRating = r[2];
        state.mail->uplinkScore = r[3]; state.mail->neuromancerScore = r[4];
    } else if (kind == "mailbox") state.actorWorld->mailboxes[0].ratings = ratings;
    else {
        state.population->people[0].ratings = ratings;
        if (kind == "agent") state.population->people[0].agent = SessionAgentFacts{"Saved alias"};
    }
    for (auto &person : state.population->people) person.incomingMail.emplace();
    state.actorWorld->mailboxes[0].incomingMail.emplace();
    auto &source = state.companyWorld->computers[1]; source.security.action = test.value("action",4);
    state.companyWorld->companies[0].size = test.value("size",90);
    state.companyWorld->companies[0].managingDirector = "Retained managing director";
    auto target = std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address);
    target->recentHacks = {INT32_MAX, INT32_MIN, 17};
    state.criminal = SessionCriminalDatabase{Test::companyPublic};
    if (test.value("record",true)) {
        const auto name = kind == "player" ? state.profile.registration.name : std::string(state.actorFacts(recipient)->name);
        RecordFields fields{{"Name",name},{"Other","Retained"}};
        if (!test.at("history").is_null()) fields.emplace("Convictions",test.at("history").get<std::string>());
        state.companyWorld->computers[0].records.append(std::move(fields));
    }
    if (test.value("analysis",false)) state.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
    state.validate(content); return state;
}
Json observe(const SessionState &before, const SessionState &after, std::string_view kind) {
    const auto ref = actor(kind); const auto facts = after.actorFacts(ref); const auto &r = facts->ratings;
    const auto counts = after.findHost(Test::companyInternal)->recentHacks;
    const auto name = kind == "player" ? after.profile.registration.name : std::string(after.actorFacts(ref)->name);
    const auto *record = after.companyWorld->computers[0].records.first("Name",name);
    const auto *history = record ? record->field("Convictions") : nullptr;
    Json messages = Json::array();
    const auto add = [&](const SessionMessage &message) {
        require(message.to == (kind == "player" ? "PLAYER" : name), "Rating notice lost its raw owner");
        require(message.date == before.date, "Notice delivery changed its processing date");
        messages.push_back(message.body.key.substr(message.body.key.find(":mail.")+6));
    };
    if (kind == "player") for (std::size_t i=before.messages.size();i<after.messages.size();++i) add(after.messages[i]);
    else for (const auto &message : (*after.findIncomingMail(ref))->messages) add(message);
    return {{"ratings",{*r.uplink,*r.neuromancer,*r.credit,*r.uplinkScore,*r.neuromancerScore}},
        {"counts",{counts.recent,counts.currentPeriod,counts.previousPeriod}},
        {"history",history?Json(*history):Json(nullptr)},{"messages",messages}};
}
void retained(const SessionState &before, SessionState projection, std::string_view kind) {
    const auto ref = actor(kind);
    std::ranges::find(projection.hosts, Test::companyInternal, &SessionHost::address)->recentHacks =
        before.findHost(Test::companyInternal)->recentHacks;
    projection.companyWorld->computers[0].records = before.companyWorld->computers[0].records;
    if (kind == "player") {
        projection.uplinkRating=before.uplinkRating;projection.neuromancerRating=before.neuromancerRating;
        projection.creditRating=before.creditRating;projection.mail->uplinkScore=before.mail->uplinkScore;
        projection.mail->neuromancerScore=before.mail->neuromancerScore;
        projection.mail->nextMessageId=before.mail->nextMessageId;projection.messages=before.messages;
    } else {
        if (kind == "mailbox") projection.actorWorld->mailboxes[0].ratings=before.actorWorld->mailboxes[0].ratings;
        else projection.population->people[0].ratings=before.population->people[0].ratings;
        *projection.findIncomingMail(ref)=*before.findIncomingMail(ref);
    }
    require(projection.sameWorld(before), "Caught prefix altered another owner, financial facts, RNG, time or grants");
}
void run(const fs::path &data,const fs::path &base,const fs::path &root) {
    const IcuData icu(data);const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view key){return ContentSet::load({base,root/key},&icu);};
    Json vectors;std::ifstream(root/"vectors.json")>>vectors;Json actual=Json::array();
    for(const auto &test:vectors) {
        try {
        auto before=fixture(content,test);const auto kind=test.at("kind").get<std::string>();
        const auto after=test.value("mode","")=="rating"?
            prepareRatingChange(content,before,actor(kind),test.at("field")=="uplink"?RatingScore::Uplink:RatingScore::Neuromancer,test.at("delta").get<std::int32_t>()):
            prepareCaughtImmediate(content,before,actor(kind),Test::companyInternal);
        actual.push_back(observe(before,after,kind));retained(before,after,kind);
        if (test.contains("name")) for (const auto &notice : (*after.findIncomingMail(actor(kind)))->messages) {
            if (notice.body.key.find("neuromancer") != std::string::npos)
                require(formatMailText(content,"en",notice.body).size() < 256,"Default Neuromancer notice exceeds native buffer");
            if (notice.body.arguments.contains("agent"))
                require(std::get<std::string>(notice.body.arguments.at("agent")) == test.at("name").get<std::string>(),
                    "Default NPC notice replaced its raw name with the handle");
        }
        } catch (const std::exception &error) { throw std::runtime_error("Vector " + std::to_string(actual.size()) + ": " + error.what()); }
    }
    std::ofstream(root/"actual.json")<<actual.dump();
    auto before=fixture(content,vectors[0]);const auto original=encodeSessionRecord(before,content);
    for(const auto name:{"error","late","module","feature","signature","schema","omit","duplicate","field","crime-double"}) {
        rejects([&]{const auto rules=selected(name);prepareCaughtImmediate(rules,before,PersonActor{7},Test::companyInternal);});
        require(encodeSessionRecord(before,content)==original,"Rejected caught prefix changed accepted state");
    }
    for(const auto name:{"rating-error","rating-missing","rating-double","rating-range","rating-notice","rating-budget"}) {
        rejects([&]{const auto rules=selected(name);prepareCaughtImmediate(rules,before,PersonActor{7},Test::companyInternal);});
        require(encodeSessionRecord(before,content)==original,"Nested rating failure published crime/counters/notices");
    }
    const auto budget=selected("rating-budget");
    try {prepareCaughtImmediate(budget,before,PersonActor{7},Test::companyInternal);throw std::runtime_error("Expected nested instruction failure");}
    catch(const ScriptError &error){require(error.reason==ScriptFailure::Instructions,"Nested rating failure lost its category");}
    const auto custom=selected("custom");const auto changed=prepareCaughtImmediate(custom,before,PersonActor{7},Test::companyInternal);
    require(changed.findHost(Test::companyInternal)->recentHacks==RecentHacks{11,12,13} &&
        changed.companyWorld->computers[0].records.first("Name",before.population->people[0].name)->fields.at("Convictions")=="Custom", "Selected caught rule fell back");
    const auto ratingCustom=selected("rating-custom");
    const auto replaced=prepareCaughtImmediate(ratingCustom,before,PersonActor{7},Test::companyInternal);
    require(replaced.population->people[0].ratings==SessionRatings{9,8,-17,777,888},"Nested selected rating rule fell back");
    auto missing=before;missing.population->people[0].ratings.uplinkScore.reset();
    rejects([&]{prepareCaughtImmediate(content,missing,PersonActor{7},Test::companyInternal);});
    auto noInbox=before;noInbox.population->people[0].incomingMail.reset();
    rejects([&]{prepareCaughtImmediate(content,noInbox,PersonActor{7},Test::companyInternal);});
    auto overflow=before;overflow.companyWorld->computers[0].records.setField(
        overflow.companyWorld->computers[0].records.first("Name",overflow.population->people[0].name)->id,"Convictions",std::string(32768,'x'));
    rejects([&]{prepareCaughtImmediate(content,overflow,PersonActor{7},Test::companyInternal);});
    auto noDatabase=before;noDatabase.criminal.reset();
    rejects([&]{prepareCaughtImmediate(content,noDatabase,PersonActor{7},Test::companyInternal);});
    const auto broken=selected("rating-error");
    for(auto action:{0,1,2,3}) {
        auto early=missing;early.criminal.reset();early.companyWorld->computers[1].security.action=action;
        const auto result=prepareCaughtImmediate(broken,early,PersonActor{7},Test::companyInternal);
        require(result.population==early.population && result.companyWorld==early.companyWorld &&
            result.findHost(Test::companyInternal)->recentHacks==RecentHacks{INT32_MIN,INT32_MIN+1,17},
            "Action below four queried ratings/criminal data or lost wrapped counts");
    }
    auto full=before;full.population->people[0].incomingMail->nextMessageId=UINT32_MAX;
    rejects([&]{prepareCaughtImmediate(content,full,PersonActor{7},Test::companyInternal);});
    const auto cancelled=std::make_shared<std::atomic_bool>(true);
    try{prepareCaughtImmediate(content,before,PersonActor{7},Test::companyInternal,cancelled);throw std::runtime_error("Expected cancellation");}
    catch(const ScriptError &error){require(error.reason==ScriptFailure::Cancelled,"Caught cancellation category changed");}
    const auto saved=encodeSessionRecord(changed,custom);
    require(decodeSessionRecord(saved,before.profile,broken).sameWorld(changed),"Saved caught facts reran a changed policy");
    std::cout<<"Caught prefix vectors, selected nested rules, scope, late rollback, typed limits and saved facts passed\n";
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t *argv[]) {
#else
int main(int argc,char *argv[]) {
#endif
    try {if(argc!=4)return 2;run(argv[1],argv[2],argv[3]);return 0;}
    catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
