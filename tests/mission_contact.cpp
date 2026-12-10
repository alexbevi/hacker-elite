// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "debug/log.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "game/world_schedule.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <fstream>
#include <algorithm>
#include <array>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
using Q = MissionContactQuestion;
using O = MissionContactOutcome;
void require(bool value,const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F action) { try { action(); } catch (const std::exception &) { return; } throw std::runtime_error("Expected Contact rejection"); }
void write(const fs::path &path,const std::vector<std::uint8_t> &bytes) {
    std::ofstream out(path,std::ios::binary); out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());
    out.close(); require(!out.fail(),"Cannot write Contact expectations");
}
void authenticate(GameSession &session,const ContentSet &content) {
    session.state()->bootComplete = true;
    auto route = session.prepareConnection({"127.0.0.1","128.185.0.8"},true,content); session.commitConnection(route);
    auto grant = session.prepareAuthentication("Agent","negotiation-private-key");
    require(grant.has_value(),"Contact fixture authentication failed"); session.commitAuthentication(*grant);
}
O begin(GameSession &session,const ContentSet &content) {
    auto start = session.prepareMissionContact(2,content); const auto result = start.outcome();
    session.commitMissionContact(start); return result;
}
O ask(GameSession &session,Q question) {
    auto change = session.prepareMissionContactQuestion(question); const auto result = change.outcome();
    session.commitMissionContact(change); return result;
}
void rules(const ContentSet &content,const IcuData &data,const fs::path &base,const fs::path &root,SessionMissionOffer offer) {
    MissionContactRule rule(content);
    require(rule.eligible(1,2,std::nullopt)==O::InsufficientRating && rule.eligible(2,2,std::nullopt)==O::Unsupported &&
                rule.eligible(2,2,"")==O::Eligible && rule.eligible(2,2,"None")==O::Eligible &&
                rule.eligible(2,2,"Convicted")==O::Eligible && rule.eligible(2,2,"None\r")==O::Eligible &&
                rule.eligible(2,2,"None\n")==O::CriminalRefusal && rule.eligible(3,2,"None\n")==O::Eligible,
            "Contact minimum/newline/unknown-record eligibility differs");
    require(rule.eligible(2,2,std::string(32768,'x'))==O::Eligible &&
                rule.eligible(2,2,std::string(32767,'x')+'\n')==O::CriminalRefusal,
            "Maximum-size raw record exceeded the default budget or lost a final newline");
    require(rule.eligible(0, 2, "None", 6, "PLAYER") == O::Denied &&
                rule.eligible(2, 2, "None", 6, "Other hacker") == O::Eligible &&
                rule.eligible(1, 2, "None", 6, "Other hacker") == O::InsufficientRating &&
                rule.eligible(2, 2, "None\n", 6, "Other hacker") == O::CriminalRefusal,
            "Trace Contact lost captured-culprit denial or ordinary rank/history policy");
    const auto vectors = Json::parse(Detail::readFile(root/"vectors.json",256*1024));
    for (const auto &v : vectors) {
        offer.acceptRating = v.at("acceptance").get<std::int32_t>(); offer.mission.payment = v.at("payment").get<std::int32_t>();
        offer.mission.paymentStatus = v.at("status").get<std::int32_t>();
        offer.mission.contactTerms->maximumPayment = v.at("maximum").get<std::int32_t>();
        const auto question = static_cast<Q>(v.at("question").get<int>());
        const auto result = rule.question(question,{offer,v.at("rank").get<unsigned>(),v.at("seed").get<std::uint32_t>(),101,0,{}});
        require(result.outcome==O::Answered && result.terms && result.terms->payment==v.at("expected_payment") &&
                    result.terms->status==v.at("expected_status") && result.randomSeed==v.at("expected_seed").get<std::uint32_t>() &&
                    result.terms->progress.moneyRequested==(question==Q::MoreMoney) &&
                    result.terms->progress.upfrontRequested==(question!=Q::MoreMoney),
                "Independent Contact probability/RNG/term vector differs");
    }
    offer.mission.payment=101; offer.mission.paymentStatus=0; offer.mission.difficulty=2;
    offer.mission.contactTerms=SessionMissionContact{111,{},{},{}};
    const MissionContactInput diagnosticInput{offer,3,12345,101,0,{}};
    const auto quiet = rule.question(Q::MoreMoney,diagnosticInput);
    Debug::configure({3,std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Mission)});
    const auto logged = rule.question(Q::MoreMoney,diagnosticInput);
    require(quiet.outcome==logged.outcome && quiet.replies==logged.replies && quiet.randomSeed==logged.randomSeed &&
                quiet.upfront==logged.upfront && quiet.paymentDescription==logged.paymentDescription &&
                quiet.terms && logged.terms && quiet.terms->payment==logged.terms->payment &&
                quiet.terms->status==logged.terms->status && quiet.terms->progress==logged.terms->progress,
            "Contact diagnostics changed selected replies, terms or RNG");
    require(rule.eligible(2,2,"negotiation-private-key\n")==O::CriminalRefusal,
            "Logged eligibility changed or exposed a private history");
    require(formatSessionText(content,"en",rule.question(Q::MoneyReason,{offer,10,12345,101,0,{}}).replies[0])==
                "No particular reason - it's a standard mission." &&
                formatSessionText(content,"en",rule.question(Q::Target,{offer,10,12345,101,0,{}}).replies[0])==
                "We'd rather not reveal that at this time.","Contact absent-information fallbacks differ");
    for (int difficulty=0;difficulty<=20;++difficulty) {
        offer.mission.difficulty=difficulty;
        const auto reply=rule.question(Q::Security,{offer,10,12345,101,0,{}});
        const std::array<std::string_view,6> captions{"The security will be non-existent.","The security will be low.",
            "There will be some defense in action.","We expect security to be high.","Security will be very tight.",
            "Security will be extremely high."};
        require(reply.replies.size()==(difficulty>=5 ? 2 : 1) && reply.randomSeed==12345 && !reply.terms &&
                    formatSessionText(content,"en",reply.replies.front())==captions[std::min(difficulty/2,5)],
                "Contact security bucket or RNG differs");
        if (difficulty>=5) require(formatSessionText(content,"en",reply.replies[1])==(difficulty>=7 ?
            "You will certainly encounter Proxy's or Firewalls." : "You may encounter Proxy servers or Firewalls."),
            "Contact proxy/firewall continuation differs");
    }
    offer.mission.difficulty=21;
    require(rule.question(Q::Security,{offer,10,12345,101,0,{}}).outcome==O::Unsupported,"Unknown security difficulty fabricated success");
    offer.mission.contactTerms->securityInformation=SessionText{"org.hackerelite.base:world.mail","org.hackerelite.base:mail.authored",{{"value",std::string{}}}};
    const auto empty=rule.question(Q::Security,{offer,10,12345,101,0,{}});
    require(empty.replies.size()==1 && formatSessionText(content,"en",empty.replies[0]).empty(),"Present empty answer used security fallback");
    offer.mission.contactTerms->moneyReason=offer.mission.contactTerms->securityInformation;
    offer.mission.contactTerms->targetInformation=offer.mission.contactTerms->securityInformation;
    for (const auto q : {Q::MoneyReason,Q::Target}) {
        const auto answer=rule.question(q,{offer,10,12345,101,0,{}});
        require(answer.replies.size()==1 && formatSessionText(content,"en",answer.replies[0]).empty(),"Owned information used a fallback");
    }
    const auto repeated=rule.question(Q::MoreMoney,{offer,10,12345,101,0,{true,false}});
    require(!repeated.terms && repeated.randomSeed==12345 &&
                formatSessionText(content,"en",repeated.replies[0])=="We've already agreed on the amount.","Repeated money request drew again");
    const auto shared=rule.question(Q::AllUpfront,{offer,10,12345,101,0,{false,true}});
    require(!shared.terms && shared.randomSeed==12345 &&
                formatSessionText(content,"en",shared.replies[0])=="We've already agreed on payment.","Upfront variants did not share their attempt");
    for (const auto name : {"custom","counter"}) {
        const auto selected=ContentSet::load({base,root/name},&data); MissionContactRule custom(selected);
        require(custom.eligible(0,10,std::nullopt)==O::Eligible,"Custom eligibility fell back");
        for (int repeat=0;repeat<2;++repeat) {
            const auto response=custom.question(Q::MoreMoney,{offer,0,12345,101,0,{}});
            require(response.terms && response.terms->payment==322 && response.randomSeed==12345 &&
                        formatSessionText(selected,"en",response.replies[0])=="Changed 322",
                    "Custom terms/text or fresh invocation changed");
        }
    }
    for (const auto name : {"late-error","module-host","bad-outcome","bad-status","double-terms","wrong-pay",
                           "double-pay","foreign-text","reply-limit","wrong-flow","budget"}) {
        const auto selected=ContentSet::load({base,root/name},&data); MissionContactRule failed(selected);
        const auto question=std::string_view(name)=="double-pay" ? Q::Agree : Q::MoreMoney;
        rejects([&] { (void)failed.question(question,{offer,10,12345,101,0,{}}); });
        require(!failed.checkActive(),"Failed Contact owner stayed active");
        rejects([&] { (void)failed.question(question,{offer,10,12345,101,0,{}}); });
    }
    for (const auto name : {"feature","signature","schema"}) rejects([&] {
        const auto selected=ContentSet::load({base,root/name},&data); MissionContactRule invalid(selected);
    });
}
void canonicalContacts(const ContentSet &content, const OnboardingProfile &profile,
                       const fs::path &root, const SessionState &initial) {
    struct Case {
        std::optional<std::string> history;
        bool record;
        std::string legacy;
        unsigned rank;
        O expected;
    };
    const std::vector<Case> cases{
        {"Canonical conviction\n", true, "None", 1, O::CriminalRefusal},
        {"", true, "Stale conviction\n", 1, O::Eligible},
        {{}, true, "None", 1, O::Unsupported},
        {{}, false, "None", 1, O::Unsupported},
        {"Canonical conviction\n", true, "None", 2, O::Eligible}};
    unsigned index = 0;
    for (const auto &test : cases) {
        auto state = initial;
        Test::addCompanyWorld(state);
        state.criminal = SessionCriminalDatabase{Test::companyInternal};
        state.companyWorld->computers[1].cypherDifficulty = 0;
        state.playerConvictions = test.legacy;state.uplinkRating = test.rank;
        if (test.record) {
            RecordFields fields{{"Name", profile.registration.name}};
            if (test.history) fields["Convictions"] = *test.history;
            state.companyWorld->computers[1].records.append(std::move(fields));
        }
        const auto directory = root / ("canonical-" + std::to_string(index++));
        fs::create_directory(directory);
        auto checkpoint = profile;checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
        OnboardingProfiles profiles(directory);
        require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
                "Cannot create canonical Contact checkpoint");
        const SessionStorage storage(directory);
        state.generation = 0;storage.save(state, content);
        const auto record = storage.load(profile, content)->record;
        GameSession game;auto opening = prepareSession(storage, content, profile, {});game.publish(opening, content);
        authenticate(game, content);
        auto contact = game.prepareMissionContact(2, content);
        require(contact.outcome() == test.expected && game.state()->playerConvictions == test.legacy &&
                    storage.load(profile, content)->record == record,
                "Live Contact used stale legacy history, invented canonical fields or rewrote storage");
        game.commitMissionContact(contact);
    }
}
void run(const IcuData &data,const fs::path &base,const fs::path &root,bool resume) {
    const auto content=ContentSet::load({base},&data);
    const auto custom=ContentSet::load({base,root/"custom"},&data);
    OnboardingProfile profile{{"Agent","negotiation-private-key"},{3,true},OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(content)};
    const SessionStorage storage(root/"profiles");
    if (resume) {
        const auto saved=storage.load(profile,custom); require(saved.has_value(),"Contact record missing");
        const auto expected=Detail::readFile(root/"expected",maxSessionRecordBytes);
        GameSession session; auto opening=prepareSession(storage,custom,profile,{}); session.publish(opening,custom);
        require(!session.missionContactId() && encodeSessionRecord(*session.state(),custom)==expected &&
                    storage.load(profile,custom)->record==saved->record,"Reload resumed chat or changed negotiated terms");
        authenticate(session,custom); require(begin(session,custom)==O::Eligible,"New selected Contact unavailable");
        ask(session,Q::MoreMoney); require(session.state()->missionBoard->offers.front().mission.payment==322,"Reload ignored selected custom negotiation");
        std::cout<<"Negotiated terms survived fresh process; attempts/chat retired and selected rule resumed\n"; return;
    }
    auto checkpoint=profile; checkpoint.stage=OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(root/"profiles");
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),"Cannot create negotiation checkpoint");
    const Image mask{594,315,std::vector<std::uint8_t>(594*315*4,255)};
    auto initial=createSession(content,profile,mask,SessionRandom(12345)); initial.generation=1; initial.bootComplete=true; initial.uplinkRating=10;
    auto offer=SessionMissionOffer{initial.missions.front(),initial.date,initial.missions.front().description,1,-1};
    offer.mission.id=2; offer.mission.payment=101; offer.mission.contactTerms=SessionMissionContact{111,{},{},{}};
    offer.mission.links={"128.185.0.4"};
    offer.mission.codes={{"128.185.0.4","NAME:'contact-test', CODE:'new-code'"}};
    auto other=offer; other.mission.id=3;
    initial.missionBoard->offers={offer,other}; initial.missionBoard->nextMissionId=4;
    std::erase(initial.links,"128.185.0.4");
    for (auto &host : initial.hosts) if (host.address=="128.185.0.4") host.display=0;
    initial=prepareWorldSchedule(content,initial,false);
    rules(content,data,base,root,offer);
    canonicalContacts(content,profile,root,initial);
    initial.generation=0;
    storage.save(initial,content);
    GameSession session;
    const auto reset=[&] {
        auto opening=prepareSession(storage,content,profile,{}); session.publish(opening,content);
        const auto generation=session.state()->generation;
        *session.state()=initial; session.state()->generation=generation; authenticate(session,content);
    };
    reset();
    {
        auto &mission = session.state()->missionBoard->offers.front().mission;
        mission.type = 7; mission.data.clear(); mission.displayFile.clear();
        mission.accountChange = AccountChangeObjective{{mission.target, INT32_MIN},
            {session.state()->account.bank, INT32_MAX}, 0, -1, 0};
        mission.paymentStatus = 2;
        const auto saved = encodeSessionRecord(*session.state(), content);
        auto admission = session.prepareMissionAdmission(2, content);
        require(admission.outcome() == MissionAdmissionOutcome::ContactRequired,
                "Typed account-change offer bypassed the selected Contact-required gate");
        session.commitMissionAdmission(admission);
        const auto captured = mission;
        const auto balance = session.state()->account.balance;
        require(begin(session, content) == O::Eligible && session.missionContactId() &&
                    encodeSessionRecord(*session.state(), content) == saved,
                "Typed account-change Contact opening changed the offer or granted early effects");
        require(ask(session, Q::Agree) == O::Agreed && !session.missionContactId() &&
                    session.state()->account.balance == balance + captured.payment &&
                    std::ranges::find(session.state()->missions, captured) != session.state()->missions.end() &&
                    std::ranges::find(session.state()->links, captured.links.front()) != session.state()->links.end() &&
                    std::ranges::find(session.state()->codes, captured.codes.front()) != session.state()->codes.end(),
                "Typed account-change agreement lost its objective, full advance or grants");
    }
    reset();
    {
        auto &mission=session.state()->missionBoard->offers.front().mission;
        mission.type=20;mission.data.clear();mission.displayFile.clear();
        mission.fine=FineObjective{{mission.target,INT32_MIN},"Captured payer",INT32_MIN,1,mission.description};
        const auto saved=encodeSessionRecord(*session.state(),content);
        auto admission=session.prepareMissionAdmission(2,content);
        require(admission.outcome()==MissionAdmissionOutcome::Unsupported,"Stored fine enabled automatic admission");
        session.commitMissionAdmission(admission);
        require(begin(session,content)==O::Unsupported&&!session.missionContactId()&&
            encodeSessionRecord(*session.state(),content)==saved,"Stored fine enabled Contact, payment or credential grants");
    }
    for (const auto objective : {0,1,2}) {
        reset();
        const auto kind = objective == 2 ? 2 : 1;
        auto &mission = session.state()->missionBoard->offers.front().mission;
        mission.type = kind; mission.data = "ALL";
        const bool knownTheft = objective == 1;
        if (knownTheft) mission.allFileTheft = AllFileTheftObjective{session.state()->account.bank,2,10,"SOFTWARE"};
        session.state()->missionBoard->offers.front().acceptRating=0;
        const auto contact = session.prepareMissionContact(2,content);
        require(contact.outcome() == (kind == 2 || knownTheft ? O::Eligible : O::Unsupported),
            "ALL Contact did not distinguish executable objectives from unknown theft history");
        auto admission = session.prepareMissionAdmission(2,content);
        require(admission.outcome() == (kind == 2 || knownTheft ? MissionAdmissionOutcome::Accepted : MissionAdmissionOutcome::Unsupported),
            "ALL admission did not distinguish executable objectives from unknown theft history");
        if(kind==2 || knownTheft) {
            const auto captured=mission;
            session.commitMissionAdmission(admission);
            require(std::ranges::any_of(session.state()->missions,[&](const auto &assigned) {
                return assigned==captured;
            }),"ALL automatic admission did not publish its captured assignment");
        }
    }
    reset(); const auto original=encodeSessionRecord(*session.state(),content);
    { auto dropped=session.prepareMissionContact(2,content); require(dropped.outcome()==O::Eligible,"Native Contact start failed"); }
    require(!session.missionContactId() && encodeSessionRecord(*session.state(),content)==original,"Dropped start changed live state");
    session.state()->playerConvictions.reset();
    require(begin(session,content)==O::Unsupported && !session.missionContactId(),"Unknown convictions were treated as clean");
    session.state()->playerConvictions="None"; session.state()->missionBoard->offers.front().mission.contactTerms.reset();
    require(begin(session,content)==O::Unsupported && !session.missionContactId(),"Unknown terms were invented");
    reset();
    require(begin(session,content)==O::Eligible,"Contact did not start");
    { auto dropped=session.prepareMissionContactQuestion(Q::MoreMoney); require(dropped.state().missionBoard->offers.front().mission.payment==111,"Money candidate missing"); }
    require(encodeSessionRecord(*session.state(),content)==original,"Dropped question changed terms, RNG or flags");
    auto money=session.prepareMissionContactQuestion(Q::MoreMoney);
    auto duplicate=session.prepareMissionContactQuestion(Q::MoreMoney);
    const auto *retainedBank=&*session.state()->findHost("128.185.0.4")->files;
    session.save(storage,content); session.commitMissionContact(money);
    rejects([&] {session.commitMissionContact(duplicate);});
    require(session.state()->missionBoard->offers.front().mission.payment==111 &&
                &*session.state()->findHost("128.185.0.4")->files==retainedBank &&
                session.state()->missionBoard->offers.front().publicDetails==initial.missionBoard->offers.front().publicDetails,
            "Negotiated payment did not publish or rewrote stored public details");
    ask(session,Q::HalfUpfront); ask(session,Q::AllUpfront);
    require(session.state()->missionBoard->offers.front().mission.paymentStatus==1,"Shared attempt flag allowed second upfront negotiation");
    ask(session,Q::Refuse);
    require(!session.missionContactId() && session.state()->missionBoard->offers.front().mission.payment==101 &&
                session.state()->missionBoard->offers.front().mission.paymentStatus==0,"Explicit refusal did not restore opening terms");
    reset(); begin(session,content); ask(session,Q::AllUpfront); session.interruptMissionContact(); begin(session,content); ask(session,Q::HalfUpfront);
    require(session.state()->missionBoard->offers.front().mission.paymentStatus==1,"Reopened chat did not reset attempts or permit status replacement");
    session.interruptMissionContact(); require(session.state()->missionBoard->offers.front().mission.paymentStatus==1,"Interruption restored terms");
    reset(); session.state()->uplinkRating=1; session.state()->playerConvictions="None\n";
    require(begin(session,content)==O::CriminalRefusal,"Criminal refusal did not open its restricted conversation");
    rejects([&] {(void)session.prepareMissionContactQuestion(Q::Agree);}); ask(session,Q::Refuse);
    for (int status : {1,2}) {
        reset(); session.state()->uplinkRating=1; session.state()->missionBoard->offers.front().mission.paymentStatus=status;
        session.state()->missionBoard->offers.front().acceptRating=status==1 ? 20 : -1;
        begin(session,content); auto agree=session.prepareMissionContactQuestion(Q::Agree); auto twice=session.prepareMissionContactQuestion(Q::Agree);
        require(agree.outcome()==O::Agreed,"Contact repeated automatic-Accept rank/contact-only gate"); session.commitMissionContact(agree);
        rejects([&] {session.commitMissionContact(twice);});
        const auto &after=*session.state();
        require(!session.missionContactId() && after.missions.back().id==2 && after.missionBoard->offers.size()==1 &&
                    after.missionBoard->offers[0].mission.id==3 && after.missionBoard->nextMissionId==4 &&
                    after.account.balance==initial.account.balance+(status==1 ? 50 : 101) && after.findHost("128.185.0.4")->display==1 &&
                    std::ranges::find(after.codes,offer.mission.codes.front())!=after.codes.end(),
                "Contact agreement lost identity, other offers, grants or signed upfront payment");
        auto submitted=after; const auto claim=formatSessionText(content,"en",after.missions.back().description);
        submitted.mail->pending.push_back({submitted.mail->nextQueueId++,submitted.date,"PLAYER","internal@Uplink.net",
            {"internal@Uplink.net","Reply",claim,FileData{"Uplink test data",1,6},{{2,claim}}}});
        SessionMail mail(content); const auto completed=mail.prepare(submitted);
        require(completed.completed==1 && completed.state.account.balance==initial.account.balance+(status==1 ? 100 : 101),
                "Contact completion duplicated upfront payment or changed native odd-half behavior");
    }
    reset(); begin(session,content); auto stale=session.prepareMissionContactQuestion(Q::MoreMoney); ++session.state()->date;
    rejects([&] {session.commitMissionContact(stale);});
    reset();
    {
        const auto before = *session.state();
        auto starting = session.prepareMissionContact(2, content);
        session.save(storage, content);
        session.commitMissionContact(starting);
        auto answer = session.prepareMissionContactQuestion(Q::Security);
        auto competing = session.prepareMissionContactQuestion(Q::Security);
        session.save(storage, content);
        const auto generation = session.state()->generation;
        require(answer.outcome() == O::Answered && answer.state().sameWorld(before),
                "An information reply prepared a world change");
        session.commitMissionContact(answer);
        require(session.state()->sameWorld(before) && session.state()->generation == generation,
                "A read-only Contact reply changed the world or rewound the save generation");
        rejects([&] { session.commitMissionContact(competing); });
    }
    reset(); begin(session,content); auto interrupted=session.prepareMissionContactQuestion(Q::MoreMoney); session.interruptMissionContact(); begin(session,content);
    rejects([&] {session.commitMissionContact(interrupted);});
    session.state()->missionBoard->offers.erase(session.state()->missionBoard->offers.begin());
    const auto removed=encodeSessionRecord(*session.state(),content);
    require(ask(session,Q::MoreMoney)==O::Unavailable && encodeSessionRecord(*session.state(),content)==removed,"Removed offer changed RNG or another job");
    require(ask(session,Q::Refuse)==O::Refused && !session.missionContactId(),"Removed offer prevented safe refusal");
    reset(); begin(session,content); auto unauthorized=session.prepareMissionContactQuestion(Q::MoreMoney);
    auto disconnect=session.prepareConnection({"127.0.0.1"},false,content); session.commitConnection(disconnect);
    require(!session.missionContactId(),"Disconnect retained chat"); rejects([&] {session.commitMissionContact(unauthorized);});
    reset();
    auto cancelled=std::make_shared<std::atomic_bool>(false);
    auto cancelledStart=session.prepareMissionContact(2,content,cancelled); cancelled->store(true);
    rejects([&] {session.commitMissionContact(cancelledStart);});
    require(!session.missionContactId(),"Cancelled start installed a conversation");
    cancelled=std::make_shared<std::atomic_bool>(false);
    auto cancellableStart=session.prepareMissionContact(2,content,cancelled); session.commitMissionContact(cancellableStart);
    auto cancelledQuestion=session.prepareMissionContactQuestion(Q::MoreMoney);
    const auto beforeCancel=encodeSessionRecord(*session.state(),content); cancelled->store(true);
    rejects([&] {session.commitMissionContact(cancelledQuestion);});
    require(encodeSessionRecord(*session.state(),content)==beforeCancel,"Cancelled question published terms or RNG");
    reset(); begin(session,content); session.state()->missionBoard->offers.front().mission.paymentStatus=1;
    while(session.state()->account.logs.size()<SessionAccountLogBank::maxSlots)
        session.state()->account.logs.append({initial.date,"unknown",profile.registration.name,1,0,
            {std::string(missionContactTarget),"org.hackerelite.base:mail.payment.description",{}}});
    const auto full=encodeSessionRecord(*session.state(),content);
    rejects([&] {(void)session.prepareMissionContactQuestion(Q::Agree);});
    require(encodeSessionRecord(*session.state(),content)==full,"Failed account preflight changed live world");
    session.state()->account.logs=initial.account.logs; require(ask(session,Q::Agree)==O::Agreed,"Repair did not permit explicit retry");
    const auto customAgreement=ContentSet::load({base,root/"custom-agreement"},&data);
    auto changedOpening=prepareSession(storage,customAgreement,profile,{}); session.publish(changedOpening,customAgreement);
    const auto customGeneration=session.state()->generation;
    *session.state()=initial; session.state()->generation=customGeneration; authenticate(session,customAgreement); begin(session,customAgreement);
    ask(session,Q::MoreMoney); ask(session,Q::Agree);
    require(session.state()->missions.back().payment==322 && session.state()->account.balance==initial.account.balance+17,
            "Custom Contact agreement used default terms or upfront payment");
    const auto failing=ContentSet::load({base,root/"late-error"},&data);
    auto failedOpening=prepareSession(storage,failing,profile,{}); session.publish(failedOpening,failing);
    const auto failedGeneration=session.state()->generation;
    *session.state()=initial; session.state()->generation=failedGeneration; authenticate(session,failing); begin(session,failing);
    const auto beforeFailure=encodeSessionRecord(*session.state(),failing);
    rejects([&] {(void)session.prepareMissionContactQuestion(Q::MoreMoney);});
    rejects([&] {(void)session.prepareMissionContactQuestion(Q::MoreMoney);});
    require(encodeSessionRecord(*session.state(),failing)==beforeFailure,"Failed live Contact retried policy or published effects");
    reset(); begin(session,content); ask(session,Q::MoreMoney); ask(session,Q::AllUpfront);
    auto disconnectSaved=session.prepareConnection({"127.0.0.1"},false,content); session.commitConnection(disconnectSaved);
    session.save(storage,content); write(root/"expected",encodeSessionRecord(*session.state(),content));
    std::cout<<"Contact native/custom rules, conditional RNG, rollback, assignment, refusal and interruption passed\n";
}
}
int main(int argc,char **argv) {
    if (argc!=5) return 2;
    try { const IcuData data{fs::path(argv[1])}; run(data,argv[2],argv[3],std::string_view(argv[4])=="resume"); return 0; }
    catch (const std::exception &error) {std::cerr<<"Contact: "<<error.what()<<'\n';return 1;}
}
