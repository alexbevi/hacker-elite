// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "financial_world_fixture.h"
#include "game/fine_generation.h"
#include "game/game_session.h"
#include "game/mail_rule.h"
#include "game/session_mail.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
constexpr auto offence = "Captured offence é {bank} 'quoted' %s";
SessionText offenceText() { return {std::string(mailRuleTarget), "hacker-elite:mail.authored", {{"value", std::string(offence)}}}; }
std::optional<std::string> field(const Json &value, const char *key) {
    return value.contains(key) && !value[key].is_null() ? std::optional(value[key].get<std::string>()) : std::nullopt;
}
void sessionChecks(const ContentSet &content, const fs::path &root) {
    const auto world = [&] {
        OnboardingProfile profile{{"Agent", "fine-private-marker"},{3,true},
            OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
        auto state=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addFinancialWorld(state);state.missionBoard=SessionMissionBoard{2,{}};
        state.financial->playerAccounts=std::vector{FinancialAccountReference{state.account.bank,std::int32_t(state.account.number)}};
        state=prepareMailState(content,state);state.generation=1;
        auto fine=generateFine(content,state,{PlayerActor{},"Fixture Company",500,1,offenceText()});
        fine.mission.target=Test::companyInternal;fine.mission.fine->destination={Test::companyInternal,50};
        fine.mission.details.arguments["bank"]=std::string("Fixture Internal");
        fine.mission.details.arguments["address"]=std::string(Test::companyInternal);
        fine.mission.details.arguments["account"]=std::int64_t(50);
        state.missions={std::move(fine.mission)};++state.missionBoard->nextMissionId;state.randomSeed=fine.randomSeed;
        return state;
    };
    const auto evidence = [&](SessionState &state, int kind) {
        auto &bank=state.financial->banks.front().accounts;auto values=bank.entries();
        auto &owned=std::get<OwnedFinancialAccount>(values.front().value);
        AccessLog paid{UINT32_MAX,"irrelevant","Different owner",7,99,{std::nullopt,std::string("500"),std::string("Agent")}};
        auto wrong=paid;wrong.data[1]="250";
        auto malformed=paid;malformed.data[2].reset();
        if(kind==0)owned.logs=AccessLogBank::restore({{{},paid},{{},malformed}});
        if(kind==1)owned.logs=AccessLogBank::restore({{paid,wrong}});
        if(kind==2)owned.logs=AccessLogBank::restore({{{},{}}});
        if(kind==3)owned.logs=AccessLogBank::restore({{{},malformed},{{},paid}});
        bank=FinancialBank::restore(std::move(values),bank.previousNumber());
    };
    const auto queued = [&](SessionState state) {
        SessionMail mail(content);const auto &mission=state.missions.front();
        auto admitted=mail.prepareSend(state,{mission.contact,"Ignored subject",
            "Confirm\n"+formatSessionText(content,"en",mission.description),{},{}},"en");
        require(admitted.outcome==MailAdmission::Queued,"Fine confirmation did not use queued mail");
        return admitted.state;
    };
    for(int kind=0;kind<10;++kind) {
        auto state=world();evidence(state,std::min(kind,3));
        if(kind==4) {
            auto &mission=state.missions.front();mission.target=state.account.bank;
            mission.fine->destination={state.account.bank,std::int32_t(state.account.number)};
            state.account.logs.append({state.date,"unknown","Agent",1,0,
                {std::string(mailRuleTarget),"hacker-elite:mail.authored",{{"value",std::string("500 Agent incoming transfer")}}}});
        }
        if(kind>=6) {
            auto &mission=state.missions.front();mission.target=state.account.bank;
            mission.fine->destination={state.account.bank,std::int32_t(state.account.number)};
            AccessLog paid{state.date,"captured-source","Ignored actor",7,-1,
                {std::string("77.8.9.12 700"),std::string("500"),std::string("Agent")}};
            auto original=paid;if(kind==7)original.data[1]="250";
            if(kind==9)original.data[2].reset();
            state.account.logs=SessionAccountLogBank::restore({
                {kind==8?std::nullopt:std::optional(SessionAccountLogValue(paid)),SessionAccountLogValue(original)}});
        }
        if(kind==5) {
            state.missions.front().fine->destination.number=-999;
            state.missions.front().details.arguments["account"]=std::int64_t(-999);
        }
        state=queued(std::move(state));const auto before=encodeSessionRecord(state,content);
        SessionMail mail(content);
        if(kind==3||kind==5||kind==9) {
            bool rejected=false;try{(void)mail.prepare(state);}catch(const std::exception &){rejected=true;}
            require(rejected&&!mail.active()&&encodeSessionRecord(state,content)==before,"Malformed fine admitted partial mail/state");
            continue;
        }
        const auto result=mail.prepare(state);const bool paid=kind==0||kind==6||kind==8;
        require(result.completed==(paid?1U:0U)&&result.state.missions.size()==(paid?0U:1U)&&
            result.state.mail->pending.empty()&&result.state.messages.size()==state.messages.size()+1&&
            result.state.account==state.account&&result.state.financial==state.financial&&result.state.links==state.links&&
            result.state.randomSeed==state.randomSeed&&result.state.worldSchedule==state.worldSchedule&&
            result.state.uplinkRating==state.uplinkRating&&result.state.neuromancerRating==state.neuromancerRating&&
            result.state.mail->uplinkScore==state.mail->uplinkScore&&result.state.mail->neuromancerScore==state.mail->neuromancerScore,
            "Fine reply changed ordinary rewards, logs, evidence, clock or RNG");
        const auto &reply=result.state.messages.back();
        require(formatSessionText(content,"en",reply.subject)==(paid?"Fine paid":"Outstanding fine still not paid")&&
            reply.sender==state.missions.front().contact&&reply.to=="PLAYER","Fine reply lost sender/recipient or subject");
        const auto restored=decodeSessionRecord(before,state.profile,content);
        SessionMail resumed(content);
        require(resumed.prepare(restored).state.sameWorld(result.state)&&encodeSessionRecord(state,content)==before,
            "Saved queued fine changed confirmation or its input snapshot");
    }
    auto state=world();evidence(state,0);
    auto second=state.missions.front();second.id=state.missionBoard->nextMissionId++;
    state.missions.push_back(second);state=queued(std::move(state));
    SessionMail mail(content);const auto first=mail.prepare(state);
    require(first.completed==1&&first.state.missions.size()==1&&first.state.missions.front().id==second.id,
        "Fine removal changed native compaction/index advancement");
    const auto next=queued(first.state);SessionMail again(content);const auto last=again.prepare(next);
    require(last.completed==1&&last.state.missions.empty()&&last.state.financial==state.financial,
        "Fine confirmation consumed its receipt or failed to reuse it");

    for (const bool paid : {true, false}) {
        auto pending = world();
        evidence(pending, paid ? 0 : 2);
        const auto expiry = pending.missions.front().fine->dueDate;
        pending.date = expiry + 1;
        pending.worldNextUpdate = expiry;
        pending.bootComplete = true;
        pending.gateway.instanceId = 1;
        pending.generation = 0;
        pending.worldSchedule.emplace();
        pending.loanInterestNext = expiry + 172800;
        pending.worldSchedule->insertPack(*pending.loanInterestNext, Test::basePackEvent("loan-interest"));
        pending.worldSchedule->missionDueEnabled = true;
        pending.worldSchedule->insertPack(expiry, Test::basePackEvent("mission-due-check"));
        pending = queued(std::move(pending));

        const auto directory = root / (paid ? "paid-on-expiry-tick" : "unpaid-on-expiry-tick");
        fs::create_directories(directory);
        const OnboardingProfiles profiles(directory);
        auto checkpoint = pending.profile;
        checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Could not create saved confirmation fixture");
        const SessionStorage storage(directory);
        storage.save(pending, content);
        auto opening = prepareSession(storage, content, pending.profile, {});
        GameSession game;
        require(game.publish(opening, content).origin == SessionOrigin::Restored,
                "Confirmation and expiry did not start from the saved world");
        const auto before = *game.state();
        require(std::ranges::count_if(before.worldSchedule->events, [&](const auto &event) {
                    return event.date < before.date;
                }) == 1, "The expiry fixture should have one due callback");
        auto change = game.prepareWorldUpdate();
        game.commitSecurity(change);
        const auto &after = *game.state();
        require(after.missions.empty() && after.mail->pending.empty() &&
                    after.messages.size() == before.messages.size() + 1 &&
                    after.account == before.account && after.financial == before.financial,
                "Confirmation and expiry did not publish together without a bank change");
        require(formatSessionText(content, "en", after.messages.back().subject) ==
                    (paid ? "Fine paid" : "Outstanding fine still not paid"),
                "Expiry removed the fine before its queued confirmation");
        std::vector<WorldEvent> events;
        std::ranges::copy_if(after.worldSchedule->events, std::back_inserter(events), [&](const auto &event) {
            return event.sequence >= before.worldSchedule->nextSequence;
        });
        require(events.size() == (paid ? 1u : 3u), "Confirmation did not control expiry's legal requests");
        const auto &daily = events.back();
        require(isStatelessPackEvent(daily, "hacker-elite", "mission-due-check") && daily.date == expiry + 86400,
                "Confirmation changed the daily check recurrence");
        if (!paid) {
            require(isGatewaySeizureWarningEvent(events[0]) &&
                        events[0].date == before.date + 178 * 60 &&
                        Test::matchesScheduledEvent(WorldEventKind::GatewaySeizure)(events[1]) &&
                        events[1].date == before.date + 180 * 60,
                    "Unpaid confirmation did not leave the warning and seizure in order");
        }
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, pending.profile, {});
        require(reopened.state()->sameWorld(*game.state()), "Reopen changed the settled fine and its events");
    }
}
Json run(const ContentSet &content,const fs::path &root) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        unsigned reads=0,counts=0;std::vector<std::size_t> owners,sourceCalls;
        FineObjective objective{{"10.20.30.41",50},test.value("payer",std::string("Agent")),test.value("amount",500),1,offenceText()};
        FinePaymentSource source{
            [&](const FinancialAccountReference &) -> std::optional<AccessLogBank> {
                ++reads;if(test.value("throw_receipts",false))throw std::runtime_error("fine-private-marker");
                if(test["receipts"].is_null())return {};
                std::vector<AccessLogPair> result;
                for(const auto &row:test["receipts"])
                    if(row.is_null())result.emplace_back();
                    else result.push_back({{}, AccessLog{1,"","",row.value("type",7),0,{std::nullopt,field(row,"amount"),field(row,"payer")}}});
                return AccessLogBank::restore(std::move(result));
            },
            [&]() -> std::optional<std::string> { return test.value("player",std::string("Agent")); },
            [&]() -> std::optional<std::size_t> {++counts;return test["links"].is_null()?std::nullopt:std::optional(test["links"].size());},
            [&](std::size_t index) -> FinePaymentOwner {
                owners.push_back(index);if(test.value("throw_owner",-1)==int(index))throw std::runtime_error("fine-private-marker");
                return test["links"][index].is_null()?FinePaymentOwner{FinePaymentOwner::State::Missing,{}}:
                    FinePaymentOwner{FinePaymentOwner::State::Known,test["links"][index].get<std::string>()};
            }};
        auto cancellation=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        std::unique_ptr<MailRule> mail;Json actual;
        try {
            if(test.value("mail",false)) {
                MailInput input;input.agent="Agent";input.date=12345;input.balance=3000;input.ratings={17,-5,4,5,6};
                const auto contact=std::string("internal@Fixture Company.net"),claim=std::string("Captured fine description");
                input.submission={test.value("sender",std::string("PLAYER")),test.value("mailbox",contact),
                    {contact,"Ignored subject",test.value("body",std::string("Confirm\n")+claim),{},{}}};
                const int total=test.value("late_unsupported",false)?3:test.value("duplicate",false)?2:1;
                for(int i=1;i<=total;++i) {
                    SessionMission mission;mission.id=i;mission.type=20;mission.difficulty=999;mission.payment=2000;mission.paymentStatus=1;
                    mission.contact=contact;mission.employer={std::string(fineGenerationTarget),"hacker-elite:world.company.name",{{"company",std::string("Fixture Company")}}};
                    mission.fine=objective;mission.links={"10.20.30.40"};
                    MailMission facts;facts.mission=mission;facts.targetableLinks=mission.links;
                    facts.fineSource=[&,i] {sourceCalls.push_back(i);auto result=source;
                        if(test.value("late_unsupported",false)&&i==3)result.destinationLogs=[](const FinancialAccountReference &) -> std::optional<AccessLogBank>{return {};};
                        return result;};
                    input.missions.push_back(std::move(facts));
                    if(!test.value("no_claim",false))input.submission.draft.claims.push_back({std::uint32_t(i),claim});
                }
                mail=std::make_unique<MailRule>(content,cancellation);const auto result=mail->process(MailEvent::Recipient,input);
                actual={{"outcome",!result?"unsupported":result->responses.empty()?"skipped":result->completed.empty()?"unpaid":"paid"},
                    {"active",mail->checkActive()}};
                if(result) {
                    require(result->balance==input.balance&&result->ratings==input.ratings&&result->logs.empty()&&result->hidden.empty()&&result->failed.empty(),
                        "Fine confirmation used ordinary award or failure effects");
                    actual["completed"]=result->completed;actual["messages"]=Json::array();
                    for(const auto &reply:result->responses)actual["messages"].push_back({{"sender",reply.sender},
                        {"subject",formatMailText(content,"en",reply.subject)},{"body",formatMailText(content,"en",reply.body)}});
                }
            } else {
                constexpr std::array outcomes{"paid","unpaid","unsupported"};
                const auto result=evaluateFinePayment(content,objective,source,cancellation);
                actual={{"outcome",outcomes[static_cast<unsigned>(result)]}};
                const auto beforeReads=reads,beforeCounts=counts;const auto beforeOwners=owners;
                reads=counts=0;owners.clear();
                Debug::configure({3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)});
                const auto logged=evaluateFinePayment(content,objective,source,cancellation);Debug::configure({});
                require(logged==result&&reads==beforeReads&&counts==beforeCounts&&owners==beforeOwners,
                    "Diagnostics changed receipt/fallback evaluation or source reads");
            }
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("fine-private-marker")==std::string_view::npos,"Private fine error escaped");
            actual={{"error",true},{"failure",int(error.reason)}};
            if(mail)actual["active"]=mail->checkActive();
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("fine-private-marker")==std::string_view::npos,"Private source error escaped");
            actual={{"error",true}};if(mail)actual["active"]=mail->checkActive();
        }
        actual["reads"]=reads;actual["counts"]=counts;actual["owners"]=owners;actual["sources"]=sourceCalls;output.push_back(std::move(actual));
    }
    return output;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");const IcuData data{fs::path(argv[1])};
        std::vector<fs::path> packs{fs::path(argv[2])};if(argc==5)packs.emplace_back(argv[4]);
        const auto content=ContentSet::load(packs,&data);const auto results=run(content,fs::path(argv[3]));
        if(argc==4)sessionChecks(content,fs::path(argv[3]));
        std::cout<<results.dump()<<'\n';return 0;
    } catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
