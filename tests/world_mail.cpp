// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mail_rule.h"
#include "game/session_account.h"
#include "mail_rule_fixture.h"
#include "game/world_security.h"
#include <array>
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace HackerElite;
void require(bool ok, const char *why) {
    if (!ok) throw std::runtime_error(why);
}
template <class F>
void rejects(F operation, std::string_view part = {}, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        const std::string_view text(why.what());
        require(text.find("mail-private-marker") == text.npos, "Provider diagnostic leaked private mail");
        require(text.find(part) != text.npos, "Unexpected mail rejection");
        return;
    }
    throw std::runtime_error("Expected mail rejection at line " + std::to_string(at.line()));
}
MailInput input(const ContentSet &content, MailRatings ratings) {
    MailInput in;
    Test::bindMailArithmetic(in);
    in.agent = "O'Connor{agent}%s";
    in.date = 1251392400;
    in.balance = 3000;
    in.ratings = ratings;
    SessionMission mission;
    mission.id = 1;
    mission.type = 1;
    mission.difficulty = 1;
    mission.contact = "internal@Uplink.net";
    mission.data = "Uplink test data";
    mission.employer = {"hacker-elite:session.initialize", "hacker-elite:session.owner.uplink", {}};
    mission.description = {
        "hacker-elite:session.initialize", "hacker-elite:session.mission.test.description", {}};
    mission.links = {"128.185.0.4"};
    const auto description = formatSessionText(content, "en", mission.description);
    in.missions.push_back({mission, {}, {}, {}});
    in.submission = {
        "PLAYER",
        mission.contact,
        {mission.contact, "Mission completed", "Claim\n" + description, FileData{mission.data, 1, 6, 0, 0, 1, 0},
         {{mission.id, description}}}};
    return in;
}
std::string body(const ContentSet &content, const MailResponse &response, std::string_view locale = "en") {
    return formatMailText(content, locale, response.body);
}
void deletionClaims(const ContentSet &content, const IcuData &icu, const std::filesystem::path &base,
                    const std::filesystem::path &root) {
    auto in = input(content, {35, 27, 5, 5, 10});
    auto &mission = in.missions.front().mission;
    mission.type = 2;
    mission.difficulty = 2;
    mission.payment = 101;
    in.submission.draft.attachment.reset();
    in.missions.front().targetFilePresent = true;
    MailRule rule(content);
    const auto incomplete = rule.process(MailEvent::Recipient, in);
    require(incomplete && incomplete->completed.empty() && incomplete->logs.empty() &&
                incomplete->balance == in.balance && incomplete->ratings == in.ratings &&
                incomplete->responses.size() == 1 && body(content, incomplete->responses.front()) ==
                    "According to our sources, the file has not yet been deleted.\n\n"
                    "THIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.",
            "Present deletion target completed, changed ratings or lost the retry response");
    in.missions.front().targetFilePresent = false;
    const auto complete = rule.process(MailEvent::Recipient, in);
    require(complete && complete->completed == std::vector<std::uint32_t>{1} &&
                complete->balance == 3101 && complete->logs.size() == 1 &&
                complete->ratings == MailRatings{37, 32, 5, 6, 10} && complete->responses.size() == 2 &&
                body(content, complete->responses.back()).find("Your rating is now Aggressive.") != std::string::npos,
            "Absent named file without attachment lost its payment or +5 Neuromancer rank change");
    struct Score { std::int32_t before, after; std::uint32_t rank; };
    for (const auto row : std::array{Score{INT32_MIN, INT32_MIN + 5, 0}, Score{-1025, -1020, 0},
             Score{-1024, -1019, 0}, Score{-37, -32, 3}, Score{-32, -27, 3}, Score{-21, -16, 4},
             Score{-16, -11, 4}, Score{-5, 0, 5}, Score{0, 5, 5}, Score{59, 64, 7}, Score{251, 256, 8},
             Score{1019, 1024, 9}, Score{2043, 2048, 10}, Score{INT32_MAX, INT32_MIN + 4, 0}}) {
        in.ratings.neuromancerScore = row.before;
        const auto result = rule.process(MailEvent::Recipient, in);
        require(result && result->ratings.neuromancerScore == row.after && result->ratings.neuromancer == row.rank,
                "Deletion Neuromancer score/rank was clamped or did not wrap at signed 32 bits");
    }
    in.ratings = {35, 27, 5, 5, 10};
    for (const auto status : {0, 1, 2})
        for (const auto payment : {-3, 0, 101}) {
            mission.payment = payment; mission.paymentStatus = status;
            const auto result = rule.process(MailEvent::Recipient, in);
            require(result && result->balance == 3000 + (status == 0 ? payment : status == 1 ? payment / 2 : 0) &&
                        result->logs.size() == (status == 2 ? 0u : 1u) && result->ratings.neuromancerScore == 32,
                    "Deletion full/half/already-paid handling differs");
        }
    const auto rewardContent = ContentSet::load({base, root / "deletion-reward"}, &icu);
    MailRule reward(rewardContent);
    require(reward.process(MailEvent::Recipient, in)->ratings.neuromancerScore == 44,
            "Selected reward policy was replaced by a C++ deletion score");
    in.missions.front().targetFilePresent.reset();
    require(!rule.process(MailEvent::Recipient, in) && rule.checkActive(),
            "Unknown target bank became an empty bank or retired a healthy rule");
    in.missions.front().targetFilePresent = false;
    mission.data = "ALL";
    in.completion = [](const MailEvaluation &evaluation, const SessionMission &, MailCompletionEffect effect) {
        require(effect == MailCompletionEffect::Consequence, "ALL deletion must request its file consequence");
        return evaluation.balance;
    };
    require(!rule.process(MailEvent::Recipient, in), "ALL completed without a news mechanism");
    in.missions.front().targetKnown = true;
    in.news.emplace();
    in.missions.front().targetFilePresent.reset();
    auto awaiting = rule.process(MailEvent::Recipient, in);
    require(awaiting && awaiting->completed.empty() && awaiting->balance == in.balance &&
        body(content, awaiting->responses.front()) == "We have not heard word yet that the damage has been done.\n\n"
            "THIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.", "ALL inferred destruction from unavailable files");
    for (const auto type : {1, 3, 4, 6, -3}) {
        in.news = std::vector<MissionNews>{{type, mission.target + "other"}, {type, mission.target}};
        const auto result = rule.process(MailEvent::Recipient, in);
        require(result && (result->completed.size() == (type == 3 || type == 6 ? 1u : 0u)),
            "ALL deletion did not use the native news type and exact address");
    }
    in.news=std::vector<MissionNews>(4096,{3,"other-address"});
    in.news->back()={6,mission.target};
    require(rule.process(MailEvent::Recipient,in)->completed==std::vector<std::uint32_t>{1},
        "ALL predicate could not scan the full supported news history");
    in.missions.front().targetKnown = false;
    require(!rule.process(MailEvent::Recipient, in), "ALL completed with an unavailable canonical target");
    in.news.reset();
    mission.data = "Uplink test data";
    auto &draft = in.submission.draft;
    const auto claim = draft.claims.front();
    FileDeleteMissionRule query(content);
    for (const auto recipient : {"internal@uplink.net", "internal@Uplink.net "}) {
        draft.to = recipient;
        require(query.evaluate(mission, draft, claim, false) == FileDeleteMissionOutcome::Unmatched,
                "Deletion contact identity was folded or trimmed");
    }
    draft.to = mission.contact;
    draft.body = "Other description";
    require(query.evaluate(mission, draft, claim, false) == FileDeleteMissionOutcome::Unmatched,
            "Deletion accepted a missing claim description");
    draft.body = "Prefix café é {value}%s suffix";
    require(query.evaluate(mission, draft, {mission.id, "café é {value}%s"}, false) ==
                FileDeleteMissionOutcome::Completed &&
                query.evaluate(mission, draft, {mission.id, "café é {value}%s"}, false) ==
                FileDeleteMissionOutcome::Unmatched,
            "Deletion matching lost exact UTF-8 bytes or literal substring semantics");
    rejects([&] { query.evaluate(mission, draft, {0, ""}, false); });
    require(query.checkActive(), "Invalid deletion caller retired a healthy rule");
    const auto custom = ContentSet::load({base, root / "deletion-custom"}, &icu);
    FileDeleteMissionRule replacement(custom);
    require(replacement.evaluate(mission, draft, claim, true) == FileDeleteMissionOutcome::Completed &&
                replacement.evaluate(mission, draft, claim, false) == FileDeleteMissionOutcome::Rejected,
            "Selected deletion predicate fell back to default absence policy");
    for (const auto name : {"unknown", "type", "error", "budget", "host", "query", "module",
                           "feature", "signature", "schema"}) {
        if (std::string_view(name) == "feature" || std::string_view(name) == "signature" ||
            std::string_view(name) == "schema" || std::string_view(name) == "module") {
            rejects([&] {
                const auto selected = ContentSet::load({base, root / (std::string("deletion-") + name)}, &icu);
                FileDeleteMissionRule broken(selected);
            });
        } else {
            const auto selected = ContentSet::load({base, root / (std::string("deletion-") + name)}, &icu);
            FileDeleteMissionRule broken(selected);
            rejects([&] { broken.evaluate(mission, draft, claim, false); });
            require(!broken.checkActive(), "Failed deletion provider remained active");
            rejects([&] { broken.evaluate(mission, draft, claim, false); });
        }
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    FileDeleteMissionRule cancelled(content, token);
    token->store(true);
    rejects([&] { cancelled.evaluate(mission, draft, claim, false); });
    require(!cancelled.checkActive(), "Cancelled deletion provider remained active");
}
void gatewayEscape(const ContentSet &content, const IcuData &icu, const std::filesystem::path &base,
                   const std::filesystem::path &root) {
    MailInput in;
    in.agent="O'Connor{agent}%s"; in.date=1251392400; in.balance=3000;
    in.ratingDelta=MailRatingDelta{-30,150};
    struct Row { MailRatings before, after; std::vector<std::string> subjects; };
    for (const auto &row : std::vector<Row>{
        {{35,0,5,5,9},{5,150,2,7,9},{"Gateway seizure","Neuromancer rating change","Uplink WARNING"}},
        {{2,0,2,5,9},{2,150,2,7,9},{"Gateway seizure","Neuromancer rating change"}},
        {{90,100,7,7,9},{60,250,6,7,9},{"Gateway seizure","Uplink WARNING"}},
        {{INT32_MIN,INT32_MAX,5,10,9},{INT32_MAX-29,INT32_MIN+149,16,0,16},
            {"Gateway seizure","Neuromancer rating change","Congratulations"}},
        {{INT32_MAX,0,16,5,16},{INT32_MAX-30,150,16,7,16},{"Gateway seizure","Neuromancer rating change"}},
        {{1,-1024,1,0,0},{1,-874,1,0,0},{"Gateway seizure"}},
        {{90,0,5,5,4},{60,150,6,7,6},
            {"Gateway seizure","Neuromancer rating change","Information for Skilled Agents","Congratulations"}},
    }) {
        in.ratings=row.before;
        MailRule rule(content);
        const auto result=rule.process(MailEvent::GatewayEscape,in);
        require(result && result->ratings==row.after && result->balance==in.balance && result->logs.empty() &&
                result->completed.empty() && result->failed.empty() && result->hidden.empty(),"Escape ratings or forbidden effects differ");
        std::vector<std::string> subjects;
        for(const auto &response:result->responses) subjects.push_back(formatMailText(content,"en",response.subject));
        require(subjects==row.subjects,"Seizure, Neuromancer and Uplink notices lost native order or conditional admission");
        require(result->responses.front().sender=="Uplink Corporation" &&
            formatMailText(content,"en",result->responses.front().from)=="Uplink Corporation" &&
            body(content,result->responses.front())=="Your old gateway was recently seized by federal agents, shortly after you blew it up.\n"
                "It seems that no evidence remains of the crime that you didn't commit.\n\nA very lucky escape, if you ask us.\n",
            "Seizure notice differs from recovered message");
    }
    // A replacement seizure rule supplies the deltas; mail owns rating effects.
    in.ratings={35,0,5,5,9}; in.ratingDelta=MailRatingDelta{25,-5};
    MailRule selectedDeltas(content);
    const auto changed=selectedDeltas.process(MailEvent::GatewayEscape,in);
    require(changed && changed->ratings==MailRatings{60,-5,6,4,9},"Captured custom deltas were replaced with native defaults");
    in.ratingDelta=MailRatingDelta{-30,150};
    for (const auto variant:{"custom","unsupported","v8"}) {
        const auto selected=ContentSet::load({base,root/(std::string("escape-")+variant)},&icu);
        MailRule rule(selected);
        const auto result=rule.process(MailEvent::GatewayEscape,in);
        if(std::string_view(variant)=="custom")
            require(result && result->ratings==MailRatings{77,-9,6,4,11} && result->responses.empty(),"Custom escape mail fell back");
        else require(!result && rule.checkActive(),"Unsupported escape invoked provider or fell back");
    }
    for (const auto variant:{"error","budget","heap","calls","pay","key","rank"}) {
        const auto selected=ContentSet::load({base,root/(std::string("escape-")+variant)},&icu);
        MailRule rule(selected);
        if (std::string_view(variant)=="budget" || std::string_view(variant)=="heap" || std::string_view(variant)=="calls") {
            try { rule.process(MailEvent::GatewayEscape,in); throw std::runtime_error(std::string("Expected typed limit failure: ")+variant); }
            catch(const ScriptError &error) {
                require(error.reason==(std::string_view(variant)=="budget"?ScriptFailure::Instructions:
                    std::string_view(variant)=="heap"?ScriptFailure::Heap:ScriptFailure::HostCalls),"Escape limit reason was lost");
            }
        } else rejects([&]{rule.process(MailEvent::GatewayEscape,in);});
        require(!rule.checkActive() && in.ratings==MailRatings{35,0,5,5,9},"Escape failure published partial candidate");
    }
    const auto phaseContent=ContentSet::load({base,root/"escape-phase"},&icu);
    MailRule phase(phaseContent); rejects([&]{phase.route("PLAYER",in.agent);});
    rejects([&]{const auto selected=ContentSet::load({base,root/"escape-module"},&icu);MailRule module(selected);});
    auto rewardInput=input(content,{INT32_MAX,0,16,5,16});
    MailRule overflowingReward(content);
    const auto reward=overflowingReward.process(MailEvent::Recipient,rewardInput);
    require(reward && reward->ratings==MailRatings{2,0,2,5,16},"Positive mission score overflow did not share native wrapping");
    auto token=std::make_shared<std::atomic_bool>(false);
    MailRule cancelled(content,token);token->store(true);
    rejects([&]{cancelled.process(MailEvent::GatewayEscape,in);});
    MailRule bounded(content);
    in.messageCount=255;
    rejects([&]{bounded.process(MailEvent::GatewayEscape,in);});
    MailRule badInput(content);in.messageCount=0;in.ratingDelta.reset();
    rejects([&]{badInput.process(MailEvent::GatewayEscape,in);});
    require(badInput.checkActive(),"Invalid caller retired healthy escape rule");
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root,
         const std::filesystem::path &example) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    gatewayEscape(content,icu,base,root);
    {
        auto in = input(content,{35,0,5,5,10});
        auto &m = in.missions.front().mission;
        m.type = 4; m.target = "Academic"; m.data.clear(); m.difficulty = 2; m.payment = 101;
        m.recordChange = SessionRecordChange{"Person","University","Physics","Class 1"};
        in.submission.draft.attachment.reset();
        in.recordBanks[m.target].append({{"Name","Person"},{"University","Physics, Class 1"}});
        MailRule records(content);
        struct Score { std::int32_t before, after; std::uint32_t rank; };
        for (const auto v : std::array{Score{INT32_MIN,INT32_MAX-4,10}, Score{-1020,-1025,0},
                Score{-1019,-1024,0},Score{-507,-512,1},Score{-123,-128,2},Score{-27,-32,3},
                Score{-11,-16,4},Score{0,-5,4},Score{5,0,5},Score{37,32,6},Score{69,64,7},
                Score{261,256,8},Score{1029,1024,9},Score{2053,2048,10},Score{INT32_MAX,INT32_MAX-5,10}}) {
            in.ratings.neuromancerScore = v.before;
            const auto result = records.process(MailEvent::Recipient,in);
            require(result && result->completed == std::vector<std::uint32_t>{1} &&
                    result->ratings.neuromancerScore == v.after && result->ratings.neuromancer == v.rank,
                    "Record-change -5 score/rank lost native signed wrapping or thresholds");
        }
        in.ratings = {35,0,5,5,10};
        for (const auto status : {0,1,2}) for (const auto payment : {-3,0,101}) {
            m.paymentStatus = status; m.payment = payment;
            const auto result = records.process(MailEvent::Recipient,in);
            require(result && result->balance == 3000 + (status == 0 ? payment : status == 1 ? payment/2 : 0) &&
                    result->logs.size() == (status == 2 ? 0u : 1u) && result->ratings.neuromancerScore == -5,
                    "Record full/half/already-paid handling differs");
        }
    }
    deletionClaims(content, icu, base, root);
    MailRule rule(content);
    const auto initial = rule.initialize(1, 5, 10);
    require(initial == MailRatings{1, 0, 1, 5, 10}, "Native rank thresholds did not initialize scores");
    WorldSecurity gate(content);
    const auto next = gate.idle(100, 0);
    require(next == 102 && gate.idle(102, next) == next && gate.idle(103, next) == 105,
            "Existing shared world-update gate differs from mail recovery");
    require(rule.route("PLAYER", "Agent") == "PLAYER" && rule.route("Agent", "Agent") == "PLAYER",
            "Player mailbox or handle alias failed");
    require(rule.route("internal@Uplink.net", "Agent") == "internal@Uplink.net", "Native person mailbox is missing");
    const std::vector<std::string> mailboxes{"internal@Example Labs.net", "mail@Studio É"};
    for (const auto &mailbox : mailboxes)
        require(rule.route(mailbox, "Agent", mailboxes) == mailbox, "Canonical company mailbox was ignored");
    for (const auto mailbox : {"internal@example Labs.net", "internal@Example Labs.net ", "mail@Studio"})
        require(rule.route(mailbox, "Agent", mailboxes).empty(), "Canonical routing parsed, folded or trimmed a mailbox");
    require(rule.route(mailboxes[0], "Agent").empty(), "Routing retained a preceding query's company facts");
    require(rule.route("Known Person", "Agent", mailboxes, true) == "Known Person" &&
            rule.route("Known Person", "Agent", mailboxes).empty() &&
            rule.route("Agent", "Agent", mailboxes, true) == "PLAYER",
            "Exact Person routing retained a preceding fact or displaced the Player alias");
    const auto personDenial = ContentSet::load({base, root / "person-denied"}, &icu);
    MailRule refusePerson(personDenial);
    require(refusePerson.route("Known Person", "Agent", mailboxes, true).empty() &&
            refusePerson.route(mailboxes[0], "Agent", mailboxes) == mailboxes[0],
            "Selected Person route denial affected company routing or fell back");
    rejects([&] { rule.route("other", "Agent", std::vector<std::string>{"duplicate", "duplicate"}); });
    require(rule.checkActive(), "Invalid canonical route input retired an otherwise valid rule");
    const auto replacement = ContentSet::load({base, root / "mailboxes-custom"}, &icu);
    MailRule changedRoute(replacement);
    require(changedRoute.route("selected-alias", "Agent", mailboxes) == mailboxes[1] &&
            changedRoute.route("Known Person", "Agent", mailboxes, true).empty(),
            "Older route replacement lost its company facts or received a new Person host");
    const auto denial = ContentSet::load({base, root / "mailboxes-denied"}, &icu);
    MailRule denied(denial);
    require(denied.route(mailboxes[0], "Agent", mailboxes).empty() && denied.checkActive(),
            "Canonical mailbox lookup overrode a healthy selected denial");
    for (const auto variant : {"mailboxes-index", "mailboxes-error", "mailboxes-phase"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        MailRule broken(selected);
        if (std::string_view(variant) == "mailboxes-phase")
            rejects([&] { broken.initialize(1, 5, 1); }, "org.example.flow");
        else rejects([&] { broken.route(mailboxes[0], "Agent", mailboxes); }, "org.example.flow");
        require(!broken.checkActive(), "Invalid canonical mailbox query fell back or remained active");
    }
    for (const auto recipient : {"", "agent", "player", "internal@uplink.net", "internal@Uplink.net "})
        require(rule.route(recipient, "Agent").empty(), "Unknown recipient was normalized or invented");
    auto in = input(content, initial);
    const auto before = in;
    auto result = rule.process(MailEvent::Recipient, in);
    require(result && result->completed == std::vector<std::uint32_t>{1} && result->balance == 3000 &&
                result->logs.size() == 1 && result->responses.size() == 2 && result->hidden.empty() &&
                result->ratings == MailRatings{2, 0, 2, 5, 10},
            "Native test mission effects differ");
    require(formatSessionText(content, "en", result->logs[0]) == "Anonymous benefactor", "Zero-credit log was omitted");
    require(formatMailText(content, "en", result->responses[0].subject) == "Mission completed" &&
                result->responses[0].sender == "internal@Uplink.net" &&
                body(content, result->responses[0]) ==
                    "Congratulations on your success.\nFunds transfered : 0c\n\nThankyou for working for "
                    "Uplink.\n\nTHIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.",
            "Completion response or ordering differs");
    require(formatMailText(content, "en", result->responses[1].subject) == "Congratulations" &&
                body(content, result->responses[1]) ==
                    "Congratulations Agent " + in.agent +
                        " - you have reached the next Uplink Rating.\n\nYour rating is now Beginner.",
            "Promotion response lost rank reference or literal agent text");
    require(in.balance == before.balance && in.ratings == before.ratings && in.missions.size() == 1 &&
                in.submission.draft.attachment == before.submission.draft.attachment,
            "Candidate query published into caller state");
    const auto translated = ContentSet::load({base, root / "translation"}, &icu);
    require(content.sha256() == translated.sha256(), "Mail translation changed gameplay identity");
    require(body(translated, result->responses[0]).find("Entreprise é") != std::string::npos &&
                body(translated, result->responses[1]).find("Débutant") != std::string::npos,
            "Mail employer/rank references did not use the display locale");
    MailRule translatedRule(translated);
    const auto localized = translatedRule.process(MailEvent::Recipient, in);
    require(localized && localized->ratings == result->ratings && localized->balance == result->balance &&
                localized->completed == result->completed,
            "Translations changed accepted mission effects");

    in.missions.clear();
    const auto repeat = rule.process(MailEvent::Recipient, in);
    require(repeat && repeat->completed.empty() && repeat->logs.empty() && repeat->responses.empty() &&
                repeat->ratings == initial && repeat->balance == 3000,
            "Completed mission was rewarded again");
    require(rule.route("internal@Uplink.net", in.agent) == "internal@Uplink.net",
            "Mission removal destroyed the mailbox");
    in = before;
    in.submission.draft.body = "Not the mission description";
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->responses.empty() && result->completed.empty(), "Wrong body became a mission submission");
    in = before;
    in.submission.draft.claims.clear();
    require(rule.process(MailEvent::Recipient, in)->responses.empty(),
            "Missing claim identity acquired a default proof");
    in = before;
    in.submission.draft.attachment.reset();
    result = rule.process(MailEvent::Recipient, in);
    require(
        result && result->completed.empty() && result->logs.empty() && result->ratings == initial &&
            result->responses.size() == 1 &&
            body(content, result->responses[0]) ==
                "You don't appear to have attached the file.\n\nTHIS IS AN AUTOMATED RESPONSE.  PLEASE DO NOT REPLY.",
        "Missing Data produced a reward or the wrong response");
    in = before;
    in.submission.draft.attachment->encrypted = 4;
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->completed.empty() && result->logs.empty() && result->responses.size() == 1 &&
                body(content, result->responses[0]).find("encrypted with level 4 encryption") != std::string::npos,
            "Encrypted file did not remain incomplete");
    in = before;
    in.submission.mailbox = "other";
    require(rule.process(MailEvent::Recipient, in)->responses.empty(),
            "Another recipient evaluated this contact's mission");
    in = before;
    in.submission.sender = "someone else";
    require(rule.process(MailEvent::Recipient, in)->responses.empty(), "Non-player mail evaluated player missions");
    require(!rule.process(MailEvent::Bounce, in), "Unsupported NPC bounce acquired a player recipient");
    in = before;
    in.submission.mailbox.clear();
    in.submission.draft.to.clear();
    result = rule.process(MailEvent::Bounce, in);
    require(result && result->responses.size() == 1 && result->responses[0].sender == "MAIL SERVER" &&
                body(content, result->responses[0]) == in.submission.draft.body && result->completed.empty(),
            "Unknown/empty recipient bounce lost the raw body or evaluated missions");

    for (const int payment : {-3, 0, 3, 2001}) {
        in = before;
        in.missions[0].mission.payment = payment;
        in.missions[0].mission.paymentStatus = 1;
        result = rule.process(MailEvent::Recipient, in);
        require(result && result->balance == 3000 + payment / 2 && result->logs.size() == 1 &&
                    body(content, result->responses[0])
                            .find("Other half of the funds transfered : " + std::to_string(payment / 2) + "c") !=
                        std::string::npos,
                "Half payment lost signed truncation or its zero-value log");
    }
    in = before;
    in.missions[0].mission.paymentStatus = 2;
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->logs.empty() && result->balance == 3000 &&
                body(content, result->responses[0]).find("Funds") == std::string::npos,
            "Already-paid status produced another transaction");
    in = before;
    in.balance = 0;
    in.missions[0].mission.payment = -1;
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->balance == -1 && result->logs.size() == 1,
            "Isolated reward query refused its supplied payment mechanism");
    in.changeBalance = {};
    MailRule unbound(content);
    rejects([&] { unbound.process(MailEvent::Recipient, in); });
    const std::array thresholds{0, 1, 2, 6, 15, 35, 60, 90, 125, 160, 220, 300, 400, 600, 1000, 1500, 2500};
    for (std::uint32_t i = 2; i < thresholds.size(); ++i) {
        in = before;
        in.ratings = {thresholds[i] - 1, 0, i - 1, 5, 0};
        result = rule.process(MailEvent::Recipient, in);
        require(result && result->ratings.uplinkScore == thresholds[i] && result->ratings.uplink == i &&
                    result->ratings.credit == i,
                "Native positive score threshold or credit update differs");
        require(result->responses.size() == (i == 6 ? 3u : 2u), "Skilled-agent information gate or mail order differs");
        if (i == 6)
            require(result->responses[1].sender == "Uplink Corporation",
                    "Skilled information did not precede promotion");
    }
    in = before;
    in.ratings = {59, 0, 5, 5, 10};
    in.connectionAnalysis = true;
    require(rule.process(MailEvent::Recipient, in)->responses.size() == 2,
            "Owned analyser did not suppress its information mail");
    in = before;
    in.missions[0].mission.difficulty = 0;
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->ratings == initial && result->responses.size() == 1,
            "Zero award recomputed or promoted a rank");
    in = before;
    in.ratings = {0, 0, 0, 5, 10};
    require(rule.process(MailEvent::Recipient, in)->ratings == MailRatings{2, 0, 2, 5, 10},
            "Minimum Uplink score clamp differs");
    const std::array neuro{-1024, -512, -128, -32, -16, 0, 32, 64, 256, 1024, 2048};
    for (std::uint32_t i = 0; i < neuro.size(); ++i) {
        const auto value = rule.initialize(1, i, 10);
        require(value.neuromancerScore == neuro[i], "Native Neuromancer initializer differs");
        in = before;
        in.ratings = value;
        result = rule.process(MailEvent::Recipient, in);
        require(result && result->ratings.neuromancer == i && result->ratings.neuromancerScore == neuro[i],
                "Type-1 zero Neuromancer change altered a consistent rank");
    }
    in = before;
    in.ratings.neuromancer = 4;
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->responses.size() == 3 && result->ratings.neuromancer == 5 &&
                body(content, result->responses.back()).find("rating appears to have changed") != std::string::npos,
            "Neuromancer zero-change recomputation lost its native notification");
    in = before;
    for (std::uint32_t id : {2, 3}) {
        auto m = in.missions[0];
        m.mission.id = id;
        in.missions.push_back(m);
        in.submission.draft.claims.push_back({id, in.submission.draft.claims[0].description});
    }
    result = rule.process(MailEvent::Recipient, in);
    require(result && result->completed == std::vector<std::uint32_t>{1, 3} && result->logs.size() == 2,
            "Successful removal did not retain the native shifted-index skip");
    in.missions[2].mission.data = "ALL";
    require(!rule.process(MailEvent::Recipient, in) && rule.checkActive(),
            "Unsupported later mission returned earlier partial rewards or retired a healthy rule");
    in = before;
    in.missions[0].targetableLinks = in.missions[0].mission.links;
    require(rule.process(MailEvent::Recipient, in)->hidden == in.missions[0].mission.links,
            "Targetable mission links were not requested for hiding");

    for (const auto variant :
         {"error", "missing-argument", "foreign-key", "bad-rank", "bad-completion", "argument-order", "budget"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        MailRule broken(selected);
        in = before;
        rejects([&] { broken.process(MailEvent::Recipient, in); }, "org.example.flow");
        require(!broken.checkActive() && in.balance == before.balance && in.missions.size() == 1,
                "Provider failure published effects or left the owner active");
    }
    in = before;
    in.messageCount = 256;
    MailRule full(content);
    rejects([&] { full.process(MailEvent::Recipient, in); });
    in = before;
    in.logCount = SessionAccountLogBank::maxSlots;
    MailRule logFull(content);
    rejects([&] { logFull.process(MailEvent::Recipient, in); });
    in = before;
    in.balance = INT32_MAX;
    in.missions[0].mission.payment = 1;
    MailRule overflow(content);
    require(overflow.process(MailEvent::Recipient, in)->balance == INT32_MIN,
            "Reward did not retain the supplied mechanism's wrapped balance");
    in = before;
    in.submission.draft.claims.push_back(in.submission.draft.claims.front());
    rejects([&] { rule.process(MailEvent::Recipient, in); });
    in = before;
    in.missions[0].mission.employer.key = "hacker-elite:missing.employer";
    rejects([&] { rule.process(MailEvent::Recipient, in); });
    require(rule.checkActive(), "Bad caller input retired healthy mail policy");
    for (const auto variant : {"signature", "feature", "schema", "module", "retired-v2", "retired-v3", "retired-v4", "retired-v6"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &icu);
            MailRule invalid(selected);
        });
    for (const auto variant : {"route-host", "route-value"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        MailRule broken(selected);
        rejects([&] { broken.route("other", "Agent"); }, "org.example.flow");
        require(!broken.checkActive(), "Routing failure retained an active instance");
    }
    const auto customContent = ContentSet::load({base, example}, &icu);
    MailRule custom(customContent);
    require(custom.route("training@example", "Agent") == "training@example",
            "Custom mailbox was replaced by default routing");
    in = before;
    result = custom.process(MailEvent::Recipient, in);
    require(result && result->completed == std::vector<std::uint32_t>{1} && result->balance == 3025 &&
                result->ratings.uplinkScore == 6 && result->ratings.uplink == 3 && result->responses.size() == 1,
            "Custom payment, rating or narrative fell back to native default");
    const auto rejectedContent = ContentSet::load({base, root / "file-rejected"}, &icu);
    MailRule rejected(rejectedContent);
    result = rejected.process(MailEvent::Recipient, in);
    require(result && result->completed.empty() && result->logs.empty() && result->responses.size() == 1 &&
                body(rejectedContent, result->responses[0]).find("does not meet") != std::string::npos,
            "Mail owner bypassed the selected custom file evaluator");
    auto token = std::make_shared<std::atomic_bool>(false);
    MailRule cancelled(content, token);
    token->store(true);
    rejects([&] { cancelled.process(MailEvent::Recipient, before); }, "inactive");
    require(!cancelled.checkActive(), "Cancelled mail owner stayed active");
    std::cout
        << "Native routing, score/payment/mail order, deferred text, custom providers and atomic failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
