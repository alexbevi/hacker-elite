// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "file_bank_fixture.h"
#include "contact_record_fixture.h"
#include "record_bank_fixture.h"
#include "company_world_fixture.h"
#include "financial_world_fixture.h"
#include "player_financial_fixture.h"
#include "access_log_fixture.h"
#include "npc_world_fixture.h"
#include "account_change_fixture.h"
#include "fine_objective_fixture.h"
#include "actor_world_fixture.h"
#include "seizure_state_fixture.h"
#include "legal_news_state_fixture.h"
#include "game/bank_robbery_admission.h"
#include "game/account_change_mission.h"
#include "game/all_file_theft.h"
#include "game/session_record.h"
#include "game/session_record_codec.h"
#include "game/session_log_target.h"
#include "game/log_deleter.h"
#include "game/game_session.h"
#include "game/session_mail.h"
#include "profiles/onboarding_profile.h"
#include "game/session_creation.h"
#include "content/content_set.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <bit>
#include <cmath>
#include <limits>
#include "session_record_frame.h"
#include <nlohmann/json.hpp>
#include <array>
#include <fstream>
#include <iostream>
#include <tuple>

using namespace HackerElite;
namespace {
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F operation, SessionRecordCode expected) {
    try { operation(); }
    catch (const SessionRecordError &error) { require(error.code() == expected, "Wrong session record error"); return; }
    throw std::runtime_error("Expected session record rejection");
}
using Json = nlohmann::json;
using Test::wireTextFrame;
std::vector<std::uint8_t> wireFrame(const Json &body) {
    return wireTextFrame(body.dump());
}
// Only explicit fixture downgrades discard fields added after their target body.
void stripAccessLogs(Json &body) {
    auto &world = body["state"]["company_world"];
    if (world.is_object())
        for (auto &computer : world["computers"]) computer.erase("logs");
}
void stripHighSecurityStorage(Json &body) {
    stripAccessLogs(body);
    body["state"].erase("financial");
    body["state"].erase("high_security_hacks");
    auto &world = body["state"]["company_world"];
    if (world.is_object())
        for (auto &computer : world["computers"]) computer.erase("high_security");
}
void stripCriminalStorage(Json &body) {
    stripHighSecurityStorage(body);
    body["state"].erase("criminal");
    auto &world = body["state"]["company_world"];
    if (world.is_object())
        for (auto &computer : world["computers"]) computer.erase("cypher_difficulty");
}
void stripActorConnections(Json &body) {
    auto &state = body["state"];
    if (state.contains("population") && state["population"].is_object())
        for (auto &person : state["population"]["people"]) person.erase("connection");
    if (state.contains("actor_world") && state["actor_world"].is_object())
        for (auto &mailbox : state["actor_world"]["mailboxes"]) mailbox.erase("connection");
}
void stripIncomingMail(Json &body) {
    stripActorConnections(body);
    auto &mail = body["state"]["mail"];
    if (mail.is_object()) for (auto &queued : mail["pending"]) queued.erase("after_incoming");
    auto &state = body["state"];
    if (state.contains("population") && state["population"].is_object())
        for (auto &person : state["population"]["people"]) person.erase("incoming_mail");
    if (state.contains("actor_world") && state["actor_world"].is_object())
        for (auto &mailbox : state["actor_world"]["mailboxes"]) mailbox.erase("incoming_mail");
}
void legacyRatings(Json &body) {
    stripIncomingMail(body);
    auto &state = body["state"];
    if (state.contains("population") && state["population"].is_object()) {
        for (auto &person : state["population"]["people"]) {
            if (!person.contains("ratings")) continue;
            if (person["agent"].is_object()) person["agent"]["uplink_rating"] = person["ratings"]["uplink"];
            if (state.contains("financial") && state["financial"].is_object())
                for (auto &financial : state["financial"]["people"])
                    if (financial["person"] == person["id"]) financial["credit_rating"] = person["ratings"]["credit"];
            person.erase("ratings");
        }
    }
    if (state.contains("actor_world") && state["actor_world"].is_object())
        for (auto &mailbox : state["actor_world"]["mailboxes"]) mailbox.erase("ratings");
}
void useLegacyScheduleRows(SessionState &state, bool keepNpcEvents = false) {
    if (!keepNpcEvents) {
        std::erase_if(state.worldSchedule->events, Test::matchesScheduledEvent("npc-dispatch"));
        std::erase_if(state.worldSchedule->events, isNpcAttemptEvent);
    }
    for (auto &event : state.worldSchedule->events) {
        const auto kind = Test::legacyFixtureEventKind(event);
        if (!isGatewaySeizureKind(kind) && !isPersonLegalEvent(event))
            continue;
        event.kind = kind;
        event.pack.reset();
    }
}

void legalNewsRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    auto encoded = encodeSessionRecord(state, content);
    auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(!body["state"].contains("news"), "Unknown news was fabricated during encoding");
    body["state"]["news"] = nullptr;
    require(!decodeSessionRecord(wireFrame(body), state.profile, content).news, "Null news did not remain unknown");
    auto empty = state; empty.news.emplace();
    require(!empty.sameWorld(state) && decodeSessionRecord(encodeSessionRecord(empty, content), state.profile, content).news->empty(),
            "Unknown and known-empty news were conflated");
    Test::addLegalNewsState(state);
    useLegacyScheduleRows(state);
    encoded = encodeSessionRecord(state, content);
    body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(body["version"] == 148 && restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded,
            "Legal payloads or raw/recipe/null news changed during round trip");
    auto packed = restored;
    upgradeLegacyWorldSchedule(*packed.worldSchedule);
    const auto packedBytes = encodeSessionRecord(packed, content);
    auto packedBody = Json::parse(packedBytes.begin() + 8, packedBytes.end() - 4);
    require(packedBody["version"] == 150 && decodeSessionRecord(packedBytes, state.profile, content).sameWorld(packed),
            "The new body lost captured person-legal data");
    packedBody["version"] = 149;
    rejects([&] { decodeSessionRecord(wireFrame(packedBody), state.profile, content); }, SessionRecordCode::InvalidFields);
    packedBody["version"] = 150;
    packedBody["state"]["world_schedule"]["events"][0].erase("legal");
    rejects([&] { decodeSessionRecord(wireFrame(packedBody), state.profile, content); }, SessionRecordCode::InvalidFields);
    const auto &events = state.worldSchedule->events;
    require(events[0].kind == WorldEventKind::ArrestWarning && events[1].kind == WorldEventKind::ShotByFedsWarning &&
            events[0].sequence < events[1].sequence && events[0].date == events[1].date,
            "Independent equal-date warning insertion changed");
    auto queue = *state.worldSchedule;
    require(queue.detachDue(events[0].date).empty(), "Legal warning ran at its exact date instead of strictly afterward");
    require(queue.detachDue(events[0].date + 1).size() == 2, "Equal-date legal warnings were not detached together");
    const auto originalQueue = queue;
    for (const auto name : {loanInterestEventName, gatewaySeizureEventName, shootingEventName}) {
        bool failed = false;
        try { queue.insertLegal(name, state.date, *events[0].legal); } catch (...) { failed = true; }
        require(failed && queue == originalQueue, "Invalid legal insertion changed the queue or sequence");
    }
    auto changed = state; changed.worldSchedule->events[0].legal->reason = state.missions.at(0).details;
    changed.worldSchedule->events[0].legal->address = "";
    changed.worldSchedule->events[0].legal->wrappedDate = state.date + 200;
    require(!changed.sameWorld(state) && changed.worldSchedule->events[3].legal == events[3].legal,
            "Warning payload aliased the terminal event or escaped full-world comparison");
    for (unsigned field = 0; field < 7; ++field) {
        changed = state;
        auto &item = changed.news->front();
        switch (field) {
        case 0: ++item.date; break;
        case 1: item.type = INT32_MIN; break;
        case 2: item.data1 += "x"; break;
        case 3: item.data2.clear(); break;
        case 4: item.headline = std::string("Changed"); break;
        case 5: item.details.reset(); break;
        case 6: std::swap(changed.news->front(), changed.news->back()); break;
        }
        require(!changed.sameWorld(state), "A saved news field or its order escaped full-world comparison");
    }
    const auto reject = [&](const Json &bad) {
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &badValue : std::vector<Json>{false, 0, "bad", Json::object()}) {
        auto bad = body; bad["state"]["news"] = badValue; reject(bad);
    }
    for (const auto key : {"date", "type", "data1", "data2", "headline", "details"}) {
        auto bad = body; bad["state"]["news"][0].erase(key); reject(bad);
    }
    for (const auto &[key, value] : std::vector<std::pair<std::string, Json>>{
        {"date", 0}, {"date", -1}, {"date", std::uint64_t(UINT32_MAX) + 1}, {"date", true},
        {"type", 1.0}, {"type", true}, {"type", std::int64_t(INT32_MIN) - 1},
        {"type", std::int64_t(INT32_MAX) + 1}, {"data1", nullptr}, {"data2", std::string(128, 'x')},
        {"headline", nullptr}, {"headline", false}, {"headline", std::string(128, 'x')},
        {"details", Json::array()}, {"details", std::string(16384, 'x')}, {"extra", "bad"}}) {
        auto bad = body; bad["state"]["news"][0][key] = value; reject(bad);
    }
    auto bounded = state;
    bounded.news->front().headline = std::string(127, 'x');
    bounded.news->front().details = SessionNewsText{std::string(16383, 'x')};
    require(decodeSessionRecord(encodeSessionRecord(bounded, content), state.profile, content).sameWorld(bounded),
            "Native news headline/details byte limits did not round trip");
    auto bad = body; bad["state"]["news"][0]["details"]["key"] = "missing.key"; reject(bad);
    bad = body; bad["state"]["news"] = std::vector<Json>(4097, body["state"]["news"][2]); reject(bad);
    for (const auto &value : std::vector<Json>{"", std::string(128, 'x'), std::string("bad\0name", 8)}) {
        bad = body; bad["state"]["world_schedule"]["events"][0]["legal"]["name"] = value; reject(bad);
    }
    for (const auto key : {"name", "reason", "address"}) {
        bad = body; bad["state"]["world_schedule"]["events"][0]["legal"].erase(key); reject(bad);
    }
    for (const auto &value : std::vector<Json>{false, Json::object(), std::string(24, 'x')}) {
        bad = body; bad["state"]["world_schedule"]["events"][0]["legal"]["address"] = value; reject(bad);
    }
    for (const auto &value : std::vector<Json>{0, -1, true, 1.5, std::uint64_t(UINT32_MAX) + 1}) {
        bad = body; bad["state"]["world_schedule"]["events"][0]["legal"]["wrapped_date"] = value; reject(bad);
    }
    bad = body; bad["state"]["world_schedule"]["events"][1]["legal"]["address"] = nullptr; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][2]["legal"]["wrapped_date"] = nullptr; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["agent"] = "PLAYER"; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["seizure"] = Json::object(); reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["legal"]["extra"] = 1; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["legal"]["reason"]["key"] = "missing.key"; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0].erase("legal"); reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"].back()["legal"] = body["state"]["world_schedule"]["events"][0]["legal"]; reject(bad);
    auto old = body; old["version"] = 45; reject(old);
    old["state"].erase("news"); reject(old);
    auto &oldEvents = old["state"]["world_schedule"]["events"];
    oldEvents.erase(oldEvents.begin(), oldEvents.end() - 1);
    Test::convertToLegacyRecurringRows(old, {"loan-interest"});
    require(!decodeSessionRecord(wireFrame(old), state.profile, content).news,
            "An older record acquired fabricated news history");
    for (const auto &address : std::vector<Json>{nullptr, "", "unresolved-host"}) {
        auto value = body; value["state"]["world_schedule"]["events"][0]["legal"]["address"] = address;
        require(decodeSessionRecord(wireFrame(value), state.profile, content).randomSeed == state.randomSeed,
                "Legal storage resolved references or consumed RNG");
    }
    std::cout << "Legal payloads, independent warnings, news metadata/text/null/history and strict fields passed\n";
}
void actorConnectionRecords(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state); Test::addActorWorld(state); state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).population->people[0].connection,
            "Storage invented an idle connection from host or granted-link facts");
    state.population->people[0].connection = SessionActorConnection{255, INT32_MIN,
        {Test::companyPublic, Test::companyInternal, Test::companyPublic}};
    state.population->people[1].connection = SessionActorConnection{};
    state.actorWorld->mailboxes[0].connection = SessionActorConnection{0, INT32_MAX, {Test::companyInternal}};
    const auto bytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(body["version"] == 62 && decodeSessionRecord(bytes, state.profile, content).sameWorld(state),
            "Connection round trip lost raw trace/cursor, ordered repeated hops or canonical owners");
    auto changed = state;
    changed.population->people[0].connection->trace = 0;
    require(!changed.sameWorld(state), "Full-world comparison omitted the connection trace byte");
    changed = state; changed.population->people[0].connection->cursor = INT32_MAX;
    require(!changed.sameWorld(state), "Full-world comparison omitted the connection cursor");
    changed = state; std::swap(changed.population->people[0].connection->route[0],changed.population->people[0].connection->route[1]);
    require(!changed.sameWorld(state), "Full-world comparison omitted connection route order");
    changed = state; changed.population->people[1].connection.reset();
    require(!changed.sameWorld(state), "Full-world comparison equated unknown and empty connections");
    changed = state; changed.actorWorld->mailboxes[0].connection.reset();
    require(!changed.sameWorld(state), "Full-world comparison omitted a mailbox connection");
    const auto reject = [&](const Json &bad) {
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto path : {"/state/population/people/0", "/state/actor_world/mailboxes/0"}) {
        for (const auto &value : std::vector<Json>{false,0,"bad",Json::array()}) {
            auto bad = body; bad[Json::json_pointer(path)]["connection"] = value; reject(bad);
        }
        auto bad = body; bad[Json::json_pointer(path)].erase("connection"); reject(bad);
        for (const auto key : {"trace","cursor","route"}) {
            bad = body; bad[Json::json_pointer(path)]["connection"].erase(key); reject(bad);
        }
        for (const auto &[key,value] : std::vector<std::pair<std::string,Json>>{
            {"trace",-1},{"trace",256},{"trace",true},{"trace",1.0},{"trace",nullptr},
            {"cursor",2147483648LL},{"cursor",-2147483649LL},{"cursor",false},{"cursor",0.0},{"cursor",nullptr},
            {"route",nullptr},{"route",Json::array({"unknown-host"})},{"route",Json::array({""})},
            {"route",Json::array({0})},{"extra",0},{"owner","another person"}}) {
            bad = body; bad[Json::json_pointer(path)]["connection"][key] = value; reject(bad);
        }
        bad = body; bad[Json::json_pointer(path)]["connection"]["route"] = std::vector<std::string>(257,Test::companyPublic); reject(bad);
        for (unsigned version : {42u,43u,44u}) { bad = body; bad["version"] = version; reject(bad); }
    }
    auto old = body; old["version"] = 44; stripActorConnections(old);
    auto expected = state;
    for (auto &person : expected.population->people) person.connection.reset();
    for (auto &mailbox : expected.actorWorld->mailboxes) mailbox.connection.reset();
    require(decodeSessionRecord(wireFrame(old),state.profile,content).sameWorld(expected),
            "Body-44 conversion inferred a connection route or trace state");
    auto maximum = state; maximum.population->people[0].connection->route.assign(256,Test::companyPublic);
    require(decodeSessionRecord(encodeSessionRecord(maximum,content),state.profile,content).sameWorld(maximum),
            "Bounded repeated-hop route changed on restoration");
    require(encodeSessionRecord(state,content) == bytes,"Connection inspection changed captured facts");
    auto remote = state; remote.actorWorld->mailboxes[0].remoteHost = Test::companyPublic;
    require(!remote.sameWorld(state), "World comparison omitted mailbox remote host");
    const auto remoteBytes = encodeSessionRecord(remote,content);
    auto remoteBody = Json::parse(remoteBytes.begin()+8,remoteBytes.end()-4);
    require(remoteBody["state"]["actor_world"]["mailboxes"][0]["remote_host"]==Test::companyPublic &&
        decodeSessionRecord(remoteBytes,state.profile,content).sameWorld(remote), "Mailbox remote host did not round trip");
    for (const auto &value : std::vector<Json>{"unknown-host","",false,0,Json::array()}) {
        auto bad = remoteBody; bad["state"]["actor_world"]["mailboxes"][0]["remote_host"] = value; reject(bad);
    }
    auto legacyRemote = remoteBody; legacyRemote["version"] = 53; reject(legacyRemote);
    legacyRemote["state"]["actor_world"]["mailboxes"][0].erase("remote_host");
    require(decodeSessionRecord(wireFrame(legacyRemote),state.profile,content).sameWorld(state),
        "Older body inferred mailbox remote host from local host or Connection");
    remoteBody["state"]["actor_world"]["mailboxes"][0]["remote_host"] = nullptr;
    require(decodeSessionRecord(wireFrame(remoteBody),state.profile,content).sameWorld(state),
        "Unknown mailbox remote host did not remain unknown");
    std::cout << "Connection unknown/empty/raw trace/cursor/repeated route, strict body-45 codec and old history passed\n";
}
void incomingMailRecords(SessionState state, const ContentSet &content, const std::filesystem::path &home) {
    Test::addFinancialWorld(state); Test::addActorWorld(state); state.generation = 1;
    auto message = state.messages.at(0);
    message.id = 7; message.to = state.population->people[0].name; message.sender = "internal@Uplink.net";
    auto earlier = message; earlier.id = 3; earlier.date -= 1;
    state.population->people[0].incomingMail = SessionIncomingMail{8, {message, earlier}};
    state.actorWorld->mailboxes[0].incomingMail.emplace();
    const auto bytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(body["version"] == 62 && restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes,
            "Incoming queues lost order, identities, text authority or unknown/empty distinction");
    auto changed = state; changed.population->people[0].incomingMail->messages.erase(
        changed.population->people[0].incomingMail->messages.begin());
    require(!changed.sameWorld(state), "Incoming population mail escaped full-world guards");
    changed = state; changed.actorWorld->mailboxes[0].incomingMail.reset();
    require(!changed.sameWorld(state), "Known-empty mailbox queue escaped full-world guards");
    changed = state; changed.population->people[0].incomingMail->nextMessageId = 9;
    require(!changed.sameWorld(state), "Incoming message counter escaped full-world guards");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto path : {"/state/population/people/0", "/state/actor_world/mailboxes/0"}) {
        auto mailbox = body;
        auto &owner = mailbox[Json::json_pointer(path)];
        auto incoming = body["state"]["population"]["people"][0]["incoming_mail"];
        const auto recipient = std::string_view(path).find("population") != std::string_view::npos ?
            state.population->people[0].name : state.companyWorld->companies[0].mailbox;
        for (auto &item : incoming["messages"]) item["to"] = recipient;
        owner["incoming_mail"] = incoming;
        require(decodeSessionRecord(wireFrame(mailbox), state.profile, content).generation == 1,
                "Mailbox incoming messages cannot use the same local IDs as another inbox");
        for (const auto &invalid : std::vector<Json>{false, 1, "queue", Json::array()}) {
            auto bad = mailbox; bad[Json::json_pointer(path)]["incoming_mail"] = invalid; reject(bad);
        }
        for (const auto key : {"incoming_mail"}) { auto bad = mailbox; bad[Json::json_pointer(path)].erase(key); reject(bad); }
        for (const auto key : {"next_message_id", "messages"}) {
            auto bad = mailbox; bad[Json::json_pointer(path)]["incoming_mail"].erase(key); reject(bad);
        }
        for (const auto &invalid : std::vector<Json>{0, -1, 1.0, true, std::uint64_t(UINT32_MAX) + 1}) {
            auto bad = mailbox; bad[Json::json_pointer(path)]["incoming_mail"]["next_message_id"] = invalid; reject(bad);
        }
        auto bad = mailbox; auto &queue = bad[Json::json_pointer(path)]["incoming_mail"];
        queue["extra"] = 1; reject(bad);
        for (const auto &[key, value] : std::vector<std::pair<const char *, Json>>{
                {"id", 0}, {"id", 8}, {"id", 3}, {"date", 0}, {"to", "PLAYER"}, {"sender", ""},
                {"attachment", nullptr}, {"links", {"missing"}}}) {
            bad = mailbox; bad[Json::json_pointer(path)]["incoming_mail"]["messages"][0][key] = value; reject(bad);
        }
        bad = mailbox; bad[Json::json_pointer(path)]["incoming_mail"]["messages"] = std::vector<Json>(257, incoming["messages"][0]); reject(bad);
        bad = mailbox; bad["version"] = 41; reject(bad);
    }
    std::filesystem::create_directories(home);
    OnboardingProfiles profiles(home);
    auto checkpoint = state.profile; checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
    require(profiles.create(checkpoint).succeeded() && profiles.complete(checkpoint).succeeded(),
            "Cannot create incoming-mail opening checkpoint");
    SessionStorage storage(home);
    for (bool mailbox : {false, true}) {
        auto fresh = state; fresh.generation = 0;
        auto reply = message;
        reply.sender = "PLAYER";
        reply.body = fresh.missions.front().description;
        if (mailbox) {
            fresh.population->people[0].incomingMail.reset();
            reply.to = fresh.companyWorld->companies[0].mailbox;
            fresh.actorWorld->mailboxes[0].incomingMail = SessionIncomingMail{8, {reply}};
        } else {
            fresh.population->people[0].incomingMail->messages[0] = reply;
        }
        bool refused = false;
        try { prepareSession(storage, content, fresh.profile, [&](ScriptCancellation) { return fresh; }); }
        catch (const std::runtime_error &error) {
            if (std::string_view(error.what()) != "Incoming Player mail requires a captured body") throw;
            refused = true;
        }
        require(refused && !storage.load(fresh.profile, content), "Opening admitted uncaptured Player mail or wrote a save");
    }
    auto ordered = state;
    auto &mail = *ordered.mail;
    for (auto &notice : ordered.population->people[0].incomingMail->messages) notice.date = ordered.date;
    const auto predecessor = ordered.population->people[0].incomingMail->messages.back().id;
    mail.pending.push_back({mail.nextQueueId++, ordered.date, "PLAYER", ordered.population->people[0].name,
        {ordered.population->people[0].name, "Subject", "Captured body", {}}, predecessor});
    const auto orderedBytes = encodeSessionRecord(ordered, content);
    auto orderedBody = Json::parse(orderedBytes.begin() + 8, orderedBytes.end() - 4);
    require(decodeSessionRecord(orderedBytes, ordered.profile, content).sameWorld(ordered),
            "Submission predecessor was lost on round trip");
    for (const auto &invalid : std::vector<Json>{false, -1, 1.0, 8, std::uint64_t(UINT32_MAX) + 1}) {
        auto bad = orderedBody; bad["state"]["mail"]["pending"].back()["after_incoming"] = invalid; reject(bad);
    }
    auto invalidOwner = orderedBody;
    invalidOwner["state"]["population"]["people"][0]["incoming_mail"] = nullptr;
    reject(invalidOwner);
    const auto body42 = [](Json record) {
        record["version"] = 42;
        stripActorConnections(record);
        for (auto &queued : record["state"]["mail"]["pending"]) queued.erase("after_incoming");
        return wireFrame(record);
    };
    auto submissionFirst = orderedBody;
    submissionFirst["state"]["mail"]["pending"].back()["after_incoming"] = 0;
    require(!decodeSessionRecord(wireFrame(submissionFirst), ordered.profile, content).sameWorld(ordered),
            "Current records could not distinguish which queue came first");
    const auto priorOrder = body42(orderedBody);
    require(priorOrder == body42(submissionFirst), "Body 42 unexpectedly retained which queue came first");
    auto expectedOrder = ordered;
    for (auto &queued : expectedOrder.mail->pending) queued.afterIncoming.reset();
    const auto legacySlot = home / "Agent.state0";
    const auto writeLegacySlot = [](const auto &path, const auto &bytes) {
        std::ofstream output(path, std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        require(bool(output), "Cannot write body-42 inbox fixture");
    };
    auto separate = ordered;
    auto &submission = separate.mail->pending.back();
    submission.mailbox = separate.companyWorld->companies[0].mailbox;
    submission.draft.to = submission.mailbox;
    submission.afterIncoming.reset();
    const auto separateBytes = encodeSessionRecord(separate, content);
    const auto separateBody = Json::parse(separateBytes.begin() + 8, separateBytes.end() - 4);
    const auto separateLegacy = body42(separateBody);
    writeLegacySlot(legacySlot, separateLegacy);
    const auto separateInspected = storage.load(separate.profile, content);
    require(separateInspected && separateInspected->state.sameWorld(separate) &&
                !separateInspected->state.mail->pending.back().afterIncoming,
            "Separate body-42 queues changed or gained a submission predecessor");
    const auto separateModified = std::filesystem::last_write_time(legacySlot);
    const auto separateOpening = prepareSession(storage, content, separate.profile, {});
    const auto &prepared = *separateOpening.state();
    require(prepared.mail->pending == separate.mail->pending &&
                prepared.population->people[0].incomingMail == separate.population->people[0].incomingMail &&
                prepared.actorWorld->mailboxes[0].incomingMail == separate.actorWorld->mailboxes[0].incomingMail,
            "Preparing separate body-42 queues changed their contents or supplied a predecessor");
    storage.verifyCurrent(separate.profile, content, *separateInspected);
    require(std::filesystem::last_write_time(legacySlot) == separateModified && !std::filesystem::exists(home / "Agent.state1"),
            "Preparing separate body-42 queues changed their saves");
    auto emptyInbox = orderedBody;
    emptyInbox["state"]["population"]["people"][0]["incoming_mail"]["messages"] = Json::array();
    auto emptyHome = home;
    emptyHome += "-empty-inbox";
    std::filesystem::copy(home, emptyHome, std::filesystem::copy_options::recursive);
    writeLegacySlot(emptyHome / legacySlot.filename(), body42(std::move(emptyInbox)));
    const SessionStorage emptyStorage(emptyHome);
    const auto emptyOpening = prepareSession(emptyStorage, content, ordered.profile, {});
    const auto &pending = *emptyOpening.state();
    const SessionActorReference recipient = PersonActor{pending.population->people[0].id};
    const auto recipientInbox = [&](const SessionState &value) -> const SessionIncomingMail & {
        return value.findIncomingMail(recipient)->value();
    };
    require(recipientInbox(pending).messages.empty() && recipientInbox(pending).nextMessageId == 8 &&
                pending.mail->pending == expectedOrder.mail->pending &&
                !pending.mail->pending.back().afterIncoming,
            "Reopening a known-empty body-42 inbox lost the submission or invented a predecessor");
    SessionMail dispatcher(content);
    auto queued = dispatcher.prepareNotice(pending, recipient, {message.sender, message.from, message.subject, message.body});
    auto captured = pending.mail->pending.back();
    captured.afterIncoming = 0;
    require(queued.mail->pending == std::vector{captured} && recipientInbox(queued).messages.size() == 1,
            "The new notice did not preserve the earlier same-date submission");
    const auto notice = recipientInbox(queued).messages.front();
    require(notice.id == 8 && notice.date == captured.date && recipientInbox(queued).nextMessageId == 9,
            "The new notice did not retain the equal date or advance the inbox cursor");
    const auto reopenEmpty = [&](SessionState &value) {
        emptyStorage.save(value, content);
        auto opening = prepareSession(emptyStorage, content, ordered.profile, {});
        require(opening.state()->sameWorld(value) && opening.state()->generation == value.generation,
                "Known-empty legacy inbox continuation changed on reopen");
        return *opening.state();
    };
    auto resumed = reopenEmpty(queued);
    auto submitted = dispatcher.prepare(resumed).state;
    require(submitted.mail->pending.empty() && recipientInbox(submitted).messages == std::vector{notice},
            "The later notice bypassed the legacy submission or was consumed with it");
    resumed = reopenEmpty(submitted);
    auto drained = dispatcher.prepare(resumed).state;
    require(drained.mail->pending.empty() && recipientInbox(drained).messages.empty() && recipientInbox(drained).nextMessageId == 9,
            "The next update did not consume just the later notice");
    (void)reopenEmpty(drained);

    writeLegacySlot(legacySlot, priorOrder);
    const auto inspected = storage.load(ordered.profile, content);
    require(inspected && inspected->state.sameWorld(expectedOrder) && inspected->record == priorOrder,
            "Body-42 inspection changed the queues or supplied a submission predecessor");
    const auto modified = std::filesystem::last_write_time(legacySlot);
    const auto rejectsUnknownOrder = [&] {
        try { prepareSession(storage, content, ordered.profile, {}); }
        catch (const std::runtime_error &error) {
            if (std::string_view(error.what()) != "Incoming notice and submission order is unknown") throw;
            return;
        }
        throw std::runtime_error("Ambiguous mail history opened for play");
    };
    rejectsUnknownOrder();
    storage.verifyCurrent(ordered.profile, content, *inspected);
    require(std::filesystem::last_write_time(legacySlot) == modified && !std::filesystem::exists(home / "Agent.state1"),
            "Refusing to open ambiguous body-42 history changed its saves");
    auto inspectionCopy = inspected->state;
    storage.save(inspectionCopy, content);
    const auto resaved = storage.load(ordered.profile, content);
    require(resaved && resaved->state.sameWorld(inspectionCopy) &&
                !resaved->state.mail->pending.back().afterIncoming,
            "Resaving an inspected body-42 history changed the queues or supplied a predecessor");
    require(resaved->slot == 1 && resaved->state.generation > separate.generation,
            "Canonical resave did not select the newer slot");
    writeLegacySlot(legacySlot, separateLegacy);
    const auto selected = storage.load(ordered.profile, content);
    require(selected && selected->slot == resaved->slot && selected->state.generation == resaved->state.generation &&
                selected->record == resaved->record,
            "Older playable history displaced the newer canonical save");
    const auto oldModified = std::filesystem::last_write_time(legacySlot);
    const auto currentSlot = home / "Agent.state1";
    const auto newModified = std::filesystem::last_write_time(currentSlot);
    rejectsUnknownOrder();
    storage.verifyCurrent(ordered.profile, content, *selected);
    require(Detail::readFile(legacySlot, maxSessionRecordBytes) == separateLegacy &&
                Detail::readFile(currentSlot, maxSessionRecordBytes) == resaved->record &&
                std::filesystem::last_write_time(legacySlot) == oldModified &&
                std::filesystem::last_write_time(currentSlot) == newModified,
            "Refusing newer ambiguous history changed its saves");
    auto older = body; older["version"] = 41; stripIncomingMail(older);
    auto expected = state;
    for (auto &person : expected.population->people) person.incomingMail.reset();
    for (auto &mailbox : expected.actorWorld->mailboxes) mailbox.incomingMail.reset();
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(expected),
            "Body-41 decoding invented an empty incoming queue");
    auto full = state;
    auto &inbox = *full.population->people[0].incomingMail;
    inbox.messages.clear(); inbox.nextMessageId = UINT32_MAX;
    for (std::uint32_t id = 1; id <= 256; ++id) { auto item = message; item.id = id; inbox.messages.push_back(std::move(item)); }
    require(decodeSessionRecord(encodeSessionRecord(full, content), full.profile, content).sameWorld(full),
            "Maximum bounded incoming queue or exhausted ID counter was lost");
    std::cout << "Incoming unknown/empty/ordered mail, local counters, strict body-42 codec and old history passed\n";
}
void ratingRecords(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state); Test::addActorWorld(state); state.generation=1;
    state.companyWorld->computers[1].highSecurity={{SecurityChallengeKind::Voice,1}};
    auto &first=state.population->people[0];
    first.agent=SessionAgentFacts{"Retained agent"}; first.ratings.uplink=7;
    first.ratings.uplinkScore=INT32_MIN; first.ratings.neuromancer=0; first.ratings.neuromancerScore=0;
    state.population->people[1].ratings={INT32_MIN,INT32_MAX,0,INT32_MAX,INT32_MIN};
    state.actorWorld->mailboxes[0].ratings={0,{},INT32_MIN,INT32_MIN,0};
    const auto bytes=encodeSessionRecord(state,content);
    const auto body=Json::parse(bytes.begin()+8,bytes.end()-4);
    const auto restored=decodeSessionRecord(bytes,state.profile,content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored,content)==bytes,"Canonical rating facts changed on round trip");
    require(restored.actorFacts(PersonActor{7})->ratings==first.ratings &&
        restored.actorFacts(MailboxActor{"Fixture Company"})->ratings==state.actorWorld->mailboxes[0].ratings,
        "Actor observations do not resolve canonical ratings");
    const auto player=restored.actorFacts(PlayerActor{})->ratings;
    require(player.uplink==state.uplinkRating && player.credit==state.creditRating &&
        player.uplinkScore==(state.mail?std::optional(state.mail->uplinkScore):std::nullopt) &&
        player.neuromancerScore==(state.mail?std::optional(state.mail->neuromancerScore):std::nullopt),
        "Player observation did not resolve the existing raw-score owner");
    auto missingMail=state; missingMail.mail.reset();
    const auto unknown=missingMail.actorFacts(PlayerActor{})->ratings;
    require(!unknown.uplinkScore && !unknown.neuromancerScore,"Player observation inferred missing raw scores");
    require(!body["state"]["population"]["people"][0]["agent"].contains("uplink_rating") &&
        !body["state"]["financial"]["people"][0].contains("credit_rating"),"Body 41 duplicated rating ownership");
    for (const auto member:{&SessionRatings::uplink,&SessionRatings::neuromancer,&SessionRatings::credit,
            &SessionRatings::uplinkScore,&SessionRatings::neuromancerScore}) {
        auto changed=state; changed.population->people[0].ratings.*member=42;
        require(!changed.sameWorld(state),"Population rating escaped full-world guards");
        changed=state;changed.actorWorld->mailboxes[0].ratings.*member=42;
        require(!changed.sameWorld(state),"Mailbox rating escaped full-world guards");
    }
    const auto reject=[&](const Json &value){rejects([&]{decodeSessionRecord(wireFrame(value),state.profile,content);},SessionRecordCode::InvalidFields);};
    for (const auto path:{"/state/population/people/0/ratings","/state/actor_world/mailboxes/0/ratings"}) {
        for (const auto key:{"uplink","neuromancer","credit","uplink_score","neuromancer_score"}) {
            for (const auto &invalid:std::vector<Json>{false,1.0,"1",Json::array(),Json::object(),
                    std::int64_t(INT32_MIN)-1,std::int64_t(INT32_MAX)+1}) {
                auto bad=body;bad[Json::json_pointer(path)][key]=invalid;reject(bad);
            }
            auto bad=body;bad[Json::json_pointer(path)].erase(key);reject(bad);
        }
        auto bad=body;bad[Json::json_pointer(path)]["extra"]=0;reject(bad);
        bad=body;bad[Json::json_pointer(path)]=nullptr;reject(bad);
    }
    auto bad=body;bad["state"]["population"]["people"][0]["agent"]["uplink_rating"]=7;reject(bad);
    bad=body;bad["state"]["financial"]["people"][0]["credit_rating"]=-4;reject(bad);
    bad=body;bad["version"]=40;reject(bad);
    auto legacy=body;legacy["version"]=40;legacyRatings(legacy);
    auto expected=state;
    for (auto &person:expected.population->people) {
        const auto rank=person.ratings.uplink, credit=person.ratings.credit;
        person.ratings={person.agent?rank:std::nullopt,{},credit,{},{}};
    }
    for(auto &mailbox:expected.actorWorld->mailboxes) mailbox.ratings={};
    const auto older=decodeSessionRecord(wireFrame(legacy),state.profile,content);
    require(older.sameWorld(expected),"Old retained ranks/credit were lost or missing history was inferred");
    bad=legacy;bad["state"]["population"]["people"][1]["ratings"]=body["state"]["population"]["people"][1]["ratings"];reject(bad);
    bad=legacy;bad["state"]["actor_world"]["mailboxes"][0]["ratings"]=body["state"]["actor_world"]["mailboxes"][0]["ratings"];reject(bad);
    auto missing=state;missing.population->people[0].ratings.uplink.reset();
    rejects([&]{encodeSessionRecord(missing,content);},SessionRecordCode::InvalidFields);
}
void wireRejections(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    struct Case {
        const char *path;
        Json value;
        SessionRecordCode error = SessionRecordCode::InvalidFields;
    };
    // Forge wire fields directly so encoder validation cannot mask decoder bugs.
    const std::vector<Case> cases{
        {"/state/gateway/files/memory/0", 99},
        {"/state/gateway/files/memory/14", -1},
        {"/state/gateway/files/memory/14", -2},
        {"/state/gateway/files/memory/-", -1},
        {"/state/gateway/files/entries/1/id", 1},
        {"/state/gateway/files/next_id", 3},
        {"/state/gateway/files/next_id", 1.0},
        {"/state/gateway/files/formatted", 1},
        {"/state/gateway/files/entries/0/data/size", -1},
        {"/state/gateway/files/entries/0/data/type", 1.0},
        {"/state/gateway/files/entries/0/data/encrypted", -1},
        {"/state/gateway/files/entries/0", nullptr},
        {"/state/generation", 0},
        {"/state/generation", 1.0},
        {"/state/random_state", 0},
        {"/state/random_state", 4294967296ULL},
        {"/state/date", -1},
        {"/state/connected", 1},
        {"/state/account/balance", 2147483648LL},
        {"/state/account/loan", -2147483649LL},
        {"/state/hosts/1/address", "127.0.0.1"},
        {"/state/links", Json::array({"absent", "absent"})},
        {"/state/route", Json::array({"127.0.0.1", "absent"})},
        {"/state/gateway/cpus", std::vector<int>(257, 60)},
        {"/state/gateway/files/entries/0/data/version", 1.1},
        {"/state/messages/0/subject/behavior", "org.other:rule"},
        {"/state/messages/0/subject/arguments", {{"bad", {{"type", "integer"}, {"value", 1.0}}}}},
        {"/state/messages/0/to", std::string("bad\0mailbox", 11)},
        {"/state/missions/0/contact", "different@contact"},
        {"/state/missions/0/type", 3},
        {"/profile/registration/password", "another code", SessionRecordCode::AgentMismatch},
        {"/profile/registration/name", "Another", SessionRecordCode::AgentMismatch},
        {"/profile/releases/diagnostic", std::string("bad\0release", 11)},
    };
    const auto reject = [&](const Json &changed, SessionRecordCode code) {
        const auto bytes = wireFrame(changed);
        rejects([&] { decodeSessionRecord(bytes, state.profile, content); }, code);
    };
    for (const auto &test : cases) {
        auto changed = body;
        changed[Json::json_pointer(test.path)] = test.value;
        try { reject(changed, test.error); }
        catch (const std::exception &) { throw std::runtime_error(std::string("Wire rejection failed at ") + test.path); }
    }
    auto expired = body;
    expired["state"]["links"] = Json::array({"absent"});
    const auto restored = decodeSessionRecord(wireFrame(expired), state.profile, content);
    require(restored.links == std::vector<std::string>{"absent"}, "Lost expired bookmark");

    auto moved = body;
    moved["state"]["gateway"]["files"]["memory"][18] = -1;
    moved["state"]["gateway"]["files"]["memory"][21] = 2;
    reject(moved, SessionRecordCode::InvalidFields);
    auto duplicate = body.dump();
    duplicate.insert(1, R"("encoding":"UTF-8",)");
    rejects([&] { decodeSessionRecord(wireTextFrame(duplicate), state.profile, content); }, SessionRecordCode::InvalidFields);

    duplicate = body.dump();
    constexpr std::string_view profileObject = R"("profile":{)";
    const auto profile = duplicate.find(profileObject);
    require(profile != duplicate.npos, "Expected nested profile object");
    duplicate.insert(profile + profileObject.size(), R"("st\u0061ge":2,)");
    rejects([&] { decodeSessionRecord(wireTextFrame(duplicate), state.profile, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Checked " << cases.size() + 3 << " malformed wire cases\n";
}
void playerFinancialRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    Test::addFinancialWorld(state);
    const auto unknownBytes = encodeSessionRecord(state,content);
    auto unknown = Json::parse(unknownBytes.begin()+8,unknownBytes.end()-4);
    require(!unknown["state"]["financial"].contains("player_accounts"),"Unknown Player account links were initialized");
    auto legacy = unknown; legacy["version"] = 38; legacyRatings(legacy);
    const auto old = decodeSessionRecord(wireFrame(legacy),state.profile,content);
    require(old.sameWorld(state) && !old.financial->playerAccounts,"Body-38 financial conversion invented Player links");
    auto explicitUnknown = unknown; explicitUnknown["state"]["financial"]["player_accounts"] = nullptr;
    require(decodeSessionRecord(wireFrame(explicitUnknown),state.profile,content).sameWorld(state),
            "Null Player links differ from unknown");
    Test::addPlayerFinancialAccounts(state);
    const auto bytes = encodeSessionRecord(state,content);
    const auto body = Json::parse(bytes.begin()+8,bytes.end()-4);
    const auto restored = decodeSessionRecord(bytes,state.profile,content);
    require(body["version"] == 62 && restored.sameWorld(state) && encodeSessionRecord(restored,content)==bytes,
            "Player account references, raw values or paired logs changed on round trip");
    require(restored.financial->playerAccounts == state.financial->playerAccounts &&
            restored.financialAccount({state.account.bank,-17})->balance == INT32_MIN &&
            restored.financialAccount({Test::companyInternal,INT32_MAX})->balance == INT32_MAX &&
            restored.financialAccount({Test::companyInternal,-17})->loan == INT32_MIN &&
            restored.financialAccount({Test::companyInternal,-17})->owner == state.profile.registration.name,
            "Player raw observations lost owner identity or signed extrema");
    auto rawLegacy = body; rawLegacy["version"] = 56u;
    require(decodeSessionRecord(wireFrame(rawLegacy),state.profile,content).sameWorld(state),
            "Body-56 Player raw histories changed during conversion");
    auto rich = restored;
    const FinancialAccountReference extra{state.account.bank,-17};
    auto *history = findAccountLogBank(rich,extra);
    require(history,"Missing additional Player history owner");
    const SessionAccountLog recipe{state.date,"unknown","Agent",1,0,
        {"hacker-elite:session.initialize","hacker-elite:session.mail.welcome.subject",{}}};
    const AccessLog receipt{state.date,"captured","Agent",7,0,{"source 17","500","Agent"}};
    *history = SessionAccountLogBank::restore({{recipe,recipe},{receipt,recipe},{std::nullopt,receipt},{}});
    const auto richBytes = encodeSessionRecord(rich,content);
    require(decodeSessionRecord(richBytes,rich.profile,content).sameWorld(rich),
            "Additional Player catalog/raw pairs or holes changed on round trip");
    auto richBody = Json::parse(richBytes.begin()+8,richBytes.end()-4);
    auto invalidRecipe = richBody;
    for (auto &bank : invalidRecipe["state"]["financial"]["banks"])
        if (bank["host"] == state.account.bank)
            for (auto &entry : bank["accounts"])
                if (entry["number"] == -17) entry["logs"][0]["description"]["key"] = "org.example.unselected:history";
    rejects([&]{decodeSessionRecord(wireFrame(invalidRecipe),rich.profile,content);},SessionRecordCode::InvalidFields);
    auto fullLegacy = rawLegacy;
    for (auto &bank : fullLegacy["state"]["financial"]["banks"])
        if (bank["host"] == state.account.bank)
            for (auto &entry : bank["accounts"])
                if (entry["number"] == -17) entry["logs"] = std::vector<Json>(4096,Json{{"visible",nullptr},{"original",nullptr}});
    const auto fullHistory = decodeSessionRecord(wireFrame(fullLegacy),state.profile,content);
    require(findAccountLogBank(fullHistory,extra)->size()==4096&&
            decodeSessionRecord(encodeSessionRecord(fullHistory,content),state.profile,content).sameWorld(fullHistory),
            "Maximum legacy Player history was truncated or lost during conversion");
    richBody["version"] = 56u;
    rejects([&]{decodeSessionRecord(wireFrame(richBody),rich.profile,content);},SessionRecordCode::InvalidFields);
    const auto original = history->originalEvidence();
    require(original.entries()[0].original->type==1&&!original.entries()[0].original->data[0]&&
            original.entries()[1].original->type==1&&original.entries()[2].original==receipt,
            "Additional Player evidence rendered recipes or trusted visible-only receipts");
    LogDeleterRule deletion(content);
    const auto captured = captureLogBank(rich,extra);
    const auto admitted = deletion.target(*captured,{},1.f,1);
    const std::array<std::string,1> locations{state.account.bank};
    const auto removed = deletion.advance(*captured,admitted.work,1.f,100000,true,rich.randomSeed,locations);
    applyLogDeletion(rich,extra,removed,content);
    require(history->entries()[1].visible&&std::get<AccessLog>(*history->entries()[1].visible).source=="Unknown"&&
            history->entries()[0].original==SessionAccountLogValue(recipe)&&
            history->entries()[1].original==SessionAccountLogValue(recipe)&&history->entries()[2].original==SessionAccountLogValue(receipt),
            "Additional Player log editing flattened untouched recipes or changed original evidence");
    require(decodeSessionRecord(encodeSessionRecord(rich,content),rich.profile,content).sameWorld(rich),
            "Edited additional Player history did not survive persistence");
    auto changed = restored;
    changed.account.balance++;
    require(changed.financial == restored.financial &&
            changed.financialAccount({state.account.bank,std::int32_t(state.account.number)})->balance == changed.account.balance &&
            changed.financialAccount({state.account.bank,-17})->balance == INT32_MIN,
            "Current Player alias duplicated money or changed a separate account");
    changed = restored;
    std::swap((*changed.financial->playerAccounts)[0],(*changed.financial->playerAccounts)[1]);
    require(!changed.sameWorld(restored),"Player link order escaped the complete-world guard");
    const auto reject = [&](Json bad) {
        rejects([&] { decodeSessionRecord(wireFrame(bad),state.profile,content); },SessionRecordCode::InvalidFields);
    };
    auto bad = body; bad["version"] = 38; legacyRatings(bad); reject(bad);
    bad["state"]["financial"].erase("player_accounts"); reject(bad);
    for (const auto &value : {Json(nullptr),Json::array()}) {
        bad = body; bad["state"]["financial"]["player_accounts"] = value; reject(bad);
    }
    bad = body; bad["state"]["financial"]["player_accounts"].erase(2); reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"].push_back(bad["state"]["financial"]["player_accounts"][0]); reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0]["bank"] = "missing"; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0]["number"] = 50; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0] = {{"bank",Test::companyInternal},{"number",50}}; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0]["extra"] = 0; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0]["number"] = 2147483648LL; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"][0]["number"] = -17.0; reject(bad);
    bad = body; bad["state"]["financial"]["player_accounts"] = Json::object(); reject(bad);
    bad = unknown; bad["version"] = 38; legacyRatings(bad); bad["state"]["financial"]["player_accounts"] = nullptr; reject(bad);
    std::size_t bankIndex=0, accountIndex=0;
    for (std::size_t b=0;b<body["state"]["financial"]["banks"].size();++b)
        for (std::size_t a=0;a<body["state"]["financial"]["banks"][b]["accounts"].size();++a)
            if (body["state"]["financial"]["banks"][b]["accounts"][a]["kind"] == "player") { bankIndex=b;accountIndex=a; }
    for (const auto field : {"balance","loan","logs"}) {
        bad = body; bad["state"]["financial"]["banks"][bankIndex]["accounts"][accountIndex].erase(field); reject(bad);
    }
    bad = body; bad["state"]["financial"]["banks"][bankIndex]["accounts"][accountIndex]["person"] = 7; reject(bad);
    bad = body; bad["state"]["financial"]["banks"][bankIndex]["accounts"][accountIndex]["balance"] = -2147483649LL; reject(bad);
    bad = body; bad["state"]["financial"]["banks"][bankIndex]["accounts"][accountIndex]["loan"] = 2147483648LL; reject(bad);
    auto full = old;
    auto &currentBank = *std::ranges::find(full.financial->banks,full.account.bank,&SessionFinancialBank::host);
    auto entries = FinancialBank::restore(currentBank.accounts.entries(),0);
    full.financial->playerAccounts = std::vector<FinancialAccountReference>{{full.account.bank,std::int32_t(full.account.number)}};
    auto &currentComputer = *std::ranges::find(full.companyWorld->computers,full.account.bank,&SessionComputer::address);
    for (std::int32_t number=-1;number>=-255;--number) {
        entries.insert({number,PlayerFinancialAccount{number,-number,{}}});
        const auto key=std::to_string(number);
        currentComputer.records.insertSorted({{"Name",key},{"Password","private-capacity-marker"},
            {"Security","3"},{"Account Number",key}},"Name");
        full.financial->playerAccounts->push_back({full.account.bank,number});
    }
    currentBank.accounts = FinancialBank::restore(entries.entries(),currentBank.accounts.previousNumber());
    const auto fullBytes=encodeSessionRecord(full,content);
    require(decodeSessionRecord(fullBytes,full.profile,content).sameWorld(full),"Maximum Player links failed round trip");
    auto &extraBank = *std::ranges::find(full.financial->banks,Test::companyInternal,&SessionFinancialBank::host);
    extraBank.accounts.insert({INT32_MIN,PlayerFinancialAccount{0,0,{}}});
    auto &extraComputer = *std::ranges::find(full.companyWorld->computers,Test::companyInternal,&SessionComputer::address);
    const auto extraKey=std::to_string(INT32_MIN);
    extraComputer.records.insertSorted({{"Name",extraKey},{"Password","private-capacity-marker"},
        {"Security","3"},{"Account Number",extraKey}},"Name");
    full.financial->playerAccounts->push_back({Test::companyInternal,INT32_MIN});
    rejects([&] { encodeSessionRecord(full,content); },SessionRecordCode::InvalidFields);
    std::cout << "Player account link order, raw balances/logs, alias integrity and body-38 boundary passed\n";
}
void financialRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    state.financial.emplace();
    const auto empty = encodeSessionRecord(state, content);
    auto restored = decodeSessionRecord(empty, state.profile, content);
    require(empty != unknown && restored.financial && restored.financial->banks.empty() &&
                restored.financial->people.empty() && !decodeSessionRecord(unknown, state.profile, content).financial,
            "Unknown and prepared-empty financial facts were conflated");
    Test::addFinancialWorld(state);
    const auto bytes = encodeSessionRecord(state, content);
    restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.sameWorld(state) && restored.financial == state.financial &&
                encodeSessionRecord(restored, content) == bytes,
            "Financial records, account/list order, raw logs or unrelated world changed on reload");
    const FinancialAccountReference current{state.account.bank, std::int32_t(state.account.number)};
    {
        auto named = state;
        auto &records = named.companyWorld->computers[1].records;
        for (const auto number : {"50", "6"})
            require(records.setField(records.first("Account Number", number)->id, "Name", "Shared owner"),
                    "Cannot rename stored bank credentials");
        const auto namedBytes = encodeSessionRecord(named, content);
        const auto namedRestore = decodeSessionRecord(namedBytes, named.profile, content);
        require(namedRestore.sameWorld(named) && namedRestore.financial == state.financial &&
                    namedRestore.companyWorld->computers[1].records == records &&
                    encodeSessionRecord(namedRestore, content) == namedBytes,
                "Named bank credentials lost duplicate names, record order or financial identity on reload");
        for (const auto number : {"50", "missing"}) {
            auto invalid = named;
            auto &bank = invalid.companyWorld->computers[1].records;
            bank.setField(bank.first("Account Number", "6")->id, "Account Number", number);
            rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
        }
    }
    require(restored.financialAccount(current)->balance == state.account.balance &&
                restored.financialAccount(current)->owner == state.profile.registration.name &&
                restored.financialAccount({Test::companyInternal, 50})->owner == "Saved owner é" &&
                restored.financialAccount({Test::companyInternal, 3})->loan == -7 &&
                !restored.financialAccount({Test::companyPublic, 50}),
            "Financial observations normalized raw values, used captions or invented a bank fallback");
    restored.account.balance = 1234;
    restored.account.loan = 4567;
    require(restored.financialAccount(current)->balance == 1234 && restored.financialAccount(current)->loan == 4567 &&
                restored.financial == state.financial,
            "The current-account reference retained a second money owner");
    auto changed = state;
    changed.financial->people[0].currentAccount = 0;
    require(!changed.sameWorld(state), "Financial selection escaped canonical world comparison");
    changed = state;
    auto accounts = changed.financial->banks[0].accounts.entries();
    auto &owned = std::get<OwnedFinancialAccount>(accounts[0].value);
    auto logs = owned.logs.entries();
    logs[0].original->data[2] = "changed original";
    owned.logs = AccessLogBank::restore(logs);
    changed.financial->banks[0].accounts = FinancialBank::restore(accounts, 6);
    require(!changed.sameWorld(state), "Original log changes escaped canonical world comparison");
    changed = state;
    changed.companyWorld->companies[0].publicHost = Test::companyInternal;
    changed.validate(content);
    changed.financial.reset();
    rejects([&] { encodeSessionRecord(changed, content); }, SessionRecordCode::InvalidFields);

    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(body["version"] == 62 && body["state"]["financial"]["banks"][1]["previous_number"].is_null() &&
                body["state"]["financial"]["banks"][1]["accounts"][0].size() == 2,
            "Financial fields used an old body or serialized duplicate current-account money");
    auto legacy = body;
    legacy["version"] = 22; legacyRatings(legacy);
    rejects([&] { decodeSessionRecord(wireFrame(legacy), state.profile, content); }, SessionRecordCode::InvalidFields);
    legacy["state"].erase("financial");
    stripAccessLogs(legacy);
    const auto legacyBytes = wireFrame(legacy);
    auto expected = state;
    expected.financial.reset();
    for (auto &person : expected.population->people) person.ratings.credit.reset();
    const auto old = decodeSessionRecord(legacyBytes, state.profile, content);
    require(old.sameWorld(expected) && !old.financialAccount(current) && wireFrame(legacy) == legacyBytes,
            "Body-22 decoding guessed financial state, generated records or changed accepted facts");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    const std::vector<std::pair<const char *, Json>> invalid{
        {"/state/financial", false}, {"/state/financial/banks", Json::object()},
        {"/state/financial/banks/0/host", "missing"},
        {"/state/financial/banks/0/host", Test::companyPublic},
        {"/state/financial/banks/0/previous_number", 1.0},
        {"/state/financial/banks/0/previous_number", 2147483648LL},
        {"/state/financial/banks/0/accounts/0/number", 50.0},
        {"/state/financial/banks/0/accounts/0/kind", "player"},
        {"/state/financial/banks/0/accounts/0/person", 0},
        {"/state/financial/banks/0/accounts/0/person", 8},
        {"/state/financial/banks/0/accounts/0/person", 9},
        {"/state/financial/banks/0/accounts/0/balance", 2147483648LL},
        {"/state/financial/banks/0/accounts/0/loan", -2147483649LL},
        {"/state/financial/banks/0/accounts/0/logs/0/original", nullptr},
        {"/state/financial/banks/0/accounts/0/logs/0/visible/date", 0},
        {"/state/financial/banks/0/accounts/0/logs/0/visible/type", 6.0},
        {"/state/financial/banks/0/accounts/0/logs/0/visible/data", Json::array({"one", "two"})},
        {"/state/financial/banks/0/accounts/0/logs/0/visible/data/0", false},
        {"/state/financial/banks/0/accounts/0/logs/0/original/owner", std::string(128, 'x')},
        {"/state/financial/banks/1/accounts/0/balance", 99},
        {"/state/financial/people/0/person", 8},
        {"/state/financial/people/0/person", 9},
        {"/state/financial/people/0/credit_rating", 1.0},
        {"/state/financial/people/0/current_account", nullptr},
        {"/state/financial/people/0/current_account", 2},
        {"/state/financial/people/0/current_account", 0.0},
        {"/state/financial/people/0/accounts/0/bank", state.account.bank},
        {"/state/financial/people/0/accounts/0/number", 3},
        {"/state/financial/people/0/accounts/0/number", "6"},
        {"/state/company_world/computers/1/security/type", 2},
        {"/state/company_world/computers/1/records/entries/1/fields/Account Number", "050"},
        {"/state/initialized_world", nullptr},
    };
    for (const auto &[path, value] : invalid) {
        auto forged = body;
        forged[Json::json_pointer(path)] = value;
        try { reject(forged); }
        catch (const std::exception &) { throw std::runtime_error(std::string("Financial wire rejection failed at ") + path); }
    }
    auto forged = body; forged["state"].erase("financial"); reject(forged);
    forged = body; forged["state"]["financial"]["banks"][0]["accounts"][0] =
        {{"number", 50}, {"kind", "current"}}; reject(forged);
    forged = body; forged["state"]["financial"]["banks"][1]["accounts"][0] =
        {{"number", state.account.number}, {"kind", "owned"}, {"person", 7},
         {"balance", state.account.balance}, {"loan", state.account.loan}, {"logs", Json::array()}}; reject(forged);
    forged = body; forged["state"]["financial"]["banks"][0].erase("previous_number"); reject(forged);
    forged = body; forged["state"]["financial"]["banks"].push_back(forged["state"]["financial"]["banks"][0]); reject(forged);
    forged = body; forged["state"]["financial"]["people"][0]["accounts"][1] =
        forged["state"]["financial"]["people"][0]["accounts"][0]; reject(forged);
    forged = body; forged["state"]["financial"]["people"][0]["accounts"].erase(1);
    forged["state"]["financial"]["people"][0]["current_account"] = 0; reject(forged);
    forged = body; forged["state"]["financial"]["banks"][0]["accounts"][0]["logs"] =
        Json(std::vector<Json>(AccessLogBank::maxSlots + 1, {{"visible", nullptr}, {"original", nullptr}})); reject(forged);
    require(encodeSessionRecord(state, content) == bytes, "Malformed financial wire changed the caller's world");
}
void accessLogRecords(SessionState state, const ContentSet &content, const std::filesystem::path &destination) {
    state.generation = 1;
    Test::addFinancialWorld(state);
    const auto unknown = encodeSessionRecord(state, content);
    auto &computer = state.companyWorld->computers[0];
    computer.logs.emplace();
    const auto empty = encodeSessionRecord(state, content);
    require(empty != unknown && decodeSessionRecord(empty, state.profile, content).findComputer(computer.address)->logs &&
                !decodeSessionRecord(unknown, state.profile, content).findComputer(computer.address)->logs,
            "Unknown and prepared-empty computer log banks were conflated");
    computer.logs = Test::accessLogBank(state.date);
    state.companyWorld->computers[1].logs.emplace();
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes &&
                restored.financial == state.financial && restored.account == state.account,
            "Computer log round trip changed sparse evidence, financial logs or unrelated world facts");
    auto changed = state;
    auto pairs = changed.companyWorld->computers[0].logs->entries();
    pairs[0].original->data[2] = "original changed";
    changed.companyWorld->computers[0].logs = AccessLogBank::restore(pairs);
    require(!changed.sameWorld(state) && state.companyWorld->computers[0].logs->entries()[0].original->data[2] == "",
            "Original evidence escaped the world gate or aliased another bank");
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
            {"/state/company_world/computers/0/logs", false},
            {"/state/company_world/computers/0/logs", Json::object()},
            {"/state/company_world/computers/0/logs/0/original", nullptr},
            {"/state/company_world/computers/0/logs/0/visible/date", 0},
            {"/state/company_world/computers/0/logs/0/visible/type", 5.0},
            {"/state/company_world/computers/0/logs/0/visible/suspicious", 2147483648LL},
            {"/state/company_world/computers/0/logs/0/visible/source", std::string(24, 'x')},
            {"/state/company_world/computers/0/logs/0/original/owner", std::string(128, 'x')},
            {"/state/company_world/computers/0/logs/0/visible/data", Json::array({"one"})},
            {"/state/company_world/computers/0/logs/0/visible/data/1", false},
            {"/state/company_world/computers/0/logs/0/visible/data/2", std::string("x\0y", 3)},
            {"/state/company_world/computers/0/logs/0/original/data/0", std::string(AccessLogBank::maxDataBytes + 1, 'x')},
            {"/state/company_world/computers/0/logs", Json(std::vector<Json>(AccessLogBank::maxSlots + 1,
                                                                            {{"visible", nullptr}, {"original", nullptr}}))}}) {
        auto invalid = body;
        invalid[Json::json_pointer(path)] = value;
        reject(invalid);
    }
    auto invalid = body; invalid["state"]["company_world"]["computers"][0].erase("logs"); reject(invalid);
    invalid = body; invalid["state"]["company_world"]["computers"][0]["logs"][0]["extra"] = 0; reject(invalid);
    auto legacy = body; legacy["version"] = 24; legacyRatings(legacy); reject(legacy);
    stripAccessLogs(legacy);
    auto expected = state;
    for (auto &entry : expected.companyWorld->computers) entry.logs.reset();
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(old.sameWorld(expected) && old.financial == state.financial && old.date == state.date &&
                old.randomSeed == state.randomSeed,
            "Body-24 decode generated access logs or changed existing financial/world facts");
    std::ofstream output(destination, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    output.close(); require(!output.fail(), "Could not write access-log fixture");
    std::cout << "Computer log unknown/empty, paired evidence, malformed wire and body-24 conversion passed\n";
}
void inspectAccessLogs(const ContentSet &content, const std::filesystem::path &path) {
    OnboardingProfile agent{{"Agent", "M9-private-secret"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Cannot read access-log fixture");
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    const auto state = decodeSessionRecord(bytes, agent, content);
    require(state.findComputer(Test::companyPublic)->logs == Test::accessLogBank(state.date) &&
                state.findComputer(Test::companyInternal)->logs &&
                state.findComputer(Test::companyInternal)->logs->entries().empty() &&
                !state.findComputer(state.account.bank)->logs && encodeSessionRecord(state, content) == bytes,
            "Fresh-process decoding lost sparse originals or unknown/empty banks");
    std::cout << "Fresh-process computer access-log inspection passed\n";
}
void companyWorldRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    state.playerConvictions.reset();
    for (auto &mission : state.missions) mission.contactTerms.reset();
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).companyWorld,
            "Unknown ordinary world became known empty");
    state.companyWorld.emplace();
    const auto empty = encodeSessionRecord(state, content);
    const auto emptyWorld = decodeSessionRecord(empty, state.profile, content).companyWorld;
    require(empty != unknown && emptyWorld && emptyWorld->companies.empty() && emptyWorld->computers.empty(),
            "Known-empty ordinary world did not survive serialization");
    state.companyWorld->companies.push_back({"Fixture Research", "internal@Fixture Research.net", "234.773.0.666",
                                            2, 20, -10, 15, false});
    state.companyWorld->computers = {
        {"128.185.0.4", "Fixture Research Internal Services Machine", "Fixture Research",
            {2, 15, 3, {{4, 1, true, false}, {1, 2, false, false}}}, 45, false, true,
            Test::accountRecords({{"admin", "company-private-password", 1}, {"readonly", "second-private-password", 10}})},
        {"234.773.0.666", "Fixture Research Public Access Server", "Fixture Research", {1, -1, 0, {}},
            0, true, false, {}}};
    auto &records = state.companyWorld->computers[0].records;
    const auto removed = records.append({{"Name", "Retired"}});
    records.erase(removed);
    records.append({{"Name", "admin"}, {"College", ""}, {"Other", "Résumé\r\n"}});
    records.append({{"Name", "admin"}, {"College", "duplicate names remain data"}});
    for (auto &host : state.hosts)
        if (host.address == "128.185.0.4" || host.address == "234.773.0.666") host.targetable = true;
    const auto encoded = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.companyWorld == state.companyWorld && encodeSessionRecord(restored, content) == encoded &&
                restored.date == state.date && restored.randomSeed == state.randomSeed && restored.links == state.links,
            "Company/computer facts, order, credentials or unrelated world state changed on reload");
    auto value = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(value["version"] == 62, "Ordinary world fields were written under an old record version");
    auto accountOnly = state;
    accountOnly.companyWorld->computers[0].records =
        Test::accountRecords({{"admin", "company-private-password", 1}, {"readonly", "second-private-password", 10}});
    for (unsigned version = 10; version <= 14; ++version) {
        auto previous = value;
        previous["version"] = version; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world"); previous["state"].erase("social_security");
        previous["state"].erase("population");
        if (version < 13) Test::stripContactFacts(previous);
        if (version == 10) previous["state"].erase("world_schedule");
        auto &computers = previous["state"]["company_world"]["computers"];
        computers[0]["accounts"] = Json::array({
            {{"name", "admin"}, {"password", "company-private-password"}, {"security", 1}},
            {{"name", "readonly"}, {"password", "second-private-password"}, {"security", 10}}});
        computers[1]["accounts"] = Json::array();
        for (auto &computer : computers) computer.erase("records");
        const auto framed = wireFrame(previous);
        const auto converted = decodeSessionRecord(framed, state.profile, content);
        require(converted.companyWorld == accountOnly.companyWorld && converted.randomSeed == state.randomSeed &&
                    converted.date == state.date && wireFrame(previous) == framed,
                "Legacy account conversion changed order/credentials/RNG or generated domain records");
        computers[0]["accounts"][1]["name"] = "admin";
        rejects([&] { decodeSessionRecord(wireFrame(previous), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    auto legacy = value;
    legacy["version"] = 9; legacyRatings(legacy); stripCriminalStorage(legacy); legacy["state"].erase("initialized_world"); legacy["state"].erase("social_security"); Test::stripContactFacts(legacy);
    legacy["state"].erase("population");
    legacy["state"].erase("company_world");
    legacy["state"].erase("world_schedule");
    const auto old = wireFrame(legacy);
    const auto converted = decodeSessionRecord(old, state.profile, content);
    require(!converted.companyWorld && converted.randomSeed == state.randomSeed && converted.date == state.date &&
                converted.missions == state.missions && converted.loanInterestNext == state.loanInterestNext,
            "Body-9 decode ran world initialization or changed existing facts");
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    const std::vector<std::pair<const char *, Json>> invalid{
        {"/state/company_world/companies/0/name", ""},
        {"/state/company_world/companies/0/name", std::string(64, 'X')},
        {"/state/company_world/companies/0/mailbox", "PLAYER"},
        {"/state/company_world/companies/0/mailbox", "Agent"},
        {"/state/company_world/companies/0/public_host", "128.185.0.4"},
        {"/state/company_world/companies/0/size", -1},
        {"/state/company_world/companies/0/type", -1},
        {"/state/company_world/companies/0/growth", 1.5},
        {"/state/company_world/companies/0/alignment", 2147483648LL},
        {"/state/company_world/companies/0/mailbox_targetable", 0},
        {"/state/company_world/computers/0/address", "absent-host"},
        {"/state/company_world/computers/0/company", "Missing company"},
        {"/state/company_world/computers/0/name", std::string("bad\0name", 8)},
        {"/state/company_world/computers/0/running", 1},
        {"/state/company_world/computers/0/externally_open", "yes"},
        {"/state/company_world/computers/0/login_difficulty", -1},
        {"/state/company_world/computers/0/records/entries/0/fields/Password", ""},
        {"/state/company_world/computers/0/records/entries/0/fields/Password", std::string(64, 'P')},
        {"/state/company_world/computers/0/records/entries/0/fields/Security", "-1"},
        {"/state/company_world/computers/0/records/entries/0/fields/Security", "01"},
        {"/state/company_world/computers/0/records/entries/0/fields/Security", 1},
        {"/state/company_world/computers/0/records/entries/1/fields/Name", "admin"},
        {"/state/company_world/computers/0/records/entries/0/id", 0},
        {"/state/company_world/computers/0/records/entries/1/id", 1},
        {"/state/company_world/computers/0/records/entries/0/id", 1.0},
        {"/state/company_world/computers/0/records/entries/0/fields/", "empty key"},
        {"/state/company_world/computers/0/records/entries/0/fields/Name", nullptr},
        {"/state/company_world/computers/0/records/entries/2/fields/Other", std::string(32769, 'X')},
        {"/state/company_world/computers/0/records/entries/2/extra", true},
        {"/state/company_world/computers/0/records/next_id", 0},
        {"/state/company_world/computers/0/records/next_id", 5},
        {"/state/company_world/computers/0/records/next_id", 6.0},
        {"/state/company_world/computers/0/records/extra", true},
        {"/state/company_world/computers/0/accounts", Json::array()},
        {"/state/company_world/computers/0/security/action", 32},
        {"/state/company_world/computers/0/security/type", -1},
        {"/state/company_world/computers/0/security/systems/0/level", -1},
        {"/state/company_world/computers/0/security/systems/0/enabled", 1},
        {"/state/company_world/computers/0/security/systems/0/bypassed", true},
        {"/state/company_world/computers/0/extra", "unexpected"},
        {"/state/company_world/extra", nullptr},
    };
    for (const auto &[path, bad] : invalid) {
        auto changed = value;
        changed[Json::json_pointer(path)] = bad;
        try { reject(changed); }
        catch (const std::exception &) { throw std::runtime_error(std::string("Company wire rejection failed at ") + path); }
    }
    for (const auto duplicate : {"companies", "computers"}) {
        auto changed = value;
        auto &list = changed["state"]["company_world"][duplicate];
        list.push_back(list[0]);
        reject(changed);
    }
    auto missing = value;
    missing["state"].erase("company_world");
    reject(missing);
    auto unknownTargetability = state;
    for (auto &host : unknownTargetability.hosts)
        if (host.address == "128.185.0.4") host.targetable.reset();
    rejects([&] { encodeSessionRecord(unknownTargetability, content); }, SessionRecordCode::InvalidFields);
    auto bypassed = state;
    bypassed.companyWorld->computers[0].security.systems[0].bypassed = true;
    rejects([&] { encodeSessionRecord(bypassed, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Company/computer facts roundtrip and malformed-reference/credential checks passed\n";
}
void populationRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    Test::addCompanyWorld(state);
    const auto unknown = encodeSessionRecord(state, content);
    state.population.emplace();
    const auto empty = encodeSessionRecord(state, content);
    const auto emptyState = decodeSessionRecord(empty, state.profile, content);
    require(unknown != empty && emptyState.population && emptyState.population->people.empty() &&
                !emptyState.population->academicHost && emptyState.population->nextPersonId == 1,
            "Unknown and known-empty population facts were conflated");
    auto previous = Json::parse(unknown.begin() + 8, unknown.end() - 4);
    previous["version"] = 15; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world"); previous["state"].erase("social_security");
    previous["state"].erase("population");
    const auto old = decodeSessionRecord(wireFrame(previous), state.profile, content);
    require(!old.population && old.companyWorld == state.companyWorld && old.randomSeed == state.randomSeed &&
                old.date == state.date && old.missions == state.missions,
            "Body-15 inspection generated people/records or changed known world facts");

    state.companyWorld->companies.push_back({"Zoë Smith", "", "", 0, 0, 0, 0, false});
    state.companyWorld->companies.push_back({"Other Owner", "", "", 0, 0, 0, 0, false});
    for (const auto &[address, name, type] : {
            std::tuple{"10.9.8.7", "Zoë Smith's Personal Computer", 16},
            std::tuple{"(01234)567890", "Zoë Smith's Voice Phone System", 32}}) {
        auto host = state.hosts.back();
        host.address = address; host.files.reset(); host.targetable = false; host.listed = false;
        host.name.arguments["company"] = host.owner.arguments["company"] = std::string("Zoë Smith");
        state.hosts.push_back(std::move(host));
        state.companyWorld->computers.push_back({address, name, "Zoë Smith", {type, 0, 1, {}}, 0, true, true, {}});
    }
    state.population = SessionPopulation{12, {
        {9, "Zoë Smith", "10.9.8.7", Test::companyInternal, "(01234)567890", 21, 2, 3, true,
            SessionAgentFacts{"Alias % {name}"}, {.uplink=7}},
        {3, "Another Human", "127.0.0.1", "10.9.8.7", "(01234)567890", 16, 0, 0, false, {}}}, Test::companyInternal};
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.population == state.population && restored.companyWorld == state.companyWorld &&
                restored.randomSeed == state.randomSeed && restored.date == state.date &&
                encodeSessionRecord(restored, content) == bytes,
            "Personal owners, ordered people, IDs, independent host references or agent facts changed on reload");
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/population/next_person_id", 0},
        {"/state/population/next_person_id", 9},
        {"/state/population/next_person_id", 12.0},
        {"/state/population/next_person_id", std::uint64_t(UINT32_MAX) + 1},
        {"/state/population/academic_host", "missing"},
        {"/state/population/academic_host", "127.0.0.1"},
        {"/state/population/academic_host", ""},
        {"/state/population/academic_host", false},
        {"/state/population/people", Json::object()},
        {"/state/population/people/0/id", 0},
        {"/state/population/people/0/id", 12},
        {"/state/population/people/0/id", 9.0},
        {"/state/population/people/1/id", 9},
        {"/state/population/people/0/name", ""},
        {"/state/population/people/0/name", "PLAYER"},
        {"/state/population/people/0/name", std::string(128, 'N')},
        {"/state/population/people/0/name", std::string("bad\0name", 8)},
        {"/state/population/people/1/name", "Zoë Smith"},
        {"/state/population/people/0/local_host", "missing"},
        {"/state/population/people/0/remote_host", "missing"},
        {"/state/population/people/0/phone", "missing"},
        {"/state/population/people/0/age", -1},
        {"/state/population/people/0/age", 151},
        {"/state/population/people/0/age", 21.0},
        {"/state/population/people/0/photo", -1},
        {"/state/population/people/0/voice", -1},
        {"/state/population/people/0/targetable", 1},
        {"/state/population/people/0/agent", false},
        {"/state/population/people/0/agent/handle", ""},
        {"/state/population/people/0/agent/handle", std::string(64, 'H')},
        {"/state/population/people/0/ratings/uplink", -1},
        {"/state/population/people/0/ratings/uplink", 2147483648LL},
        {"/state/population/people/0/agent/extra", 1},
        {"/state/population/people/0/extra", 1},
        {"/state/population/extra", 1},
        {"/state/company_world/companies/1/mailbox_targetable", true}}) {
        auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
    }
    auto missing = body; missing["state"].erase("population"); reject(missing);
    missing = body; missing["state"]["population"].erase("academic_host"); reject(missing);
    missing = body; missing["state"]["population"]["people"][0].erase("agent"); reject(missing);
    auto tooMany = body;
    tooMany["state"]["population"]["people"] = std::vector<Json>(257, body["state"]["population"]["people"][0]);
    reject(tooMany);
    auto exhausted = body; exhausted["state"]["population"]["next_person_id"] = UINT32_MAX;
    require(decodeSessionRecord(wireFrame(exhausted), state.profile, content).population->nextPersonId == UINT32_MAX,
            "Inspection wrapped or reset an exhausted person counter");
    auto legacy = body; legacy["version"] = 15; legacyRatings(legacy); stripCriminalStorage(legacy); legacy["state"].erase("initialized_world"); legacy["state"].erase("social_security"); reject(legacy);
    legacy["state"].erase("population"); reject(legacy);
    auto invalidUtf8 = state; invalidUtf8.population->people[0].name = std::string(1, char(0xff));
    rejects([&] { encodeSessionRecord(invalidUtf8, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Population identities/host references, personal owners and body-15 boundaries passed\n";
}
void socialSecurityRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    Test::addCompanyWorld(state);
    state.population = SessionPopulation{1, {}, Test::companyPublic};
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).socialSecurity,
            "Unknown social preparation became known absent");
    state.socialSecurity.emplace();
    const auto absent = encodeSessionRecord(state, content);
    const auto noRole = decodeSessionRecord(absent, state.profile, content);
    require(unknown != absent && noRole.socialSecurity && !noRole.socialSecurity->host &&
                noRole.randomSeed == state.randomSeed && noRole.companyWorld == state.companyWorld,
            "Known-absent social role did not survive unchanged");
    state.socialSecurity->host = Test::companyInternal;
    auto &bank = state.companyWorld->computers[1].records;
    const auto retired = bank.append({{"Name", "retired"}}); bank.erase(retired);
    bank.append({{"Name", "Zoë Human"}, {"Social Security", "Lua-number"}, {"D.O.B", "custom date"},
        {"Marital Status", ""}, {"Personal Status", "Lua status\r\n"}});
    const auto encoded = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.socialSecurity == state.socialSecurity && restored.companyWorld == state.companyWorld &&
                restored.population == state.population && restored.randomSeed == state.randomSeed &&
                restored.date == state.date && restored.missions == state.missions &&
                encodeSessionRecord(restored, content) == encoded,
            "Social role, canonical bank identity/fields or unrelated world facts changed");
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 &&
                body["state"]["social_security"] == Json{{"host", Test::companyInternal}},
            "Social role used an old body or duplicate bank representation");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/social_security", false}, {"/state/social_security", Json::array()},
        {"/state/social_security", "not-an-object"}, {"/state/social_security/host", false},
        {"/state/social_security/host", 1}, {"/state/social_security/host", ""},
        {"/state/social_security/host", "missing"}, {"/state/social_security/host", "127.0.0.1"},
        {"/state/social_security/host", Test::companyPublic},
        {"/state/social_security/host", std::string("bad\0role", 8)},
        {"/state/social_security/extra", "unsupported"}}) {
        auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
    }
    auto missing = body; missing["state"].erase("social_security"); reject(missing);
    missing = body; missing["state"]["social_security"].erase("host"); reject(missing);
    for (const auto version : {16, 17}) {
        auto previous = body; previous["version"] = version; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world");
        reject(previous);
        previous["state"].erase("social_security");
        const auto old = decodeSessionRecord(wireFrame(previous), state.profile, content);
        auto expected = state; expected.socialSecurity.reset();
        require(!old.socialSecurity && encodeSessionRecord(old, content) == encodeSessionRecord(expected, content),
                "Legacy inspection inferred a social role or rewrote records/RNG");
    }
    auto invalid = state; invalid.socialSecurity->host = std::string(1, char(0xff));
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Social unknown/absent/role, canonical banks, malformed references and legacy boundaries passed\n";
}
void initializedWorldRecords(SessionState state, const ContentSet &content) {
    using Role = InitializedComputerRole;
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).initializedWorld,
            "Unknown initialized preparation became known");
    state.initializedWorld.emplace();
    const auto empty = encodeSessionRecord(state, content);
    auto restored = decodeSessionRecord(empty, state.profile, content);
    require(empty != unknown && restored.initializedWorld && restored.initializedWorld->roles.empty() &&
                !restored.companyWorld && restored.randomSeed == state.randomSeed,
            "Known-empty initialized preparation generated a company world or RNG");
    auto sparse = restored;
    Test::addCompanyWorld(sparse);
    sparse.initializedWorld->roles.emplace(Role::InterNic, Test::companyInternal);
    const auto sparseBytes = encodeSessionRecord(sparse, content);
    require(decodeSessionRecord(sparseBytes, state.profile, content).initializedWorld == sparse.initializedWorld,
            "Custom sparse roles inferred missing roles, addresses or computer types");
    Test::addCompanyWorld(state);
    state.population.emplace(); state.socialSecurity.emplace();
    const std::vector<std::pair<Role, std::string>> roles{
        {Role::Gateway, "127.0.0.1"}, {Role::InterNic, "458.615.48.651"},
        {Role::UplinkPublic, "234.773.0.666"}, {Role::UplinkInternal, "128.185.0.8"},
        {Role::UplinkTest, "128.185.0.4"}, {Role::PlayerBank, state.account.bank}};
    for (const auto &[role, address] : roles) {
        auto host = std::ranges::find(state.hosts, address, &SessionHost::address);
        require(host != state.hosts.end(), "Missing initialized fixture host");
        host->targetable = false;
        const auto name = std::string(initializedComputerRoleName(role));
        require(initializedComputerRole(name) == role, "Unstable initialized role spelling");
        state.initializedWorld->roles.emplace(role, address);
        state.companyWorld->computers.push_back({address, "Lua " + name, "Fixture Company",
            {role == Role::PlayerBank ? 8 : 0, 5, 9, {{1, 5, false, false}, {4, 5, true, false}}},
            300, true, true, {}});
    }
    state.companyWorld->companies.front().publicHost = "234.773.0.666";
    auto &bank = state.companyWorld->computers[5].records;
    const auto retired = bank.append({{"Name", "retired"}}); bank.erase(retired);
    bank.append({{"Name", state.profile.registration.name}, {"Password", "fixture-only"},
                 {"Security", "5"}, {"Account Number", std::to_string(state.account.number)}});
    const auto encoded = encodeSessionRecord(state, content);
    restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.initializedWorld == state.initializedWorld && restored.companyWorld == state.companyWorld &&
                restored.population == state.population && restored.socialSecurity == state.socialSecurity &&
                restored.gateway == state.gateway && restored.account == state.account &&
                restored.randomSeed == state.randomSeed && restored.date == state.date &&
                restored.codes == state.codes && restored.missions == state.missions &&
                restored.worldSchedule == state.worldSchedule && encodeSessionRecord(restored, content) == encoded,
            "Initialized roles changed canonical banks, missing Created, identities, flags or existing world data");
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && body["state"]["initialized_world"]["roles"].size() == 6 &&
                body["state"]["initialized_world"]["roles"]["gateway"] == "127.0.0.1",
            "Initialized facts were duplicated or written under an old body");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/initialized_world", false}, {"/state/initialized_world", Json::array()},
        {"/state/initialized_world/extra", "unsupported"}, {"/state/initialized_world/roles", nullptr},
        {"/state/initialized_world/roles", Json::array()}, {"/state/initialized_world/roles/unknown", "127.0.0.1"},
        {"/state/initialized_world/roles/gateway", ""}, {"/state/initialized_world/roles/gateway", false},
        {"/state/initialized_world/roles/gateway", "missing"},
        {"/state/initialized_world/roles/gateway", std::string("bad\0role", 8)},
        {"/state/initialized_world/roles/gateway", Test::companyInternal},
        {"/state/initialized_world/roles/internic", "127.0.0.1"},
        {"/state/initialized_world/roles/internic", "128.185.0.4"},
        {"/state/initialized_world/roles/player-bank", Test::companyInternal},
        {"/state/population/academic_host", "128.185.0.4"},
        {"/state/social_security", {{"host", "128.185.0.8"}}},
        {"/state/hosts/0/files", body["state"]["gateway"]["files"]}}) {
        auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
    }
    for (const auto &[role, address] : roles) {
        auto collision = body;
        collision["state"]["criminal"] = {{"host", address}};
        reject(collision);
    }
    auto invalid = body; invalid["state"].erase("initialized_world"); reject(invalid);
    invalid = body; invalid["state"]["initialized_world"].erase("roles"); reject(invalid);
    invalid = body; invalid["state"]["initialized_world"]["roles"].erase("gateway"); reject(invalid);
    invalid = body; invalid["state"]["initialized_world"]["roles"].erase("uplink-public"); reject(invalid);
    for (const auto version : {18, 19}) {
        // Historical inspection leaves independent preparation unknown.
        auto previous = Json::parse(unknown.begin() + 8, unknown.end() - 4);
        previous["version"] = version; legacyRatings(previous); stripCriminalStorage(previous);
        reject(previous);
        previous["state"].erase("initialized_world");
        const auto old = decodeSessionRecord(wireFrame(previous), state.profile, content);
        require(!old.initializedWorld && encodeSessionRecord(old, content) == unknown,
                "Legacy decode inferred initialized roles or changed existing facts");
        previous = body; previous["version"] = version; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world");
        reject(previous);
    }
    auto badRole = state;
    badRole.initializedWorld->roles.emplace(static_cast<Role>(99), "unused");
    rejects([&] { encodeSessionRecord(badRole, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Initialized unknown/empty/roles, canonical owners and legacy/malformed boundaries passed\n";
}
void criminalDatabaseRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).criminal,
            "Unknown criminal preparation became known absent");
    state.criminal.emplace();
    const auto absent = encodeSessionRecord(state, content);
    auto restored = decodeSessionRecord(absent, state.profile, content);
    require(absent != unknown && restored.criminal && !restored.criminal->host && !restored.companyWorld &&
                restored.randomSeed == state.randomSeed,
            "Known-absent criminal role generated a computer or changed RNG");
    Test::addCompanyWorld(state);
    state.criminal->host = Test::companyInternal;
    auto &computer = state.companyWorld->computers[1];
    computer.loginDifficulty = 123;
    computer.cypherDifficulty = 456;
    auto &bank = computer.records;
    const auto retired = bank.append({{"Name", "retired"}}); bank.erase(retired);
    bank.append({{"Name", state.profile.registration.name}, {"Convictions", "Lua history é\r\n"}});
    // The compatibility carrier has no new projection rule in this storage slice.
    state.playerConvictions = "Legacy history";
    const auto encoded = encodeSessionRecord(state, content);
    restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.criminal == state.criminal && restored.companyWorld == state.companyWorld &&
                restored.playerConvictions == state.playerConvictions && encodeSessionRecord(restored, content) == encoded,
            "Criminal role, distinct difficulties, bank identities or raw history changed on reload");
    auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && body["state"]["criminal"] == Json{{"host", Test::companyInternal}} &&
                body["state"]["company_world"]["computers"][0]["cypher_difficulty"].is_null(),
            "Criminal storage used an old body or inferred missing cypher setup");
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/criminal", false}, {"/state/criminal", Json::array()},
        {"/state/criminal", "not-an-object"}, {"/state/criminal/host", false},
        {"/state/criminal/host", 1}, {"/state/criminal/host", ""},
        {"/state/criminal/host", "missing"}, {"/state/criminal/host", "127.0.0.1"},
        {"/state/criminal/host", std::string("bad\0role", 8)}, {"/state/criminal/extra", true},
        {"/state/population", {{"next_person_id", 1}, {"people", Json::array()}, {"academic_host", Test::companyInternal}}},
        {"/state/social_security", {{"host", Test::companyInternal}}},
        {"/state/initialized_world", {{"roles", {{"internic", Test::companyInternal}}}}},
        {"/state/company_world/computers/1/cypher_difficulty", -1},
        {"/state/company_world/computers/1/cypher_difficulty", 1.0},
        {"/state/company_world/computers/1/cypher_difficulty", true},
        {"/state/company_world/computers/1/cypher_difficulty", "180"},
        {"/state/company_world/computers/1/cypher_difficulty", 2147483648LL},
        {"/state/company_world/computers/1/cypher_difficulty", Json::object()}}) {
        auto changed = body; changed[Json::json_pointer(path)] = value; reject(changed);
    }
    auto missing = body; missing["state"].erase("criminal"); reject(missing);
    missing = body; missing["state"]["criminal"].erase("host"); reject(missing);
    missing = body; missing["state"]["company_world"]["computers"][0].erase("cypher_difficulty"); reject(missing);
    for (const auto difficulty : {0, INT32_MAX}) {
        auto boundary = body; boundary["state"]["company_world"]["computers"][1]["cypher_difficulty"] = difficulty;
        require(decodeSessionRecord(wireFrame(boundary), state.profile, content).findComputer(Test::companyInternal)->cypherDifficulty == difficulty,
                "Valid cypher difficulty boundary changed");
    }
    auto legacy = body; legacy["version"] = 20; legacyRatings(legacy); reject(legacy);
    legacy["state"].erase("criminal"); reject(legacy);
    stripCriminalStorage(legacy);
    const auto bytes = wireFrame(legacy);
    const auto old = decodeSessionRecord(bytes, state.profile, content);
    auto expected = state; expected.criminal.reset();
    for (auto &entry : expected.companyWorld->computers) entry.cypherDifficulty.reset();
    require(!old.criminal && encodeSessionRecord(old, content) == encodeSessionRecord(expected, content) &&
                wireFrame(legacy) == bytes,
            "Body-20 inspection inferred criminal role/difficulty or changed known facts");
    auto invalid = state; invalid.companyWorld->computers[1].cypherDifficulty = -1;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.criminal->host = std::string(1, char(0xff));
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Criminal unknown/absent/role, independent cypher setup and legacy/malformed boundaries passed\n";
}
void passwordChallengeRecords(SessionState state, const ContentSet &content) {
    state.generation = 1; Test::addCompanyWorld(state);
    const auto original = encodeSessionRecord(state, content);
    auto &computer = state.companyWorld->computers[1];
    auto unknown = Json::parse(original.begin()+8, original.end()-4);
    require(unknown["version"] == 62 && !unknown["state"]["company_world"]["computers"][1].contains("password_challenge"),
            "Unknown password challenge was captured while encoding");
    for (const auto &password : std::vector<std::string>{"", "word", "quote ' Unicode é", std::string(63,'x')}) {
        for (const auto difficulty : {INT32_MIN, -1, 0, 70, 300, INT32_MAX}) {
            computer.passwordChallenge = SessionPasswordChallenge{password, difficulty};
            const auto encoded = encodeSessionRecord(state, content);
            const auto restored = decodeSessionRecord(encoded, state.profile, content);
            require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded && encoded != original,
                    "Password-only secret/difficulty changed on round trip or merged with unknown state");
            auto retained = restored; retained.companyWorld->computers[1].passwordChallenge.reset();
            require(encodeSessionRecord(retained, content) == original,
                    "Password challenge storage changed account records, cypher, logs, RNG or another world fact");
        }
    }
    auto changed = state; changed.companyWorld->computers[1].passwordChallenge->password = "changed";
    require(!changed.sameWorld(state), "Password secret changes escaped the complete-world guard");
    changed = state; --changed.companyWorld->computers[1].passwordChallenge->difficulty;
    require(!changed.sameWorld(state), "Password difficulty changes escaped the complete-world guard");
    computer.passwordChallenge = SessionPasswordChallenge{"gate-private-marker",70};
    const auto encoded = encodeSessionRecord(state, content);
    auto body = Json::parse(encoded.begin()+8,encoded.end()-4);
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value),state.profile,content); },SessionRecordCode::InvalidFields);
    };
    for (const auto &[path,value] : std::vector<std::pair<const char *,Json>>{
        {"/password_challenge",false},{"/password_challenge",Json::array()},
        {"/password_challenge/password",false},{"/password_challenge/password",1},
        {"/password_challenge/password",std::string(64,'x')},{"/password_challenge/password",std::string("a\0b",3)},
        {"/password_challenge/difficulty",false},{"/password_challenge/difficulty",1.0},
        {"/password_challenge/difficulty","70"},{"/password_challenge/difficulty",2147483648LL},
        {"/password_challenge/difficulty",-2147483649LL},{"/password_challenge/extra",1}}) {
        auto malformed = body;
        malformed["state"]["company_world"]["computers"][1][Json::json_pointer(path)] = value; reject(malformed);
    }
    for (const auto key : {"password","difficulty"}) {
        auto malformed = body; malformed["state"]["company_world"]["computers"][1]["password_challenge"].erase(key); reject(malformed);
    }
    auto null = unknown; null["state"]["company_world"]["computers"][1]["password_challenge"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(null),state.profile,content),content) == original,
            "Explicit unknown password challenge was not canonicalized to omission");
    body["version"] = 29; legacyRatings(body); reject(body);
    body["state"]["company_world"]["computers"][1].erase("password_challenge");
    auto legacy = decodeSessionRecord(wireFrame(body),state.profile,content);
    require(encodeSessionRecord(legacy,content) == original && legacy.randomSeed == state.randomSeed,
            "Body-29 decode invented credentials/difficulty or consumed RNG");
    for (const auto &password : {std::string(64,'x'),std::string("a\0b",3),std::string(1,char(0xff))}) {
        computer.passwordChallenge->password = password;
        rejects([&] { encodeSessionRecord(state,content); },SessionRecordCode::InvalidFields);
    }
    std::cout << "Password-only unknown/empty/UTF-8/signed difficulty, strict wire, world guards and legacy boundary passed\n";
}
void highSecurityRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    Test::addCompanyWorld(state);
    const auto unknown = encodeSessionRecord(state, content);
    const auto uncaptured = decodeSessionRecord(unknown, state.profile, content);
    require(!uncaptured.highSecurityHacks &&
                std::ranges::all_of(uncaptured.companyWorld->computers, [](const auto &computer) { return !computer.highSecurity; }),
            "Uncaptured challenges or historical score were initialized by decoding");
    auto &computer = state.companyWorld->computers[1];
    computer.cypherDifficulty = 180;
    const auto original = state;
    for (const auto &challenges : std::vector<std::vector<SessionSecurityChallenge>>{
            {}, {{SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}},
            {{SecurityChallengeKind::Cypher, 1}, {SecurityChallengeKind::Password, 10}},
            {{SecurityChallengeKind::Password, 4}, {SecurityChallengeKind::Cypher, 1}},
            {{SecurityChallengeKind::Password, 0}}, {{SecurityChallengeKind::Cypher, INT32_MAX}},
            {{SecurityChallengeKind::Voice, 1}},
            {{SecurityChallengeKind::Password, 4}, {SecurityChallengeKind::Voice, 1}, {SecurityChallengeKind::Cypher, 3}},
            {{SecurityChallengeKind::Cypher, 10}, {SecurityChallengeKind::Voice, INT32_MAX}, {SecurityChallengeKind::Password, 0}}}) {
        computer.highSecurity = challenges;
        for (const auto score : {INT32_MIN, -1, 0, INT32_MAX}) {
            state.highSecurityHacks = score;
            const auto encoded = encodeSessionRecord(state, content);
            const auto restored = decodeSessionRecord(encoded, state.profile, content);
            require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded &&
                        restored.randomSeed == original.randomSeed && restored.date == original.date &&
                        restored.companyWorld->computers[1].records == original.companyWorld->computers[1].records,
                    "Challenge order/levels, signed score or unrelated facts changed on round trip");
        }
    }
    auto changed = state; changed.highSecurityHacks = 0;
    require(!changed.sameWorld(state), "Score changes escaped canonical world comparison");
    changed = state; changed.companyWorld->computers[1].highSecurity.reset();
    require(!changed.sameWorld(state), "Challenge changes escaped canonical world comparison");
    computer.highSecurity = {{SecurityChallengeKind::Password, 4}, {SecurityChallengeKind::Cypher, 10}};
    const auto encoded = encodeSessionRecord(state, content);
    auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 &&
                body["state"]["company_world"]["computers"][0]["high_security"].is_null(),
            "Challenge storage used an old body or inferred missing configuration");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    auto voice = body;
    voice["state"]["company_world"]["computers"][1]["high_security"].push_back({{"kind", "voice"}, {"security", 1}});
    require(decodeSessionRecord(wireFrame(voice), state.profile, content).findComputer(computer.address)->highSecurity->size() == 3,
            "Body-40 decoding lost the third voice child");
    auto oldVoice = voice; oldVoice["version"] = 39; legacyRatings(oldVoice); reject(oldVoice);
    auto duplicateVoice = voice;
    duplicateVoice["state"]["company_world"]["computers"][1]["high_security"].push_back({{"kind", "voice"}, {"security", 2}});
    reject(duplicateVoice);
    auto prior = body; prior["version"] = 39; legacyRatings(prior);
    require(decodeSessionRecord(wireFrame(prior), state.profile, content).sameWorld(state),
            "Body-39 compatibility changed existing two-child facts");
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/high_security_hacks", false}, {"/state/high_security_hacks", 1.0},
        {"/state/high_security_hacks", 2147483648LL}, {"/state/high_security_hacks", -2147483649LL},
        {"/state/high_security_hacks", "0"}, {"/state/high_security_hacks", Json::object()},
        {"/state/company_world/computers/1/high_security", false},
        {"/state/company_world/computers/1/high_security", Json::object()},
        {"/state/company_world/computers/1/high_security/0", nullptr},
        {"/state/company_world/computers/1/high_security/0/kind", "unknown"},
        {"/state/company_world/computers/1/high_security/0/kind", 1},
        {"/state/company_world/computers/1/high_security/0/security", -1},
        {"/state/company_world/computers/1/high_security/0/security", 1.0},
        {"/state/company_world/computers/1/high_security/0/security", true},
        {"/state/company_world/computers/1/high_security/0/security", 2147483648LL},
        {"/state/company_world/computers/1/high_security/0/extra", 1},
        {"/state/company_world/computers/1/high_security/1/kind", "password"},
        {"/state/company_world/computers/1/cypher_difficulty", nullptr}}) {
        auto malformed = body; malformed[Json::json_pointer(path)] = value; reject(malformed);
    }
    auto malformed = body; malformed["state"].erase("high_security_hacks"); reject(malformed);
    malformed = body; malformed["state"]["company_world"]["computers"][0].erase("high_security"); reject(malformed);
    malformed = body; malformed["state"]["company_world"]["computers"][1]["high_security"][0].erase("security"); reject(malformed);
    malformed = body;
    malformed["state"]["company_world"]["computers"][1]["high_security"].push_back({{"kind", "password"}, {"security", 1}});
    reject(malformed);
    auto previous = body; previous["state"].erase("financial"); previous["version"] = 21; legacyRatings(previous); reject(previous);
    previous["state"].erase("high_security_hacks"); reject(previous);
    stripHighSecurityStorage(previous);
    const auto legacyBytes = wireFrame(previous);
    const auto legacy = decodeSessionRecord(legacyBytes, state.profile, content);
    auto expected = state; expected.highSecurityHacks.reset();
    for (auto &entry : expected.companyWorld->computers) entry.highSecurity.reset();
    require(legacy.sameWorld(expected) && wireFrame(previous) == legacyBytes && !legacy.highSecurityHacks,
            "Body-21 decoding invented challenge/score facts or changed prior fields");
    auto invalid = state;
    invalid.companyWorld->computers[1].highSecurity->front().kind = static_cast<SecurityChallengeKind>(99);
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.companyWorld->computers[1].highSecurity->front().security = -1;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    std::cout << "Challenge unknown/empty/partial/order, score boundaries and legacy/malformed storage passed\n";
}
void scheduleRecords(SessionState state, const ContentSet &content) {
    {
        using namespace SessionRecordCodec;
        const std::pair<std::string_view, unsigned> retired[]{
            {loanInterestEventName, 11}, {"mission-generation", 11}, {"offer-expiry", 12},
            {"security-reset", 19}, {"npc-dispatch", 28}, {"mission-due-check", 48},
            {"recent-hack-check", 81}, {"membership-fee", 82}, {"company-growth", 84},
        };
        const auto row = [](std::string_view name, unsigned sequence) {
            return Json{{"kind", name}, {"date", 100u}, {"sequence", sequence}};
        };
        for (const auto &[name, version] : retired) {
            const Json legacy{{"next_sequence", 2u}, {"events", Json::array({row(name, 1)})}};
            WorldSchedule expected;
            expected.insertPack(100, Test::basePackEvent(name));
            require(scheduleValue(legacy, version) == expected, "Decoding a legacy recurring event changed its deadline");
            rejects([&] { scheduleValue(legacy, version - 1); }, SessionRecordCode::InvalidFields);
            auto bad = legacy;
            bad["events"][0]["pack"] = Json::object();
            rejects([&] { scheduleValue(bad, version); }, SessionRecordCode::InvalidFields);
        }
        WorldSchedule expected;
        expected.insertPack(100, Test::basePackEvent("company-growth"));
        expected.insertPack(100, Test::basePackEvent("membership-fee"));
        expected.insertPack(101, Test::basePackEvent("loan-interest"));
        auto mixed = scheduleJson(expected);
        mixed["events"][0] = row("company-growth", 1);
        mixed["events"][1] = row("membership-fee", 2);
        const auto decoded = scheduleValue(mixed, 148);
        require(decoded == expected && scheduleRecordVersion(decoded) == 148 && scheduleJson(decoded) == scheduleJson(expected),
                "Decoding mixed recurring events changed their order or the existing pack row");
    }
    {
        using namespace SessionRecordCodec;
        const auto legacy = Json::parse(R"({
            "next_sequence":3,
            "events":[
                {"kind":"mission-deadline","date":100,"sequence":1,"mission":7},
                {"kind":"mission-deadline","date":100,"sequence":2,"mission":9}
            ]
        })");
        WorldSchedule expected;
        expected.insertPack(100, Test::basePackEvent("mission-deadline", "7"));
        expected.insertPack(100, Test::basePackEvent("mission-deadline", "9"));
        require(scheduleValue(legacy, 143) == expected,
                "Decoding body 143 changed assignment deadline IDs, dates or insertion order");
        rejects([&] { scheduleValue(legacy, 142); }, SessionRecordCode::InvalidFields);
        auto invalid = legacy;
        invalid["events"][1]["mission"] = 0u;
        rejects([&] { scheduleValue(invalid, 143); }, SessionRecordCode::InvalidFields);

        expected.insertPack(101, Test::basePackEvent("loan-interest"));
        const auto canonical = scheduleJson(expected);
        auto mixed = legacy;
        mixed["next_sequence"] = canonical["next_sequence"];
        mixed["events"].push_back(canonical["events"].back());
        const auto decoded = scheduleValue(mixed, 148);
        require(decoded == expected && scheduleRecordVersion(decoded) == 148 && scheduleJson(decoded) == canonical,
                "Decoding mixed rows failed to preserve deadlines or the existing pack row");
    }
    state.generation = 1;
    state.worldSchedule.emplace();
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    state.worldSchedule->insertPack(*state.loanInterestNext + 604800, Test::basePackEvent("offer-expiry"));
    const auto bytes = encodeSessionRecord(state, content);
    const auto canonical = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(canonical["version"] == 148 && canonical["state"]["loan_interest_next"].is_null() &&
                decodeSessionRecord(bytes, state.profile, content).worldSchedule == state.worldSchedule,
            "Canonical schedule was duplicated or changed on reload");
    auto body = canonical;
    Test::convertToLegacyRecurringRows(body, {"loan-interest", "offer-expiry"});
    body["version"] = 62;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(body), state.profile, content), content) == bytes,
            "Legacy interest and offer expiry did not resave in the pack format");
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[pointer, value] : std::vector<std::pair<std::string, Json>>{
        {"/state/loan_interest_next", *state.loanInterestNext},
        {"/state/world_schedule/next_sequence", 1},
        {"/state/world_schedule/next_sequence", 2.0},
        {"/state/world_schedule/events/0/date", 0},
        {"/state/world_schedule/events/0/date", std::uint64_t(UINT32_MAX) + 1},
        {"/state/world_schedule/events/0/sequence", 0},
        {"/state/world_schedule/events/0/sequence", 2},
        {"/state/world_schedule/events/0/kind", "arbitrary-callback"},
        {"/state/world_schedule/events", Json::array()},
        {"/state/world_schedule", nullptr}}) {
        auto invalid = body; invalid[Json::json_pointer(pointer)] = value; reject(invalid);
    }
    auto duplicate = body;
    duplicate["state"]["world_schedule"]["events"].push_back(duplicate["state"]["world_schedule"]["events"][0]);
    reject(duplicate);
    auto missing = body; missing["state"].erase("world_schedule"); reject(missing);
    auto previous = body; previous["version"] = 11; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world"); previous["state"].erase("social_security"); Test::stripContactFacts(previous);
    previous["state"].erase("population"); reject(previous);
    auto firstExpiry = previous;
    firstExpiry["version"] = 12;
    require(decodeSessionRecord(wireFrame(firstExpiry), state.profile, content).worldSchedule == state.worldSchedule,
            "Body 12 did not restore the first saved offer-expiry format");
    previous["state"]["world_schedule"]["events"].erase(1);
    const auto converted = decodeSessionRecord(wireFrame(previous), state.profile, content);
    require(converted.worldSchedule->events.size() == 1 && converted.loanInterestNext == state.loanInterestNext &&
                converted.randomSeed == state.randomSeed && converted.date == state.date,
            "Body-11 decode seeded expiry or changed existing deadlines/RNG");
    auto body18 = body; body18["version"] = 18; legacyRatings(body18); stripCriminalStorage(body18); body18["state"].erase("initialized_world");
    require(decodeSessionRecord(wireFrame(body18),state.profile,content).worldSchedule == state.worldSchedule,
            "Body-18 structural decode seeded a reset event");
    auto resetState = state;
    resetState.worldSchedule->insertPack(*state.loanInterestNext + 8 * 86400, Test::basePackEvent("security-reset"));
    const auto resetBytes = encodeSessionRecord(resetState,content);
    const auto resetBody = Json::parse(resetBytes.begin()+8,resetBytes.end()-4);
    const auto &resetRow = resetBody["state"]["world_schedule"]["events"][2];
    require(resetBody["version"] == 148 &&
                resetRow["kind"] == "pack-stateless" && resetRow["pack"]["name"] == "security-reset" &&
                decodeSessionRecord(resetBytes, state.profile, content).worldSchedule ==
                    resetState.worldSchedule,
            "The pack reset or its queue order did not round trip");
    auto oldReset = resetBody;
    Test::convertToLegacyRecurringRows(oldReset, {"loan-interest", "offer-expiry", "security-reset"});
    legacyRatings(oldReset);
    stripCriminalStorage(oldReset);
    oldReset["state"].erase("initialized_world");
    oldReset["version"] = 19;
    require(decodeSessionRecord(wireFrame(oldReset), state.profile, content).worldSchedule == resetState.worldSchedule,
            "Body 19 lost the first saved reset format");
    oldReset["version"] = 18;
    reject(oldReset);
    const auto secondReset = *resetState.loanInterestNext + 8 * 86400 + 1;
    resetState.worldSchedule->insertPack(secondReset, Test::basePackEvent("security-reset"));
    const auto pairedResets = encodeSessionRecord(resetState, content);
    require(decodeSessionRecord(pairedResets, state.profile, content).worldSchedule == resetState.worldSchedule,
            "Separate reset checks did not round trip");
    auto duplicateReset = Json::parse(pairedResets.begin() + 8, pairedResets.end() - 4);
    auto &events = duplicateReset["state"]["world_schedule"]["events"];
    events[3]["sequence"] = events[2]["sequence"];
    reject(duplicateReset);
    auto repeated = canonical;
    auto expiry = repeated["state"]["world_schedule"]["events"][1]; expiry["sequence"] = 3;
    repeated["state"]["world_schedule"]["next_sequence"] = 4;
    repeated["state"]["world_schedule"]["events"].push_back(expiry);
    auto legacyRepeated = repeated;
    legacyRepeated["version"] = 62;
    Test::convertToLegacyRecurringRows(legacyRepeated, {"loan-interest", "offer-expiry"});
    const auto repeatedExpiry = decodeSessionRecord(wireFrame(legacyRepeated), state.profile, content);
    require(encodeSessionRecord(repeatedExpiry, content) == wireFrame(repeated),
            "Same-date housekeeping events with separate sequences changed on record round trip");
    auto shifted = state;
    auto &shiftedQueue = *shifted.worldSchedule;
    const auto tie = *shifted.loanInterestNext;
    shiftedQueue.events[1].date = tie;
    ++shiftedQueue.events.front().date;
    ++*shifted.loanInterestNext;
    const auto shiftedBytes = encodeSessionRecord(shifted, content);
    auto shiftedLegacy = Json::parse(shiftedBytes.begin() + 8, shiftedBytes.end() - 4);
    Test::convertToLegacyRecurringRows(shiftedLegacy, {"loan-interest", "offer-expiry"});
    shiftedLegacy["version"] = 62;
    require(decodeSessionRecord(wireFrame(shiftedLegacy), state.profile, content).worldSchedule == shiftedQueue,
            "Decoding a historical shifted head changed its queue order");
    shiftedQueue.insertPack(tie, Test::basePackEvent("security-reset"));
    const auto insertedBytes = encodeSessionRecord(shifted, content);
    const auto insertedBody = Json::parse(insertedBytes.begin() + 8, insertedBytes.end() - 4);
    require(insertedBody["version"] == 148 &&
                decodeSessionRecord(insertedBytes, state.profile, content).sameWorld(shifted) &&
                Test::matchesScheduledEvent("security-reset")(shiftedQueue.events[0]) &&
                isLoanInterestEvent(shiftedQueue.events[1]) &&
                Test::matchesScheduledEvent("offer-expiry")(shiftedQueue.events[2]),
            "Inserting ahead of a shifted deadline changed the saved order");
    auto earlierVersion = insertedBody;
    Test::convertToLegacyRecurringRows(earlierVersion, {"loan-interest", "offer-expiry", "security-reset"});
    earlierVersion["version"] = 138;
    require(decodeSessionRecord(wireFrame(earlierVersion), state.profile, content).sameWorld(shifted),
            "The historical shifted queue changed during migration");
    earlierVersion["version"] = 137;
    reject(earlierVersion);
    auto outOfRange = insertedBody;
    outOfRange["state"]["world_schedule"]["events"][2]["date"] = tie - 1;
    reject(outOfRange);
    auto legacy = body; legacy["version"] = 10; legacyRatings(legacy); stripCriminalStorage(legacy); legacy["state"].erase("initialized_world"); legacy["state"].erase("social_security"); Test::stripContactFacts(legacy); legacy["state"].erase("world_schedule");
    legacy["state"].erase("population");
    legacy["state"]["loan_interest_next"] = *state.loanInterestNext;
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(!old.worldSchedule && old.loanInterestNext == state.loanInterestNext && old.randomSeed == state.randomSeed &&
                old.date == state.date, "Legacy schedule decoding ran selected initialization");
    auto plot = state;
    std::erase_if(plot.worldSchedule->events, Test::matchesScheduledEvent("offer-expiry"));
    plot.setCampaignProgramVersion("revelation", 0.2f);
    plot.worldSchedule->retainPlotScene(*state.loanInterestNext, 1, 2);
    const auto plotBytes = encodeSessionRecord(plot, content);
    const auto canonicalPlot = Json::parse(plotBytes.begin() + 8, plotBytes.end() - 4);
    auto plotBody = canonicalPlot;
    plotBody["version"] = 95;
    auto &plotFacts = plotBody["state"];
    plotFacts["plot_revelation_version"] = plotFacts.at("campaign_programs").at("revelation");
    plotFacts.erase("campaign_programs");
    Test::convertToLegacyRecurringRows(plotBody, {"loan-interest"});
    const auto reopenedPlot = decodeSessionRecord(plotBytes, state.profile, content);
    require(decodeSessionRecord(wireFrame(plotBody), state.profile, content).sameWorld(plot) && !reopenedPlot.campaignProgramVersion("faith") && !reopenedPlot.campaignState.get(baseCampaignOwner, campaignFactionKey) &&
                !reopenedPlot.plotPhase && reopenedPlot.sameWorld(plot) &&
                encodeSessionRecord(reopenedPlot, content) == plotBytes,
            "Plot state or an equal-date event changed on record round trip");
    auto legacyReport = plotBody;
    legacyReport["version"] = 123;
    legacyReport["state"]["plot_versions_published"] = true;
    const auto restoredReport = decodeSessionRecord(wireFrame(legacyReport), state.profile, content);
    require(restoredReport.campaignVersionReport == SessionState::legacyCampaignVersionReport() &&
                restoredReport.campaignVersionReportEntries() == 1,
            "The legacy report unlock did not restore one entry and the original rows");
    const auto reportBytes = encodeSessionRecord(restoredReport, content);
    const auto report = Json::parse(reportBytes.begin() + 8, reportBytes.end() - 4);
    require(report["version"] == 148 && !report["state"].contains("plot_versions_published") &&
                decodeSessionRecord(reportBytes, state.profile, content).sameWorld(restoredReport),
            "The saved report did not replace its legacy unlock with explicit rows");
    auto legacyRepeat = report;
    legacyRepeat["version"] = 131;
    Test::convertToLegacyRecurringRows(legacyRepeat, {"loan-interest"});
    legacyRepeat["state"]["campaign_version_report_extra_entries"] = 1;
    const auto repeatedReport = decodeSessionRecord(wireFrame(legacyRepeat), state.profile, content);
    const auto repeatedReportBytes = encodeSessionRecord(repeatedReport, content);
    const auto repeatedReportBody = Json::parse(repeatedReportBytes.begin() + 8, repeatedReportBytes.end() - 4);
    require(repeatedReport.campaignVersionReportEntries() == 2 &&
                repeatedReportBody["version"] == 148 &&
                !repeatedReportBody["state"].contains("campaign_version_report_extra_entries") &&
                repeatedReportBody["state"]["campaign_state"]["hacker-elite"][campaignVersionReportEntriesKey] == 2 &&
                decodeSessionRecord(repeatedReportBytes, state.profile, content).sameWorld(repeatedReport),
            "The additional report entry did not migrate into pack state");
    auto oldRepeat = legacyRepeat;
    oldRepeat["version"] = 130;
    reject(oldRepeat);
    auto conflictingRepeat = repeatedReportBody;
    conflictingRepeat["version"] = 131;
    Test::convertToLegacyRecurringRows(conflictingRepeat, {"loan-interest"});
    conflictingRepeat["state"]["campaign_version_report_extra_entries"] = 2;
    reject(conflictingRepeat);
    auto overflowRepeat = legacyRepeat;
    overflowRepeat["state"]["campaign_version_report_extra_entries"] = UINT32_MAX;
    reject(overflowRepeat);
    auto detachedEntry = repeatedReportBody;
    detachedEntry["state"].erase("campaign_version_report");
    reject(detachedEntry);
    auto fullReport = legacyRepeat;
    auto &reportState = fullReport["state"]["campaign_state"];
    for (unsigned index = 0; index < 66; ++index)
        reportState["hacker-elite"]["clue-" + std::to_string(index)] = index;
    const auto full = decodeSessionRecord(wireFrame(fullReport), state.profile, content);
    require(full.campaignVersionReportEntries() == 2 &&
                full.campaignState.owners().at("hacker-elite").size() == 67 &&
                decodeSessionRecord(encodeSessionRecord(full, content), state.profile, content).sameWorld(full),
            "A full campaign namespace lost values while importing a report");
    const auto historicalSceneBody = [&](const Json &current, unsigned version) {
        auto historical = plotBody;
        historical["version"] = version;
        historical["state"]["world_schedule"] = current.at("state").at("world_schedule");
        Test::convertToLegacyRecurringRows(historical, {"loan-interest"});
        Test::convertToLegacyPlotSceneRows(historical);
        return historical;
    };
    auto multiple = plot;
    multiple.worldSchedule->insertPlotScene(*state.loanInterestNext, {2, 3});
    const auto dormant = multiple.worldSchedule->pendingPlots;
    for (bool runnable : {false, true}) {
        multiple.worldSchedule->selectPlotScenes([runnable](PlotScene) { return runnable; });
        const auto bytes = encodeSessionRecord(multiple, content);
        const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        auto reopened = decodeSessionRecord(bytes, state.profile, content);
        require(body["version"] == 148 && reopened.sameWorld(multiple) &&
                    encodeSessionRecord(reopened, content) == bytes,
                "Multiple campaign deadlines or insertion identities failed to round trip");
        reopened.worldSchedule->selectPlotScenes([](PlotScene) { return false; });
        require(reopened.worldSchedule->pendingPlots == dormant, "Scene re-selection changed retained deadlines");
        auto invalid = body;
        if (!runnable) {
            invalid = plotBody;
            invalid["state"]["world_schedule"] = body.at("state").at("world_schedule");
            Test::convertToLegacyRecurringRows(invalid, {"loan-interest"});
            invalid["version"] = 114;
            require(decodeSessionRecord(wireFrame(invalid), state.profile, content).sameWorld(multiple),
                    "Legacy retained scenes lost their queue position");
        }
        if (runnable) {
            invalid = historicalSceneBody(body, 114);
            const auto decoded = decodeSessionRecord(wireFrame(invalid), state.profile, content);
            require(decoded.sameWorld(multiple) && encodeSessionRecord(decoded, content) == bytes,
                    "Legacy scene migration changed the runnable queue");
        }
        invalid["version"] = 113;
        reject(invalid);
        if (!runnable) {
            auto &queue = invalid["state"]["world_schedule"];
            invalid["version"] = 114;
            queue["pending_plot"] = queue["pending_plots"][0];
            reject(invalid);
            queue.erase("pending_plot");
            queue["pending_plots"][1]["sequence"] = queue["pending_plots"][0]["sequence"];
            reject(invalid);
        }
    }
    auto reordered = plot;
    reordered.worldSchedule->pendingPlots.assign(dormant.rbegin(), dormant.rend());
    reordered.worldSchedule->nextSequence = multiple.worldSchedule->nextSequence;
    const auto reorderedBytes = encodeSessionRecord(reordered, content);
    auto reorderedBody = Json::parse(reorderedBytes.begin() + 8, reorderedBytes.end() - 4);
    require(reorderedBody["version"] == 151 &&
                decodeSessionRecord(reorderedBytes, state.profile, content).sameWorld(reordered),
            "A saved retained-scene tie did not preserve its selected order");
    reorderedBody["version"] = 150;
    reject(reorderedBody);

    auto mixed = multiple;
    auto &queue = *mixed.worldSchedule;
    queue.selectPlotScenes([](PlotScene scene) { return scene == PlotScene{2, 3}; });
    require(queue.pendingPlots == std::vector{dormant.front()} &&
                queue.events[0].sequence == state.worldSchedule->events[0].sequence &&
                queue.events[1].plotScene() == PlotScene{2, 3} && queue.events[1].sequence == dormant.back().sequence &&
                queue.events[1].date == dormant.back().date && queue.nextSequence == multiple.worldSchedule->nextSequence,
            "Selecting an individual scene disturbed another deadline or its ordinary queue position");
    const auto mixedBytes = encodeSessionRecord(mixed, content);
    const auto mixedBody = Json::parse(mixedBytes.begin() + 8, mixedBytes.end() - 4);
    auto reopenedMixed = decodeSessionRecord(mixedBytes, state.profile, content);
    require(mixedBody["version"] == 148 && reopenedMixed.sameWorld(mixed) &&
                encodeSessionRecord(reopenedMixed, content) == mixedBytes,
            "Mixing retained and runnable campaign deadlines changed them across reopening");
    auto legacyMixedBody = historicalSceneBody(mixedBody, 120);
    require(decodeSessionRecord(wireFrame(legacyMixedBody), state.profile, content).sameWorld(mixed),
            "Legacy mixed campaign queue failed to decode");
    legacyMixedBody["version"] = 119;
    reject(legacyMixedBody);
    reopenedMixed.worldSchedule->selectPlotScenes([](PlotScene scene) { return scene == PlotScene{1, 2}; });
    const auto &reselected = *reopenedMixed.worldSchedule;
    require(reselected.pendingPlots == std::vector{dormant.back()} &&
                reselected.events[1].plotScene() == PlotScene{1, 2} &&
                reselected.events[1].sequence == dormant.front().sequence &&
                reselected.nextSequence == queue.nextSequence,
            "Switching which scene can run lost a deadline or issued a new identity");
    auto afterDue = reselected;
    const auto due = afterDue.detachDue(dormant.front().date + 1);
    require(due.size() == 2 && due.back().plotScene() == PlotScene{1, 2} &&
                afterDue.pendingPlots == std::vector{dormant.back()},
            "An overdue retained deadline was dispatched or blocked an admitted event");

    auto forgedPlot = plotBody;
    for (const auto faith : {0.0f, std::nextafter(2.25f, 3.0f)}) {
        auto faction = plot;
        faction.setCampaignProgramVersion("faith", faith);
        const auto bytes = encodeSessionRecord(faction, content);
        const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        auto reloaded = decodeSessionRecord(bytes, state.profile, content);
        require(body["version"] == 148 && reloaded.sameWorld(faction) && encodeSessionRecord(reloaded, content) == bytes,
                "Campaign version lost its exact binary32 value or changed the saved schedule");
        forgedPlot = plotBody;
        forgedPlot["state"]["plot_faith_version"] = faith;
        forgedPlot["version"] = 108;
        require(decodeSessionRecord(wireFrame(forgedPlot), state.profile, content).sameWorld(faction),
                "Legacy Faith version changed its binary32 value");
        forgedPlot["version"] = 107;
        reject(forgedPlot);
    }
    for (const auto side : {-1, 0, 1}) {
        auto faction = plot;
        faction.campaignState.set(baseCampaignOwner, campaignFactionKey, side);
        const auto bytes = encodeSessionRecord(faction, content);
        const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        const auto reloaded = decodeSessionRecord(bytes, state.profile, content);
        require(body["version"] == 148 && !body["state"].contains("plot_faction") &&
                    body["state"]["campaign_state"]["hacker-elite"]["faction"] == side &&
                    reloaded.sameWorld(faction) && encodeSessionRecord(reloaded, content) == bytes,
                "Pack-owned faction or schedule changed on record round trip");

        auto legacyFaction = plotBody;
        legacyFaction["version"] = 110;
        legacyFaction["state"]["plot_faction"] = side;
        const auto migrated = decodeSessionRecord(wireFrame(legacyFaction), state.profile, content);
        require(encodeSessionRecord(migrated, content) == bytes,
                "Body 110 faction migration changed the saved alignment or schedule");
    }
    for (const auto phase : {PlotScene{0, 0}, PlotScene{7, 4}}) {
        auto active = plot;
        active.plotPhase = phase;
        const auto bytes = encodeSessionRecord(active, content);
        const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        const auto reloaded = decodeSessionRecord(bytes, state.profile, content);
        require(body["version"] == 148 && body["state"]["plot_phase"] == Json{{"act", phase.act}, {"scene", phase.scene}} &&
                    reloaded.sameWorld(active) && encodeSessionRecord(reloaded, content) == bytes,
                "Campaign phase or scheduled scene changed on record round trip");
    }
    forgedPlot = plotBody;
    forgedPlot["version"] = 94;
    reject(forgedPlot);
    forgedPlot = plotBody;
    forgedPlot["state"].erase("plot_revelation_version");
    reject(forgedPlot);
    forgedPlot = plotBody;
    forgedPlot["state"]["world_schedule"]["pending_plot"]["sequence"] = state.worldSchedule->events.front().sequence;
    reject(forgedPlot);
    forgedPlot = plotBody;
    forgedPlot["state"]["world_schedule"]["pending_plot"]["scene"] = 3;
    reject(forgedPlot);
    auto runnable = plot;
    runnable.worldSchedule->selectPlotScenes([](PlotScene) { return true; });
    const auto runnableBytes = encodeSessionRecord(runnable, content);
    const auto runnableBody = Json::parse(runnableBytes.begin() + 8, runnableBytes.end() - 4);
    require(runnableBody["version"] == 148 && decodeSessionRecord(runnableBytes, state.profile, content).sameWorld(runnable),
            "Runnable plot event was not retained in its original queue position");
    forgedPlot = historicalSceneBody(runnableBody, 98);
    require(decodeSessionRecord(wireFrame(forgedPlot), state.profile, content).sameWorld(runnable),
            "Legacy runnable scene failed to decode");
    auto invalidScene = forgedPlot;
    for (auto &row : invalidScene["state"]["world_schedule"]["events"])
        if (row["kind"] == "plot-scene") row["plot"]["scene"] = 0;
    reject(invalidScene);
    forgedPlot["version"] = 97;
    reject(forgedPlot);
    forgedPlot = runnableBody;
    auto &forgedEvents = forgedPlot["state"]["world_schedule"]["events"];
    for (auto &event : forgedEvents)
        if (event["kind"] == "pack-stateless" && event["pack"]["name"] == "plot-scene")
            event["pack"]["payload"] = R"({"act":0,"scene":2})";
    reject(forgedPlot);
    ++*state.loanInterestNext;
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
}
void missionDueRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    state.worldSchedule.emplace();
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    const auto unknownBytes = encodeSessionRecord(state, content);
    const auto unknown = Json::parse(unknownBytes.begin() + 8, unknownBytes.end() - 4);
    require(!unknown["state"]["world_schedule"].contains("mission_due_enabled"), "Unknown phase acquired a flag");
    auto old = unknown; old["version"] = 47;
    Test::convertToLegacyRecurringRows(old, {"loan-interest"});
    require(decodeSessionRecord(wireFrame(old), state.profile, content).sameWorld(state),
        "Body-47 decode invented a daily phase");
    auto disabled = state; disabled.worldSchedule->missionDueEnabled = false;
    const auto disabledBytes = encodeSessionRecord(disabled, content);
    require(!disabled.sameWorld(state) && decodeSessionRecord(disabledBytes, state.profile, content).sameWorld(disabled),
        "Disabled phase became unknown");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto date : {1u, state.date - 1, state.date, state.date + 1, UINT32_MAX}) {
        auto enabled = state; enabled.worldSchedule->missionDueEnabled = true;
        enabled.worldSchedule->insertPack(date, Test::basePackEvent("mission-due-check"));
        const auto bytes = encodeSessionRecord(enabled, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.sameWorld(enabled) && encodeSessionRecord(restored, content) == bytes,
            "Daily cursor, sequence or world changed on reload");
        auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        const auto index = Test::matchesScheduledEvent("mission-due-check")(enabled.worldSchedule->events.front()) ? 0 : 1;
        auto &row = body["state"]["world_schedule"]["events"][index];
        row["kind"] = "mission-due-check";
        row.erase("pack");
        require(decodeSessionRecord(wireFrame(body), state.profile, content).sameWorld(enabled),
                "Legacy daily cursor did not become a stateless pack event");
        for (const auto &flag : std::vector<Json>{nullptr, 0, 1, 0.0, "true", Json::array(), Json::object(), false}) {
            auto bad = body; bad["state"]["world_schedule"]["mission_due_enabled"] = flag; reject(bad);
        }
        auto bad = body; bad["version"] = 47; reject(bad);
        bad = body; bad["state"]["world_schedule"].erase("mission_due_enabled"); reject(bad);
        bad = body; bad["state"]["world_schedule"]["events"].erase(index); reject(bad);
        for (const auto key : {"agent", "seizure", "legal"}) {
            bad = body; bad["state"]["world_schedule"]["events"][index][key] = nullptr; reject(bad);
        }
        auto changed = enabled;
        changed.worldSchedule->insertPack(date, Test::basePackEvent("mission-due-check"));
        const auto paired = encodeSessionRecord(changed, content);
        require(decodeSessionRecord(paired, state.profile, content).sameWorld(changed),
                "Enabled phase lost one of its same-date checks");
        changed = enabled; ++changed.worldSchedule->nextSequence;
        require(!changed.sameWorld(enabled), "Queue allocation history escaped the world guard");
        // A detached queue can lack its current callback; a complete world cannot.
        changed = enabled;
        changed.worldSchedule->events.erase(changed.worldSchedule->events.begin() + index);
        changed.worldSchedule->validate();
        rejects([&] { encodeSessionRecord(changed, content); }, SessionRecordCode::InvalidFields);
    }
    auto invalid = unknown; invalid["state"]["world_schedule"]["mission_due_enabled"] = true; reject(invalid);
    invalid = unknown; invalid["version"] = 47;
    invalid["state"]["world_schedule"]["mission_due_enabled"] = false; reject(invalid);
}
void missionDefinitionRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto original = state;
    state.missions.front().definition = "org.example.session:relay";
    auto offered = state.missions.front();
    offered.id = state.missionBoard->nextMissionId++;
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 3, 4});
    for (const auto &random : {SessionRandom::fromLinuxSeed(12345).state(), SessionRandomState(12345)}) {
        state.randomSeed = random;
        const auto bytes = encodeSessionRecord(state, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        auto wire = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        require(wire["version"] == 141 && restored.sameWorld(state) &&
                    encodeSessionRecord(restored, content) == bytes,
                "The two mission instances lost their definition, identities or RNG on reload");
        for (auto *mission : {&wire["state"]["missions"][0], &wire["state"]["mission_board"]["offers"][0]["mission"]}) {
            (*mission)["definition"] = "org.hackerelite.base:missing";
            try {
                decodeSessionRecord(wireFrame(wire), state.profile, content);
                require(false, "Missing legacy mission was silently accepted");
            } catch (const MissingMissionDefinition &error) {
                require(std::string_view(error.what()).find("'hacker-elite:missing'") != std::string_view::npos,
                        "Missing definition was resolved under the retired owner");
            }
            (*mission)["definition"] = "org.example.session:relay";
        }
        wire["state"]["missions"][0]["definition"] = nullptr;
        rejects([&] { decodeSessionRecord(wireFrame(wire), state.profile, content); },
                SessionRecordCode::InvalidFields);
    }
    const auto old = encodeSessionRecord(original, content);
    require(decodeSessionRecord(old, state.profile, content).sameWorld(original),
            "The mission definition field changed a legacy assignment");
    auto scheduled = state;
    scheduled.worldSchedule.emplace();
    const auto date = *scheduled.loanInterestNext;
    scheduled.worldSchedule->insertPack(date, Test::basePackEvent("loan-interest"));
    const auto assignment = scheduled.missions.front().id;
    scheduled.worldSchedule->insertPack(date, Test::basePackEvent("mission-deadline", std::to_string(assignment)));
    const auto namedBytes = encodeSessionRecord(scheduled, content);
    const auto named = Json::parse(namedBytes.begin() + 8, namedBytes.end() - 4);
    auto typed = named;
    auto &typedDeadline = typed["state"]["world_schedule"]["events"][1];
    typedDeadline.erase("pack");
    typedDeadline["kind"] = "mission-deadline";
    typedDeadline["mission"] = assignment;
    require(missionDeadlineAssignment(content, decodeSessionRecord(wireFrame(typed), state.profile, content)
                    .worldSchedule->events[1]) == assignment,
            "A typed assignment deadline with a live reference was rejected");

    auto invalid = named;
    invalid["state"]["world_schedule"]["events"][1]["pack"]["payload"] = std::to_string(offered.id);
    rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); },
            SessionRecordCode::InvalidFields);
    typedDeadline["mission"] = offered.id;
    rejects([&] { decodeSessionRecord(wireFrame(typed), state.profile, content); },
            SessionRecordCode::InvalidFields);

    auto &foreign = invalid["state"]["world_schedule"]["events"][1]["pack"];
    foreign["owner"] = "org.example.session";
    const auto custom = decodeSessionRecord(wireFrame(invalid), state.profile, content);
    require(custom.worldSchedule->events[1].pack->owner == "org.example.session",
            "A foreign event was validated as a bundled mission deadline");

    state.missions.front().definition = "org.example.survey:";
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
}

void missionRuleStateRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    auto &first = state.missions.front();
    first.definition = "org.example.session:relay";
    first.ruleState = 0;
    auto second = first;
    second.id = static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
    second.ruleState = INT64_MAX;
    state.missions.push_back(std::move(second));
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    const auto wire = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(wire["version"] == 142 && restored.sameWorld(state) &&
                encodeSessionRecord(restored, content) == bytes,
            "Mission rule state did not round-trip per instance");

    for (const auto &value : std::vector<Json>{UINT64_MAX, 1.0, nullptr, "1"}) {
        auto invalid = wire;
        invalid["state"]["missions"][0]["rule_state"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); },
                SessionRecordCode::InvalidFields);
    }
    auto invalid = wire;
    invalid["state"]["missions"][0].erase("definition");
    rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); },
            SessionRecordCode::InvalidFields);
    state.missionBoard->offers.push_back({state.missions.back(), state.date, state.missions.back().description, 0, 0});
    state.missions.pop_back();
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
}

void deletionRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    auto &mission = state.missions.front();
    mission.type = 2;
    mission.payment = -101;
    mission.paymentStatus = 1;
    mission.contactTerms = SessionMissionContact{INT32_MAX, {}, {}, {}};
    auto offered = mission;
    offered.id = state.missionBoard->nextMissionId++;
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 3, 4});
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.missions == state.missions && restored.missionBoard == state.missionBoard &&
                restored.randomSeed == state.randomSeed && restored.date == state.date &&
                encodeSessionRecord(restored, content) == bytes,
            "Deletion assignments/offers or Contact terms changed during record round trip");
    auto legacy = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    legacy["version"] = 13; legacyRatings(legacy); stripCriminalStorage(legacy); legacy["state"].erase("initialized_world"); legacy["state"].erase("social_security");
    legacy["state"].erase("population");
    rejects([&] { decodeSessionRecord(wireFrame(legacy), state.profile, content); }, SessionRecordCode::InvalidFields);
    legacy["state"]["missions"][0]["type"] = 1;
    rejects([&] { decodeSessionRecord(wireFrame(legacy), state.profile, content); }, SessionRecordCode::InvalidFields);
    legacy["state"]["mission_board"]["offers"][0]["mission"]["type"] = 1;
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(old.missions.front().type == 1 && old.missionBoard->offers.front().mission.type == 1 &&
                old.randomSeed == state.randomSeed && old.date == state.date,
            "Body-13 theft compatibility ran initialization or changed the world");
    mission.type = 3;
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
}
void recordChangeObjectives(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto ordinary = encodeSessionRecord(state, content);
    auto previous = Json::parse(ordinary.begin() + 8, ordinary.end() - 4);
    previous["version"] = 16; legacyRatings(previous); stripCriminalStorage(previous); previous["state"].erase("initialized_world"); previous["state"].erase("social_security");
    const auto old = decodeSessionRecord(wireFrame(previous), state.profile, content);
    require(old.missions == state.missions && old.missionBoard == state.missionBoard &&
                old.randomSeed == state.randomSeed && old.date == state.date,
            "Body-16 inspection created objectives or changed file missions");
    auto &mission = state.missions.front();
    mission.type = 4;
    mission.data.clear(); mission.displayFile.clear();
    mission.details = {mission.details.behavior, "org.example.session:record.details", {{"contact", mission.contact}}};
    mission.recordChange = SessionRecordChange{"Zoë; Smith", "University", "Résumé\r\n", "Class 1"};
    mission.payment = -101; mission.paymentStatus = 1;
    mission.contactTerms = SessionMissionContact{INT32_MAX, {}, {}, {}};
    auto offered = mission;
    offered.id = state.missionBoard->nextMissionId++;
    offered.recordChange->firstFragment.clear(); offered.recordChange->secondFragment.clear();
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 3, 4});
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.missions == state.missions && restored.missionBoard == state.missionBoard &&
                restored.date == state.date && restored.randomSeed == state.randomSeed &&
                encodeSessionRecord(restored, content) == bytes,
            "Record objectives, raw fragments, Contact terms or unrelated state changed on reload");
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<std::string, Json>>{
        {"/version", 16}, {"/state/missions/0/record_change", nullptr},
        {"/state/missions/0/record_change", Json::array()}, {"/state/missions/0/record_change/record", ""},
        {"/state/missions/0/record_change/field", ""}, {"/state/missions/0/record_change/record", std::string(64, 'x')},
        {"/state/missions/0/record_change/field", std::string(64, 'x')},
        {"/state/missions/0/record_change/first_fragment", std::string(64, 'x')},
        {"/state/missions/0/record_change/second_fragment", std::string(64, 'x')},
        {"/state/missions/0/record_change/record", true}, {"/state/missions/0/record_change/field", 1},
        {"/state/missions/0/record_change/first_fragment", false},
        {"/state/missions/0/record_change/second_fragment", nullptr},
        {"/state/missions/0/record_change/record", std::string("A\0B", 3)},
        {"/state/missions/0/record_change/extra", "unsupported"},
        {"/state/missions/0/data", "fake-file"}, {"/state/missions/0/display_file", "fake-file"},
        {"/state/missions/0/type", 1}, {"/state/missions/0/type", 2},
        {"/state/mission_board/offers/0/mission/record_change", Json::object()}}) {
        auto changed = body; changed[Json::json_pointer(path)] = value;
        if (std::string_view(path) == "/version") {
            stripCriminalStorage(changed);
            changed["state"].erase("social_security"); changed["state"].erase("initialized_world");
        }
        reject(changed);
    }
    for (const auto field : {"record", "field", "first_fragment", "second_fragment"}) {
        auto changed = body; changed["state"]["missions"][0]["record_change"].erase(field); reject(changed);
    }
    auto missing = body; missing["state"]["missions"][0].erase("record_change"); reject(missing);
    missing = body; missing["state"]["mission_board"]["offers"].back()["mission"].erase("record_change"); reject(missing);
    auto invalid = state; invalid.missions.front().recordChange.reset();
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.missions.front().recordChange->record = std::string(1, char(0xff));
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    for (const auto field : {0, 1, 2, 3}) {
        auto boundary = state;
        auto &change = *boundary.missions.front().recordChange;
        const std::array members{&SessionRecordChange::record, &SessionRecordChange::field,
            &SessionRecordChange::firstFragment, &SessionRecordChange::secondFragment};
        change.*members[field] = std::string(63, 'A');
        const auto encoded = encodeSessionRecord(boundary, content);
        require(decodeSessionRecord(encoded, state.profile, content).missions == boundary.missions,
                "63-byte completion value was rejected or shortened");
    }
    std::cout << "Typed record objectives, raw fields/fragments and body-16 compatibility passed\n";
}
void financialObjectives(SessionState state, const ContentSet &content) {
    state.generation = 1;
    Test::addFinancialWorld(state);
    const auto original = encodeSessionRecord(state, content);
    auto legacy = Json::parse(original.begin() + 8, original.end() - 4);
    legacy["version"] = 23; legacyRatings(legacy);
    stripAccessLogs(legacy);
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(old.sameWorld(state) && old.financial == state.financial,
            "Body-23 inspection created financial objectives or changed financial facts");
    auto &mission = state.missions.front();
    mission.type = 3;
    mission.target = Test::companyInternal;
    mission.data.clear();
    mission.displayFile.clear();
    mission.details = {
        mission.details.behavior, "org.example.session:record.details", {{"contact", mission.contact}}};
    mission.financialQuery = SessionFinancialQuery{INT32_MIN, FinancialQueryMode::Balance};
    auto offered = mission;
    offered.id = state.missionBoard->nextMissionId++;
    offered.financialQuery = SessionFinancialQuery{0, FinancialQueryMode::Loan};
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 3, 4});
    const auto encoded = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded,
            "Financial assignment/offer objectives or unrelated world changed on reload");
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); },
                SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<std::string, Json>>{
             {"/version", 23},
             {"/state/missions/0/financial_query", nullptr},
             {"/state/missions/0/financial_query", Json::array()},
             {"/state/missions/0/financial_query/account", 2147483648LL},
             {"/state/missions/0/financial_query/account", -2147483649LL},
             {"/state/missions/0/financial_query/account", 1.0},
             {"/state/missions/0/financial_query/account", "50"},
             {"/state/missions/0/financial_query/mode", "balance"},
             {"/state/missions/0/financial_query/mode", "TraceTransfer"},
             {"/state/missions/0/financial_query/mode", true},
             {"/state/missions/0/financial_query/extra", "unsupported"},
             {"/state/missions/0/record_change", Json::object()},
             {"/state/missions/0/type", 1},
             {"/state/missions/0/type", 4},
             {"/state/missions/0/data", "fake-file"},
             {"/state/missions/0/display_file", "fake-file"},
             {"/state/mission_board/offers/0/mission/financial_query", Json::object()}}) {
        auto changed = body;
        changed[Json::json_pointer(path)] = value;
        reject(changed);
    }
    for (const auto field : {"account", "mode", "receiver"}) {
        auto changed = body;
        changed["state"]["missions"][0]["financial_query"].erase(field);
        reject(changed);
    }
    auto missing = body;
    missing["state"]["missions"][0].erase("financial_query");
    reject(missing);
    auto invalid = state;
    invalid.missions.front().financialQuery.reset();
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state;
    invalid.missions.front().financialQuery->mode = static_cast<FinancialQueryMode>(3);
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state;
    invalid.missions.front().recordChange.emplace();
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    for (const auto version : {24, 25}) {
        auto oldBody = body;
        oldBody["version"] = version; legacyRatings(oldBody);
        oldBody["state"]["missions"][0]["financial_query"].erase("receiver");
        oldBody["state"]["mission_board"]["offers"].back()["mission"]["financial_query"].erase("receiver");
        if (version == 24) stripAccessLogs(oldBody);
        const auto oldState = decodeSessionRecord(wireFrame(oldBody), state.profile, content);
        require(oldState.sameWorld(state) && oldState.randomSeed == state.randomSeed,
                "Older Balance/Loan objective conversion changed the world or RNG");
        auto malformed = oldBody;
        malformed["state"]["missions"][0]["financial_query"]["receiver"] = "Name";
        reject(malformed);
        malformed = oldBody;
        malformed["state"]["missions"][0]["financial_query"]["mode"] = "TraceTransfer";
        reject(malformed);
    }
    auto traceState = state;
    traceState.missions.front().financialQuery =
        SessionFinancialQuery{INT32_MIN, FinancialQueryMode::TraceTransfer, std::string(61, 'A') + "é"};
    traceState.missionBoard->offers.back().mission.financialQuery =
        SessionFinancialQuery{INT32_MAX, FinancialQueryMode::TraceTransfer, "Captured Receiver"};
    const auto traceBytes = encodeSessionRecord(traceState, content);
    const auto traceRestored = decodeSessionRecord(traceBytes, state.profile, content);
    require(traceRestored.sameWorld(traceState) && encodeSessionRecord(traceRestored, content) == traceBytes,
            "Trace assignment/offer lost a captured UTF-8 name on reload");
    const auto traceBody = Json::parse(traceBytes.begin() + 8, traceBytes.end() - 4);
    for (const auto &value : std::vector<Json>{nullptr, "", std::string(64, 'A'), std::string(62, 'A') + "é", 1, false, Json::object()}) {
        for (const auto path : {"/state/missions/0/financial_query/receiver",
                               "/state/mission_board/offers/0/mission/financial_query/receiver"}) {
            auto malformed = traceBody;
            malformed[Json::json_pointer(path)] = value;
            reject(malformed);
        }
    }
    for (const auto &name : std::vector<std::string>{"", std::string(64, 'A'), std::string(1, char(255)), std::string("A\0B", 3)}) {
        auto invalid = traceState;
        invalid.missions.front().financialQuery->receiver = name;
        rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    }
    auto nontrace = body;
    nontrace["state"]["missions"][0]["financial_query"]["receiver"] = "Unexpected";
    reject(nontrace);
    std::cout << "Typed financial objectives, signed keys, rejected modes and body-23 preservation passed\n";
}
void contactRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    state.playerConvictions.reset();
    state.missions.front().contactTerms.reset();
    const auto unknown = encodeSessionRecord(state, content);
    const auto inspected = decodeSessionRecord(unknown, state.profile, content);
    require(!inspected.playerConvictions && !inspected.missions.front().contactTerms,
            "Unknown Contact or criminal facts became known during codec inspection");
    state.playerConvictions = "";
    state.missions.front().contactTerms.emplace();
    const auto empty = encodeSessionRecord(state, content);
    const auto known = decodeSessionRecord(empty, state.profile, content);
    require(empty != unknown && known.playerConvictions && known.playerConvictions->empty() &&
                known.missions.front().contactTerms && known.missions.front().contactTerms->maximumPayment == 0 &&
                !known.missions.front().contactTerms->moneyReason,
            "Known empty facts, native absent answers and unknown facts were conflated");
    state.missions.front().contactTerms = SessionMissionContact{INT32_MIN, state.missions.front().description,
        state.missions.front().employer,
        SessionText{"hacker-elite:world.mail", "hacker-elite:mail.authored", {{"value",std::string{}}}}};
    auto offered = state.missions.front(); offered.id = state.missionBoard->nextMissionId++;
    offered.contactTerms->maximumPayment = INT32_MAX;
    state.missionBoard->offers.push_back({offered,state.date,offered.description,0,0});
    for (const std::string convictions : {std::string("None"), std::string("Accès\nTamper\r\n"), std::string(32768,'x')}) {
        state.playerConvictions = convictions;
        const auto bytes = encodeSessionRecord(state, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.playerConvictions == state.playerConvictions && restored.missions == state.missions &&
                    restored.missionBoard == state.missionBoard && encodeSessionRecord(restored, content) == bytes &&
                    restored.date == state.date && restored.randomSeed == state.randomSeed &&
                    formatSessionText(content, "en", *restored.missions.front().contactTerms->securityInformation).empty(),
                "Contact facts, raw convictions, known empty answer or canonical world changed on round trip");
    }
    state.playerConvictions = "None";
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin()+8, encoded.end()-4);
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<std::string,Json>>{
        {"/state/player_convictions",1}, {"/state/player_convictions",false}, {"/state/player_convictions",Json::array()},
        {"/state/player_convictions",std::string(32769,'x')},
        {"/state/player_convictions",std::string("None\0other",10)},
        {"/state/missions/0/contact_terms",Json::array()}, {"/state/missions/0/contact_terms",false},
        {"/state/missions/0/contact_terms/maximum_payment",1.0}, {"/state/missions/0/contact_terms/maximum_payment",true},
        {"/state/missions/0/contact_terms/maximum_payment",2147483648LL},
        {"/state/missions/0/contact_terms/maximum_payment",-2147483649LL},
        {"/state/missions/0/contact_terms/money_reason","raw answer"},
        {"/state/missions/0/contact_terms/money_reason/behavior","org.missing:rule"},
        {"/state/missions/0/contact_terms/money_reason/key","org.missing:answer"},
        {"/state/mission_board/offers/0/mission/contact_terms/target_information",1},
        {"/state/missions/0/contact_terms/extra",nullptr}}) {
        auto changed = body; changed[Json::json_pointer(path)] = value; reject(changed);
    }
    for (const auto field : {"maximum_payment","money_reason","target_information","security_information"}) {
        auto changed = body; changed["state"]["missions"][0]["contact_terms"].erase(field); reject(changed);
    }
    auto missing = body; missing["state"].erase("player_convictions"); reject(missing);
    missing = body; missing["state"]["missions"][0].erase("contact_terms"); reject(missing);
    missing = body; missing["state"]["mission_board"]["offers"][0]["mission"].erase("contact_terms"); reject(missing);
    auto legacy = body; legacy["version"] = 12; legacyRatings(legacy); stripCriminalStorage(legacy); legacy["state"].erase("initialized_world"); legacy["state"].erase("social_security"); legacy["state"].erase("population"); reject(legacy);
    Test::stripContactFacts(legacy);
    const auto restored = decodeSessionRecord(wireFrame(legacy),state.profile,content);
    auto expected = state; expected.playerConvictions.reset(); expected.missions.front().contactTerms.reset();
    expected.missionBoard->offers.front().mission.contactTerms.reset();
    require(encodeSessionRecord(restored,content) == encodeSessionRecord(expected,content),
            "Body-12 inspection guessed Contact terms/clean history or changed other canonical facts");
    state.playerConvictions = std::string(1,char(0xff));
    rejects([&] { encodeSessionRecord(state,content); },SessionRecordCode::InvalidFields);
}
void traceObjectives(SessionState state,const ContentSet &content) {
    Test::addFinancialWorld(state);state.generation=1;
    auto &mission=state.missions.front();mission.type=6;mission.target=Test::companyInternal;
    mission.data.clear();mission.displayFile.clear();mission.links={Test::companyInternal};
    mission.traceHacker="PLAYER";mission.npcPriority=true;
    mission.codes={{Test::companyInternal,"NAME:'temporary', CODE:'private-test-code'"}};
    auto offer=SessionMissionOffer{mission,state.date,mission.description,7,9};offer.mission.id=2;
    state.missionBoard=SessionMissionBoard{3,{offer}};
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.financial.reset();
    mission.traceReceiver = std::string(63, 'x');
    state.missionBoard->offers.front().mission.traceReceiver = "Captured Élodie";
    state.npcWorld->people.front().missions.back().traceReceiver = "PLAYER";
    std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->recentHacks={INT32_MIN,-1,INT32_MAX};
    const auto bytes=encodeSessionRecord(state,content);
    const auto restored=decodeSessionRecord(bytes,state.profile,content);
    require(encodeSessionRecord(restored,content)==bytes,"Trace identities, codes, priority or wrapping counters changed on restore");
    require(restored.missions == state.missions && restored.missionBoard == state.missionBoard &&
                restored.npcWorld == state.npcWorld, "Captured receivers changed across mission owners");
    for (unsigned owner = 0; owner < 3; ++owner) {
        auto changed = state;
        auto &receiver = owner == 0 ? changed.missions.front().traceReceiver
            : owner == 1 ? changed.missionBoard->offers.front().mission.traceReceiver
                         : changed.npcWorld->people.front().missions.back().traceReceiver;
        receiver = "Changed receiver";
        require(!changed.sameWorld(state), "World comparison ignored a captured receiver");
        receiver = "";
        const auto empty = changed;
        const auto emptyBytes = encodeSessionRecord(empty, content);
        require(decodeSessionRecord(emptyBytes, state.profile, content).sameWorld(empty),
                "Known empty receiver changed during round trip");
        receiver.reset();
        require(!changed.sameWorld(empty), "World comparison merged empty and unknown receivers");
        receiver = std::string(1, char(0xff));
        rejects([&] { encodeSessionRecord(changed, content); }, SessionRecordCode::InvalidFields);
    }
    auto body=Json::parse(bytes.begin()+8,bytes.end()-4);
    for(const auto &[path,value]:std::vector<std::pair<const char *,Json>>{
        {"/state/missions/0/trace_hacker",""},{"/state/missions/0/trace_hacker","Unknown person"},
        {"/state/missions/0/npc_priority",1},{"/state/missions/0/codes/0/address","unknown"},
        {"/state/missions/0/codes/0/value",std::string(129,'x')},
        {"/state/missions/0/links",Json::array({Test::companyPublic})},
        {"/state/mission_board/offers/0/mission/trace_hacker",nullptr}}) {
        auto invalid=body;invalid[Json::json_pointer(path)]=value;
        rejects([&]{decodeSessionRecord(wireFrame(invalid),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    const auto reject = [&](const Json &invalid) {
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); },
                SessionRecordCode::InvalidFields);
    };
    for (const auto path : {"/state/missions/0/trace_receiver",
             "/state/mission_board/offers/0/mission/trace_receiver",
             "/state/npc_world/people/0/missions/1/trace_receiver"}) {
        for (const Json &value : {Json(nullptr), Json(false), Json(1), Json::object(), Json::array(),
                 Json(std::string(64, 'x')), Json(std::string("x\0y", 3))}) {
            auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
        }
    }
    auto previous = body; previous["version"] = 58;
    require(decodeSessionRecord(wireFrame(previous), state.profile, content).sameWorld(state),
            "Body 58 changed existing nonempty receivers");
    for (const auto path : {"/state/missions/0/trace_receiver",
             "/state/mission_board/offers/0/mission/trace_receiver",
             "/state/npc_world/people/0/missions/1/trace_receiver"}) {
        auto older = previous; older[Json::json_pointer(path)] = ""; reject(older);
    }
    auto wrongType = body;
    auto &wrongMission = wrongType["state"]["npc_world"]["people"][0]["missions"][0];
    wrongMission["type"] = 1;
    wrongMission.erase("trace_hacker");
    wrongMission["trace_receiver"] = "Captured";
    reject(wrongType);
    // The same captured bytes remain valid without a live owner or financial world.
    auto expected = state;
    expected.missions.front().traceReceiver.reset();
    expected.missionBoard->offers.front().mission.traceReceiver.reset();
    expected.npcWorld->people.front().missions.back().traceReceiver.reset();
    for (auto &person : expected.population->people) person.ratings.credit.reset();
    for (unsigned version : {28u, 29u, 30u}) {
        auto older = body; older["version"] = version; legacyRatings(older); reject(older);
        older["state"]["missions"][0].erase("trace_receiver");
        older["state"]["mission_board"]["offers"][0]["mission"].erase("trace_receiver");
        older["state"]["npc_world"]["people"][0]["missions"][1].erase("trace_receiver");
        require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(expected),
                "Older decoding inferred a receiver or changed other world facts");
    }
    auto legacy=body;legacy["version"]=26;
    rejects([&]{decodeSessionRecord(wireFrame(legacy),state.profile,content);},SessionRecordCode::InvalidFields);
    auto omitted=body;
    for(auto *value:{&omitted["state"]["missions"][0],&omitted["state"]["mission_board"]["offers"][0]["mission"]}) {
        value->erase("npc_priority");value->erase("codes");
    }
    const auto defaults=decodeSessionRecord(wireFrame(omitted),state.profile,content);
    require(defaults.missions[0].codes.empty()&&!defaults.missions[0].npcPriority&&
        defaults.missionBoard->offers[0].mission.codes.empty()&&!defaults.missionBoard->offers[0].mission.npcPriority,
        "Omitted mission constructor facts acquired invented defaults");
}
void frameUserRecords(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.generation = 1;
    auto &mission = state.missions.front();
    mission.type = 5;
    mission.data = "Captured person é";
    mission.target.clear();
    mission.displayFile.clear();
    mission.links = {Test::companyPublic};
    mission.frameUserCrime = FrameUserCrime::Hacking;
    auto offered = mission;
    offered.id = state.missionBoard->nextMissionId++;
    offered.frameUserCrime = FrameUserCrime::Financial;
    offered.target = Test::companyInternal;
    offered.links.push_back(offered.target);
    state.missionBoard->offers = {{offered, state.date, offered.description, 0, 0}};
    auto &npc = state.npcWorld->people.front().missions.front();
    offered.id = npc.id;
    offered.frameUserCrime = FrameUserCrime::Destruction;
    npc = std::move(offered);
    const auto bytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(body["version"] == 62 && restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes,
            "Type-5 assignment, offer or NPC queue did not round trip exactly");
    for (const auto &[path, value] : std::vector<std::pair<std::string, Json>>{
             {"/version", 61}, {"/state/missions/0/frame_user_crime", "hacking"},
             {"/state/missions/0/frame_user_crime", nullptr}, {"/state/missions/0/data", "PLAYER"},
             {"/state/missions/0/target", Test::companyInternal},
             {"/state/mission_board/offers/0/mission/links", Json::array({Test::companyPublic})},
             {"/state/npc_world/people/0/missions/0/frame_user_crime", "OTHER"}}) {
        auto invalid = body;
        invalid[Json::json_pointer(path)] = value;
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    std::cout << "Captured frame-user objectives, saved placement and strict body gate passed\n";
}
void allDeletionCategories(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.generation=1;
    auto &mission=state.missions.front();
    mission.type=2;mission.data=mission.displayFile="ALL";mission.target=Test::companyInternal;
    mission.details.arguments["target_file"]=mission.displayFile;
    mission.allDeletionCategory="SCIENTIFIC";
    auto offered=mission;offered.id=state.missionBoard->nextMissionId++;
    offered.allDeletionCategory="Unknown category é";
    state.missionBoard->offers.push_back({offered,state.date,offered.description,0,0});
    auto npc=mission;npc.id=state.npcWorld->people.front().missions.front().id;
    npc.allDeletionCategory="";state.npcWorld->people.front().missions.front()=npc;
    const auto bytes=encodeSessionRecord(state,content);
    const auto restored=decodeSessionRecord(bytes,state.profile,content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored,content)==bytes,
            "ALL deletion category changed across assignment/offer/NPC storage");
    for(unsigned owner=0;owner<3;++owner) {
        auto changed=state;
        auto &job=owner==0?changed.missions.front():owner==1?changed.missionBoard->offers.back().mission:
            changed.npcWorld->people.front().missions.front();
        job.allDeletionCategory="Changed";
        require(!changed.sameWorld(state),"ALL deletion category escaped the complete-world guard");
    }
    auto typed=state;typed.missions.front().details=typed.missions.front().description;
    require(decodeSessionRecord(encodeSessionRecord(typed,content),typed.profile,content).sameWorld(typed),
            "Known ALL deletion still required copied display arguments");
    const auto body=Json::parse(bytes.begin()+8,bytes.end()-4);
    require(body["version"]==62,"ALL deletion facts used an older record body");
    for(const auto &[path,value]:std::vector<std::pair<std::string,Json>>{
        {"/version",54},{"/state/missions/0/all_deletion_category",nullptr},
        {"/state/missions/0/all_deletion_category",true},{"/state/missions/0/all_deletion_category",Json::object()},
        {"/state/missions/0/all_deletion_category",std::string(64,'x')},
        {"/state/missions/0/all_deletion_category",std::string("x\0y",3)},
        {"/state/missions/0/data","Named file"},{"/state/missions/0/type",1},
        {"/state/mission_board/offers/0/mission/all_deletion_category",nullptr},
        {"/state/npc_world/people/0/missions/0/all_deletion_category",nullptr}}) {
        auto invalid=body;invalid[Json::json_pointer(path)]=value;
        rejects([&]{decodeSessionRecord(wireFrame(invalid),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    auto expected=state;auto older=body;older["version"]=54;
    expected.missions.front().allDeletionCategory.reset();
    expected.missionBoard->offers.back().mission.allDeletionCategory.reset();
    expected.npcWorld->people.front().missions.front().allDeletionCategory.reset();
    for(const auto path:{"/state/missions/0","/state/mission_board/offers/0/mission","/state/npc_world/people/0/missions/0"})
        older[Json::json_pointer(path)].erase("all_deletion_category");
    require(decodeSessionRecord(wireFrame(older),state.profile,content).sameWorld(expected),
            "Body-54 ALL deletion inferred a category or changed other state");
    std::cout<<"Body-55 ALL deletion categories and unknown assignment/offer/NPC history passed\n";
}
void allFileTheftObjectives(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.generation = 1;
    auto &mission = state.missions.front();
    mission.type = 1; mission.data = mission.displayFile = "ALL"; mission.target = Test::companyInternal;
    mission.details.arguments["target_file"] = mission.displayFile;
    mission.payment = 1000;
    auto legacyBytes = encodeSessionRecord(state, content);
    auto legacy = Json::parse(legacyBytes.begin() + 8, legacyBytes.end() - 4);
    legacy["version"] = 48;
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(old.sameWorld(state) && !old.missions.front().allFileTheft,
            "Body-48 ALL theft inferred an objective or changed the world");
    auto &delivery = *std::ranges::find(state.hosts, Test::companyPublic, &SessionHost::address);
    delivery.files.emplace(20);
    require(delivery.files->insert({"Fixt-softw 0.dat",1,5,0,0,1,0}).has_value(),
            "Delivery fixture did not fit");
    mission.allFileTheft = AllFileTheftObjective{Test::companyPublic, 2, 10, "SOFTWARE"};
    auto offered = mission; offered.id = state.missionBoard->nextMissionId++;
    offered.allFileTheft = AllFileTheftObjective{Test::companyInternal, INT32_MIN, INT32_MAX, "Unknown category é"};
    state.missionBoard->offers.push_back({offered, state.date, offered.description, 0, 0});
    auto npc = mission; npc.id = state.npcWorld->people.front().missions.front().id;
    npc.allFileTheft = AllFileTheftObjective{state.account.bank, INT32_MAX, INT32_MIN, ""};
    state.npcWorld->people.front().missions.front() = npc;
    const auto encoded = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded,
            "ALL theft assignment, offer or NPC objective changed through the codec");
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && restored.missionBoard->offers.back().mission.allFileTheft == offered.allFileTheft &&
            restored.npcWorld->people.front().missions.front().allFileTheft == npc.allFileTheft,
            "Signed or unknown-category ALL theft facts were normalized");
    auto edge = state;
    edge.missions.front().allFileTheft->fileCount = 0;
    edge.missions.front().allFileTheft->totalSize = 0;
    edge.missions.front().allFileTheft->category = std::string(63, 'x');
    require(decodeSessionRecord(encodeSessionRecord(edge,content),edge.profile,content).sameWorld(edge),
            "Storage rejected zero counts/totals or a maximum-length raw category");
    const auto query = [&](const SessionState &world) {
        const auto &job = world.missions.front(); const auto &objective = *job.allFileTheft;
        return evaluateAllFileTheft(content, {objective.fileCount, objective.totalSize, job.payment, objective.category,
            world.findComputer(job.target)->company, world.findHost(objective.delivery)->files});
    };
    require(query(restored) == query(state) && query(restored) == AllFileTheftResult{AllFileTheftOutcome::Partial,500},
            "Restoring captured objectives changed delivery matching or partial payment");
    for (int owner = 0; owner < 3; ++owner)
        for (int field = 0; field < 4; ++field) {
            auto changed = state;
            auto &job = owner == 0 ? changed.missions.front() : owner == 1 ? changed.missionBoard->offers.back().mission :
                changed.npcWorld->people.front().missions.front();
            auto &objective = *job.allFileTheft;
            if (field == 0) objective.delivery = Test::companyInternal;
            if (field == 1) objective.fileCount = 7;
            if (field == 2) objective.totalSize = 13;
            if (field == 3) objective.category = "Changed";
            if (owner == 1 && field == 0) objective.delivery = Test::companyPublic;
            require(!changed.sameWorld(state), "ALL theft facts escaped the complete-world guard");
        }
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path,value] : std::vector<std::pair<std::string,Json>>{
        {"/version",48},{"/state/missions/0/all_file_theft",nullptr},{"/state/missions/0/all_file_theft",Json::array()},
        {"/state/missions/0/all_file_theft/extra",0},{"/state/missions/0/all_file_theft/delivery",""},
        {"/state/missions/0/all_file_theft/delivery","missing"},{"/state/missions/0/all_file_theft/delivery",std::string(64,'x')},
        {"/state/missions/0/all_file_theft/delivery",std::string("x\0y",3)},
        {"/state/missions/0/all_file_theft/category",std::string(64,'x')},
        {"/state/missions/0/all_file_theft/category",std::string("x\0y",3)},
        {"/state/missions/0/data","Named file"},{"/state/missions/0/financial_query",Json::object()},
        {"/state/missions/0/record_change",Json::object()},{"/state/missions/0/account_change",Json::object()},
        {"/state/missions/0/fine",Json::object()},{"/state/missions/0/trace_hacker","PLAYER"},
        {"/state/mission_board/offers/0/mission/all_file_theft",nullptr},
        {"/state/npc_world/people/0/missions/0/all_file_theft",nullptr}}) {
        auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
    }
    for (auto kind : {2,3,4,6,7,20}) {
        auto invalid = body; invalid["state"]["missions"][0]["type"] = kind; reject(invalid);
    }
    for (const auto key : {"file_count","total_size"})
        for (const auto &value : std::vector<Json>{-2147483649LL,2147483648LL,1.0,true,nullptr,"1"}) {
            auto invalid = body; invalid["state"]["missions"][0]["all_file_theft"][key] = value; reject(invalid);
        }
    for (const auto key : {"delivery","file_count","total_size","category"}) {
        auto invalid = body; invalid["state"]["missions"][0]["all_file_theft"].erase(key); reject(invalid);
    }
    for (auto &job : state.missions) job.allFileTheft.reset();
    state.missionBoard->offers.back().mission.allFileTheft.reset();
    state.npcWorld->people.front().missions.front().allFileTheft.reset();
    require(decodeSessionRecord(encodeSessionRecord(state,content),state.profile,content).sameWorld(state),
            "Omitted ALL theft objectives did not retain unknown history");
    std::cout << "Body-49 ALL theft objectives, signed facts, owner scope and restored delivery query passed\n";
}
void fineObjectives(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.generation=1;
    const auto original=encodeSessionRecord(state,content);
    auto legacy=Json::parse(original.begin()+8,original.end()-4);legacy["version"]=46;
    const auto old=decodeSessionRecord(wireFrame(legacy),state.profile,content);
    require(old.sameWorld(state)&&!old.missions.front().fine,"Body-46 decode invented a fine or changed owned history");
    Test::addFineObjectives(state);
    const auto encoded=encodeSessionRecord(state,content);
    const auto restored=decodeSessionRecord(encoded,state.profile,content);
    require(restored.sameWorld(state)&&encodeSessionRecord(restored,content)==encoded,
        "Fine assignment, offer or NPC queue changed through the codec");
    const auto body=Json::parse(encoded.begin()+8,encoded.end()-4);
    require(body["version"]==62&&restored.missions.front().fine->payer=="Captured old payer é"&&
        restored.missions.front().fine->destination.number==INT32_MIN&&
        restored.missionBoard->offers.back().mission.fine->dueDate==UINT32_MAX&&
        restored.npcWorld->people.front().missions.front().fine->dueDate<state.date,
        "Fine facts were inferred from current identity/account or clamped by current time");
    for(int field=0;field<5;++field) {
        auto changed=state;auto &fine=*changed.missions.front().fine;
        if(field==0)++fine.amount;
        if(field==1)++fine.dueDate;
        if(field==2)fine.payer="Changed payer";
        if(field==3)++fine.destination.number;
        if(field==4)fine.offence=state.missions.front().details;
        require(!changed.sameWorld(state),"Captured fine facts escaped the complete-world guard");
    }
    const auto reject=[&](const Json &value) {
        rejects([&]{decodeSessionRecord(wireFrame(value),state.profile,content);},SessionRecordCode::InvalidFields);
    };
    for(const auto &[path,value]:std::vector<std::pair<std::string,Json>>{
        {"/version",46},{"/state/missions/0/fine",nullptr},{"/state/missions/0/fine",Json::array()},
        {"/state/missions/0/fine/extra",0},{"/state/missions/0/fine/destination/extra",0},
        {"/state/missions/0/fine/destination/bank",""},{"/state/missions/0/fine/destination/bank","missing"},
        {"/state/missions/0/fine/destination/bank",std::string(24,'x')},
        {"/state/missions/0/fine/destination/number",std::int64_t(INT32_MAX)+1},
        {"/state/missions/0/fine/destination/number",1.0},
        {"/state/missions/0/fine/payer",""},{"/state/missions/0/fine/payer",std::string(64,'x')},
        {"/state/missions/0/fine/payer",std::string("x\0y",3)},
        {"/state/missions/0/fine/amount",std::int64_t(INT32_MIN)-1},{"/state/missions/0/fine/amount",1.0},
        {"/state/missions/0/fine/due_date",0},{"/state/missions/0/fine/due_date",-1},
        {"/state/missions/0/fine/due_date",std::uint64_t(UINT32_MAX)+1},{"/state/missions/0/fine/due_date",1.0},
        {"/state/missions/0/fine/offence",Json::object()},{"/state/missions/0/fine/offence/extra",0},
        {"/state/missions/0/target",Test::companyPublic},{"/state/missions/0/data","Unexpected"},
        {"/state/missions/0/display_file","Unexpected"},{"/state/missions/0/financial_query",Json::object()},
        {"/state/missions/0/record_change",Json::object()},{"/state/missions/0/account_change",Json::object()},
        {"/state/missions/0/trace_hacker","PLAYER"},
        {"/state/mission_board/offers/0/mission/fine",nullptr},
        {"/state/npc_world/people/0/missions/0/fine",nullptr}}) {
        auto invalid=body;invalid[Json::json_pointer(path)]=value;reject(invalid);
    }
    for(const auto path:{"/state/missions/0/fine/payer","/state/missions/0/fine/offence",
                         "/state/missions/0/fine/due_date","/state/missions/0/fine"}) {
        auto invalid=body;const Json::json_pointer pointer(path);
        const auto key=pointer.back();auto parent=pointer;parent.pop_back();invalid[parent].erase(key);reject(invalid);
    }
    auto mixed=body;mixed["state"]["missions"][0]["type"]=1;reject(mixed);
    std::cout<<"Body-47 fine objectives, raw payer/destination, offence, due date, owner order and strict fields passed\n";
}
void accountChangeObjectives(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    state.worldSchedule.reset();
    state.generation = 1;
    const auto original = encodeSessionRecord(state, content);
    auto legacy = Json::parse(original.begin() + 8, original.end() - 4);
    legacy["version"] = 28; legacyRatings(legacy);
    const auto old = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(old.sameWorld(state) && !old.missions.front().accountChange && old.npcWorld == state.npcWorld &&
                old.randomSeed == state.randomSeed && old.date == state.date,
            "Body-28 decode invented account-change objectives or changed accepted facts");
    Test::addAccountChangeObjectives(state);
    const auto encoded = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == encoded,
            "Account-change assignment, offer or NPC objective changed on decode");
    auto changed = state;
    ++changed.missions.front().accountChange->amount;
    require(!changed.sameWorld(state), "Captured account-change values escaped the world guard");
    const auto &bank = restored.financial->banks.front().accounts;
    const auto &source = std::get<OwnedFinancialAccount>(bank.find(50)->value);
    const auto &destination = std::get<OwnedFinancialAccount>(bank.find(3)->value);
    require(evaluateAccountChangeMission(content, *restored.missions.front().accountChange,
                AccountChangeMissionValues{source.balance, source.logs},
                AccountChangeMissionValues{destination.balance, destination.logs}) == AccountChangeMissionOutcome::Completed &&
                encodeSessionRecord(restored, content) == encoded,
            "Restored objective changed signed completion or published query effects");
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<std::string, Json>>{
            {"/version", 28}, {"/state/missions/0/account_change", nullptr},
            {"/state/missions/0/account_change", Json::array()},
            {"/state/missions/0/account_change/source/bank", "missing"},
            {"/state/missions/0/account_change/destination/bank", "missing"},
            {"/state/missions/0/account_change/source/bank", ""},
            {"/state/missions/0/account_change/source/bank", std::string(24, 'x')},
            {"/state/missions/0/account_change/source/bank", std::string("x\0y", 3)},
            {"/state/missions/0/account_change/destination/extra", 0},
            {"/state/missions/0/account_change/extra", 0},
            {"/state/missions/0/target", Test::companyPublic},
            {"/state/missions/0/display_file", "unexpected"}, {"/state/missions/0/data", "unexpected"},
            {"/state/missions/0/financial_query", Json::object()},
            {"/state/missions/0/record_change", Json::object()}, {"/state/missions/0/trace_hacker", "PLAYER"},
            {"/state/mission_board/offers/0/mission/account_change", nullptr},
            {"/state/npc_world/people/0/missions/0/account_change", nullptr}}) {
        auto forged = body; forged[Json::json_pointer(path)] = value; reject(forged);
    }
    for (const auto field : {"source/number", "destination/number", "amount", "source_balance", "destination_balance"})
        for (const auto &value : std::vector<Json>{2147483648LL, -2147483649LL, 1.0, true, nullptr, "0"}) {
            auto forged = body;
            forged[Json::json_pointer(std::string("/state/missions/0/account_change/") + field)] = value;
            reject(forged);
        }
    for (const auto field : {"source", "destination", "amount", "source_balance", "destination_balance"}) {
        auto forged = body; forged["state"]["missions"][0]["account_change"].erase(field); reject(forged);
    }
    for (const auto field : {"bank", "number"}) {
        auto forged = body; forged["state"]["missions"][0]["account_change"]["source"].erase(field); reject(forged);
    }
    auto forged = body;
    forged["state"]["missions"][0]["type"] = 1;
    reject(forged);
    auto unknown = state;
    unknown.financial.reset();
    const auto missing = encodeSessionRecord(unknown, content);
    require(decodeSessionRecord(missing, state.profile, content).sameWorld(unknown) &&
                encodeSessionRecord(state, content) == encoded,
            "Objective decode fabricated missing banks, ran initialization or changed the source");
    std::cout << "Account-change signed objectives, shared references, NPC/offers, malformed wire and body-28 conversion passed\n";
}
void gatewayValueRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    auto body = Json::parse(unknown.begin()+8, unknown.end()-4);
    require(!body["state"]["gateway"].contains("definition_value"), "Encoding inferred a gateway definition value");
    auto nulls = body; nulls["state"]["gateway"]["definition_value"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(nulls), state.profile, content), content) == unknown,
        "Null gateway value was initialized");
    auto older = body; older["version"] = 37; legacyRatings(older);
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(state), "Body-37 conversion changed facts");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    auto bad = older; bad["state"]["gateway"]["definition_value"] = nullptr; reject(bad);
    Test::addSeizureState(state);
    useLegacyScheduleRows(state);
    for (const auto value : {INT32_MIN, -1, 0, 1, INT32_MAX}) {
        auto changed = state; changed.gateway.definitionValue = value;
        const auto bytes = encodeSessionRecord(changed, content);
        require(!changed.sameWorld(state) && decodeSessionRecord(bytes, state.profile, content).sameWorld(changed),
            "Captured gateway value was lost, normalized or escaped world comparison");
        require(decodeSessionRecord(bytes, state.profile, content).obituary == state.obituary,
            "Captured gateway value recalculated an obituary");
    }
    for (const auto &value : std::vector<Json>{false, 1.0, "0", Json::array(), Json::object(),
            std::int64_t(INT32_MIN)-1, std::int64_t(INT32_MAX)+1}) {
        bad = body; bad["state"]["gateway"]["definition_value"] = value; reject(bad);
    }
}
void progressRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    auto body = Json::parse(unknown.begin()+8, unknown.end()-4);
    require(!body["state"].contains("progress"), "Encoding invented current progress");
    auto nulls = body; nulls["state"]["progress"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(nulls), state.profile, content), content) == unknown,
        "Null progress was initialized");
    auto zero = state; zero.progress = SessionProgress{0, 0, 0};
    require(!zero.sameWorld(state) &&
            decodeSessionRecord(encodeSessionRecord(zero, content), state.profile, content).progress == zero.progress,
        "Known zero progress became unknown or escaped complete-world comparison");
    auto older = body; older["version"] = 36; legacyRatings(older);
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(state), "Body-36 conversion changed world facts");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    auto bad = older; bad["state"]["progress"] = nullptr; reject(bad);
    Test::addSeizureState(state);
    useLegacyScheduleRows(state);
    for (const auto lives : {INT32_MIN, -1, 0, 1, INT32_MAX}) {
        state.progress = SessionProgress{lives, INT32_MAX, INT32_MIN};
        require(decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content).sameWorld(state),
            "Raw current progress changed on reload");
        for (const auto member : {&SessionProgress::livesRuined, &SessionProgress::systemsDestroyed}) {
            auto changed = state; (*changed.progress).*member = 42;
            require(!changed.sameWorld(state), "Current progress escaped complete-world comparison");
            require(decodeSessionRecord(encodeSessionRecord(changed, content), state.profile, content).obituary == state.obituary,
                "Current progress edits recomputed a terminal result");
        }
    }
    const auto bytes = encodeSessionRecord(state, content);
    body = Json::parse(bytes.begin()+8, bytes.end()-4);
    auto legacyProgress = body;
    legacyProgress["version"] = 62;
    Test::convertToLegacyRecurringRows(legacyProgress, {"loan-interest"});
    legacyProgress["state"]["progress"].erase("completed_objectives");
    legacyProgress["state"]["progress"]["special_missions"] = INT32_MIN;
    require(decodeSessionRecord(wireFrame(legacyProgress), state.profile, content).sameWorld(state),
            "Legacy progress mask changed when decoding a historical interest row");
    for (const auto key : {"lives_ruined", "systems_destroyed", "special_missions"}) {
        for (const auto &value : std::vector<Json>{nullptr, false, 1.0, "0", Json::array(), Json::object(),
                std::int64_t(INT32_MIN)-1, std::int64_t(INT32_MAX)+1}) {
            bad = legacyProgress; bad["state"]["progress"][key] = value; reject(bad);
        }
        bad = legacyProgress; bad["state"]["progress"].erase(key); reject(bad);
    }
    bad = body; bad["state"]["progress"]["extra"] = 1; reject(bad);
    bad = legacyProgress; bad["version"] = 36; legacyRatings(bad); reject(bad);

    auto extended = state;
    extended.progress->completedObjectives.insert(UINT32_MAX);
    require(!extended.sameWorld(state), "Extended objective escaped complete-world comparison");
    const auto namedBytes = encodeSessionRecord(extended, content);
    auto named = Json::parse(namedBytes.begin() + 8, namedBytes.end() - 4);
    require(named["version"] == 148 &&
                named["state"]["progress"]["completed_objectives"] == Json::array({31u, UINT32_MAX}) &&
                decodeSessionRecord(namedBytes, state.profile, content).sameWorld(extended),
            "Extended completion did not preserve both the old high bit and the new objective");
    bad = named;
    bad["state"]["progress"]["completed_objectives"].push_back(UINT32_MAX);
    reject(bad);
    bad = named;
    bad["version"] = 127;
    Test::convertToLegacyRecurringRows(bad, {"loan-interest"});
    reject(bad);
}
void linuxRandomRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    for (const auto &[seed, first] : std::array{std::pair{0u, 1804289383}, std::pair{0x80000000u, 1336741213},
                                               std::pair{0xffffffffu, 254925627}})
        require(SessionRandom::fromLinuxSeed(seed).draw(0, INT32_MAX) == first, "Linux seed expansion changed");
    auto random = SessionRandom::fromLinuxSeed(7);
    for (const auto expected : {1045618677, 1863967299, 1272579899, 461085871})
        require(random.draw(0, INT32_MAX) == expected, "Linux opening samples changed");
    for (int i = 4; i < 87516; ++i)
        random.draw(0, INT32_MAX);
    state.randomSeed = random.state();
    const auto encoded = encodeSessionRecord(state, content);
    const auto wire = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    const auto restored = decodeSessionRecord(encoded, state.profile, content);
    require(wire["version"] == 140 && encodeSessionRecord(restored, content) == encoded && restored.sameWorld(state),
            "Linux RNG state changed during save round trip");
    auto resumed = SessionRandom(restored.randomSeed);
    require(resumed.draw(0, INT32_MAX) == 0x072b476f, "Reload lost the next registration draw");
    for (int i = 87517; i < 89301; ++i)
        resumed.draw(0, INT32_MAX);
    require(resumed.draw(0, INT32_MAX) == 0x128104ee, "Reload lost the inquiry draw stream");
    const auto before = resumed.state();
    try {
        resumed.draw(3, 2);
        throw std::runtime_error("Linux RNG accepted a reversed draw range");
    } catch (const std::invalid_argument &) {
        require(resumed.state() == before, "A rejected draw advanced the Linux stream");
    }
    auto reference = resumed;
    reference.draw(INT32_MIN, INT32_MAX);
    require(resumed.draw(-3, -3) == -3 && resumed.state() == reference.state(),
            "A fixed bound did not consume exactly one Linux draw");

    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    auto bad = wire;
    bad["version"] = 139;
    reject(bad);
    bad = wire;
    bad["state"]["random_state"] = 7;
    reject(bad);
    bad = wire;
    bad["state"]["random_state"]["algorithm"] = "unknown";
    reject(bad);
    bad = wire;
    bad["state"]["random_state"]["oldest"] = 31;
    reject(bad);
    bad = wire;
    bad["state"]["random_state"]["words"].erase(0);
    reject(bad);
    bad = wire;
    bad["state"]["random_state"]["words"][2] = 4294967296ULL;
    reject(bad);
    bad = wire;
    bad["state"]["random_state"]["words"] = std::array<std::uint32_t, 31>{};
    reject(bad);
}
void winningCodeRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto legacy = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(legacy, state.profile, content).winningCodeMask,
            "A legacy save invented a winning-code mask");
    auto captured = state;
    captured.winningCodeMask = 0x78563412u;
    const auto saved = encodeSessionRecord(captured, content);
    const auto wire = Json::parse(saved.begin() + 8, saved.end() - 4);
    require(wire["version"] == 129 && wire["state"]["winning_code_mask"] == 0x78563412u &&
                !state.sameWorld(captured) && decodeSessionRecord(saved, state.profile, content).sameWorld(captured),
            "The saved winning-code mask was changed or ignored");
    for (const auto &invalid : std::vector<Json>{nullptr, "0x78563412", -1, 0x78563400u, 0xff563412u, 1ull << 32}) {
        auto bad = wire;
        bad["state"]["winning_code_mask"] = invalid;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    auto older = wire;
    older["version"] = 128;
    rejects([&] { decodeSessionRecord(wireFrame(older), state.profile, content); }, SessionRecordCode::InvalidFields);
}
void seizureRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto unknownBytes = encodeSessionRecord(state, content);
    auto unknown = Json::parse(unknownBytes.begin() + 8, unknownBytes.end() - 4);
    require(!unknown["state"].contains("obituary") && !unknown["state"]["gateway"].contains("proximity"),
        "Encoding invented terminal or proximity facts");
    auto nulls = unknown; nulls["state"]["obituary"] = nullptr; nulls["state"]["gateway"]["proximity"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(nulls), state.profile, content), content) == unknownBytes,
        "Unknown terminal/proximity facts were initialized");
    auto older = unknown; older["version"] = 35; legacyRatings(older);
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(state), "Older decoding changed world facts");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    auto bad = older; bad["state"]["obituary"] = nullptr; reject(bad);
    bad = older; bad["state"]["gateway"]["proximity"] = nullptr; reject(bad);
    for (const auto proximity : {INT32_MIN, -1, 0, 1, INT32_MAX}) {
        auto value = state; value.gateway.proximity = proximity;
        require(!value.sameWorld(state) && decodeSessionRecord(encodeSessionRecord(value, content), state.profile, content).sameWorld(value),
            "Known proximity was lost or escaped world comparison");
    }
    Test::addSeizureState(state);
    useLegacyScheduleRows(state);
    state.validate(content);
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 148 && decodeSessionRecord(encoded, state.profile, content).sameWorld(state),
        "Seizure payloads, ordering or terminal snapshot changed on reload");
    const auto &events = state.worldSchedule->events;
    require(events[0].kind == WorldEventKind::GatewaySeizureWarning && events[0].sequence == 3 &&
        events[1].kind == WorldEventKind::GatewaySeizure && events[1].sequence == 2 && events[2].sequence == 4,
        "Seizure insertion/date order changed");
    auto queue = *state.worldSchedule;
    const auto originalQueue = queue;
    bool rejected = false;
    try { queue.insertSeizure(WorldEventKind::Pack, state.date, *events[1].seizure); }
    catch (const std::exception &) { rejected = true; }
    require(rejected && queue == originalQueue, "Invalid seizure insertion consumed sequence or changed the queue");
    auto absentDate = body; absentDate["state"]["world_schedule"]["events"][0]["seizure"].erase("wrapped_date");
    auto nullDate = absentDate; nullDate["state"]["world_schedule"]["events"][0]["seizure"]["wrapped_date"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(absentDate), state.profile, content), content) ==
            encodeSessionRecord(decodeSessionRecord(wireFrame(nullDate), state.profile, content), content),
        "Unknown wrapped-event date was inferred or changed");
    auto changed = state; changed.worldSchedule->events[0].seizure->gatewayId = -7;
    changed.worldSchedule->events[0].seizure->wrappedDate = state.date + 40;
    require(!changed.sameWorld(state) && changed.worldSchedule->events[1].seizure == events[1].seizure,
        "Warning edits escaped world comparison or aliased another payload");
    for (const auto member : {&SessionObituary::money, &SessionObituary::uplink, &SessionObituary::neuromancer,
            &SessionObituary::specialMissions, &SessionObituary::livesRuined, &SessionObituary::systemsDestroyed,
            &SessionObituary::highSecurityHacks, &SessionObituary::score}) {
        changed = state; (*changed.obituary).*member = 42;
        require(!changed.sameWorld(state), "A captured obituary statistic escaped world comparison");
    }
    changed = state; changed.obituary->date++; require(!changed.sameWorld(state), "Terminal date escaped world comparison");
    changed = state; changed.obituary->handle += "x"; require(!changed.sameWorld(state), "Captured handle escaped world comparison");
    changed = state; changed.obituary->demo = false; require(!changed.sameWorld(state), "Terminal flag escaped world comparison");
    changed = state; changed.obituary->warez = true; require(!changed.sameWorld(state), "Terminal flag escaped world comparison");
    changed = state; changed.account.balance = 123; changed.date += 1; changed.uplinkRating = 1;
    require(decodeSessionRecord(encodeSessionRecord(changed, content), state.profile, content).obituary == state.obituary,
        "Decoding recomputed the obituary from later world values");
    for (const auto &value : std::vector<Json>{false, 1.0, "0", Json::array(), Json::object(),
                                            std::int64_t(INT32_MIN)-1, std::int64_t(INT32_MAX)+1}) {
        bad = body; bad["state"]["gateway"]["proximity"] = value; reject(bad);
        for (const auto key : {"money", "uplink", "neuromancer", "special_missions", "lives_ruined", "systems_destroyed", "high_security_hacks", "score"}) {
            bad = body; bad["state"]["obituary"][key] = value; reject(bad);
        }
        bad = body; bad["state"]["world_schedule"]["events"][0]["seizure"]["gateway_id"] = value; reject(bad);
    }
    for (const auto key : {"demo", "warez"}) { bad = body; bad["state"]["obituary"][key] = 1; reject(bad); }
    for (const auto &value : std::vector<Json>{"", std::string(128,'x'), std::string("bad\0name",8)}) {
        bad = body; bad["state"]["obituary"]["handle"] = value; reject(bad);
        bad = body; bad["state"]["world_schedule"]["events"][0]["seizure"]["name"] = value; reject(bad);
    }
    for (const auto key : {"handle", "reason", "score", "demo"}) { bad = body; bad["state"]["obituary"].erase(key); reject(bad); }
    bad = body; bad["state"]["obituary"]["date"] = 0; reject(bad);
    bad = body; bad["state"]["obituary"]["reason"]["key"] = "missing.key"; reject(bad);
    bad = body; bad["state"]["obituary"]["extra"] = 1; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0].erase("seizure"); reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["agent"] = "PLAYER"; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][0]["seizure"]["wrapped_date"] = 0; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][1]["seizure"]["wrapped_date"] = state.date; reject(bad);
    bad = body; bad["state"]["world_schedule"]["events"][3]["seizure"] = body["state"]["world_schedule"]["events"][1]["seizure"]; reject(bad);
    bad = body; bad["version"] = 35; legacyRatings(bad); bad["state"].erase("obituary"); bad["state"]["gateway"].erase("proximity"); reject(bad);

    auto packed = decodeSessionRecord(encoded, state.profile, content);
    upgradeLegacyWorldSchedule(*packed.worldSchedule);
    auto &packedWarning = packed.worldSchedule->events.front();
    require(isGatewaySeizureWarningEvent(packedWarning) && packedWarning.kind == WorldEventKind::Pack &&
                packedWarning.seizure == events.front().seizure && packedWarning.sequence == events.front().sequence &&
                packedWarning.date == events.front().date,
            "Migration lost the captured warning or its queue identity");
    packedWarning.seizure->reason = {"hacker-elite:world.gateway-seizure", "hacker-elite:seizure.disavowed.reason",
        {{"date", std::string("Fixture date")}, {"reason", std::string(4096, 'x')}}};
    const auto packedBytes = encodeSessionRecord(packed, content);
    const auto packedBody = Json::parse(packedBytes.begin() + 8, packedBytes.end() - 4);
    require(packedBody["version"] == 149 && decodeSessionRecord(packedBytes, state.profile, content).sameWorld(packed),
            "The saved pack event lost its structured seizure reason");
    bad = packedBody;
    bad["version"] = 148;
    reject(bad);
    bad = packedBody;
    bad["state"]["world_schedule"]["events"][0].erase("seizure");
    reject(bad);
    bad = packedBody;
    bad["state"]["world_schedule"]["events"][0]["pack"]["payload"] = "";
    reject(bad);
    bad = packedBody;
    bad["state"]["world_schedule"]["events"][3]["seizure"] = packedBody["state"]["world_schedule"]["events"][0]["seizure"];
    reject(bad);
}
void personNameRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && !body["state"].contains("person_names"),
            "Encoding invented unknown naming pools");
    const auto reject = [&](const Json &changed) {
        rejects([&] { decodeSessionRecord(wireFrame(changed), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &pools : {SessionPersonNames{}, SessionPersonNames{"Ada\nZoë", "Smith\tJones\n", "Alias Alias"},
                             SessionPersonNames{std::string(65536, 'a'), "", std::string(65534, 'b') + "é"}}) {
        auto known = state; known.personNames = pools;
        require(!known.sameWorld(state), "Naming pools escaped complete-world comparison");
        const auto bytes = encodeSessionRecord(known, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.personNames == pools && restored.sameWorld(known) && encodeSessionRecord(restored, content) == bytes,
                "Naming pools lost order, raw bytes, exhausted state or unrelated facts on reload");
        for (auto field : {&SessionPersonNames::forenames, &SessionPersonNames::surnames, &SessionPersonNames::aliases}) {
            auto changed = known; (changed.personNames.value().*field) += "x";
            require(!changed.sameWorld(known), "A changed naming pool escaped complete-world comparison");
        }
    }
    auto explicitUnknown = body; explicitUnknown["state"]["person_names"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(explicitUnknown), state.profile, content), content) == encoded,
            "Null naming pools did not retain unknown semantics");
    const Json pools{{"forenames", "Ada"}, {"surnames", "Smith"}, {"aliases", ""}};
    for (const auto &bad : std::vector<Json>{false, 0, "names", Json::array(), Json::object()}) {
        auto changed = body; changed["state"]["person_names"] = bad; reject(changed);
    }
    for (const auto key : {"forenames", "surnames", "aliases"}) {
        auto missing = body; missing["state"]["person_names"] = pools;
        missing["state"]["person_names"].erase(key); reject(missing);
        for (const auto &bad : std::vector<Json>{nullptr, false, 1, Json::array(), Json::object(),
                                               std::string(65537, 'a'), std::string("x\0y", 3)}) {
            auto changed = body; changed["state"]["person_names"] = pools;
            changed["state"]["person_names"][key] = bad; reject(changed);
        }
    }
    auto extra = body; extra["state"]["person_names"] = pools;
    extra["state"]["person_names"]["source"] = "data/fornames.txt"; reject(extra);
    for (const auto &bad : {std::string(65537, 'a'), std::string("x\0y", 3), std::string(1, char(0xff))}) {
        for (auto field : {&SessionPersonNames::forenames, &SessionPersonNames::surnames, &SessionPersonNames::aliases}) {
            auto changed = state; changed.personNames.emplace(); changed.personNames.value().*field = bad;
            rejects([&] { encodeSessionRecord(changed, content); }, SessionRecordCode::InvalidFields);
        }
    }
    auto older = body; older["version"] = 34; legacyRatings(older);
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(state),
            "Older decoding initialized naming pools");
    for (const auto &value : std::vector<Json>{nullptr, pools}) {
        older["state"]["person_names"] = value; reject(older);
    }
}
void gatewayInstanceRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && !body["state"]["gateway"].contains("instance_id"),
        "Encoding invented an unknown gateway instance ID");
    for (const auto id : {INT32_MIN, -1, 0, 1, INT32_MAX}) {
        auto known = state; known.gateway.instanceId = id;
        require(!known.sameWorld(state), "Gateway identity escaped complete-world comparison");
        const auto bytes = encodeSessionRecord(known, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.gateway.instanceId == id && restored.sameWorld(known) && encodeSessionRecord(restored, content) == bytes,
            "Gateway instance ID changed or regenerated on reload");
    }
    auto explicitUnknown = body; explicitUnknown["state"]["gateway"]["instance_id"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(explicitUnknown), state.profile, content), content) == encoded,
        "Null gateway ID did not remain unknown");
    for (const auto &bad : std::vector<Json>{false, 1.0, "0", Json::array(), Json::object(),
                                            std::int64_t(INT32_MIN) - 1, std::int64_t(INT32_MAX) + 1}) {
        auto malformed = body; malformed["state"]["gateway"]["instance_id"] = bad;
        rejects([&] { decodeSessionRecord(wireFrame(malformed), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    auto older = body; older["version"] = 33; legacyRatings(older);
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(state),
        "Older decoding initialized a gateway identity");
    for (const auto &value : std::vector<Json>{nullptr, 0}) {
        older["state"]["gateway"]["instance_id"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(older), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
}
void companyAdministrators(SessionState state, const ContentSet &content) {
    Test::addCompanyWorld(state); state.generation = 1;
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin() + 8, encoded.end() - 4);
    require(body["version"] == 62 && !body["state"]["company_world"]["companies"][0].contains("administrator"),
            "Encoding invented an administrator for an uncaptured company");
    const auto reject = [&](const Json &value) {
        rejects([&] { decodeSessionRecord(wireFrame(value), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &name : {std::string{}, std::string("Unlisted"), std::string("Unresolved administrator é"),
                             std::string(125, 'x') + "é"}) {
        auto known = state;
        known.companyWorld->companies.front().administrator = name;
        require(!known.sameWorld(state), "World comparison ignored a captured company administrator");
        const auto bytes = encodeSessionRecord(known, content);
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.sameWorld(known) && encodeSessionRecord(restored, content) == bytes &&
                    restored.companyWorld->companies.front().administrator == name && !restored.population,
                "Administrator storage normalized a name, inferred people or lost a known empty value");
    }
    auto explicitUnknown = body;
    explicitUnknown["state"]["company_world"]["companies"][0]["administrator"] = nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(explicitUnknown), state.profile, content), content) == encoded,
            "Null administrator did not retain unknown storage semantics");
    for (const auto &bad : std::vector<Json>{false, 1, Json::array(), Json::object(),
                                           std::string(128, 'x'), std::string("bad\0name", 8)}) {
        auto malformed = body;
        malformed["state"]["company_world"]["companies"][0]["administrator"] = bad; reject(malformed);
    }
    for (const auto &bad : {std::string(126, 'x') + "é", std::string(1, char(0xff)), std::string("bad\0name", 8)}) {
        auto invalid = state; invalid.companyWorld->companies.front().administrator = bad;
        rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    }
    auto legacy = body; legacy["version"] = 32; legacyRatings(legacy);
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(legacy), state.profile, content), content) == encoded,
            "Body-32 conversion generated an administrator or changed prior facts");
    legacy["state"]["company_world"]["companies"][0]["administrator"] = nullptr; reject(legacy);
    legacy["state"]["company_world"]["companies"][0]["administrator"] = "Unlisted"; reject(legacy);
    auto shared = state;
    shared.companyWorld->companies.push_back({"Another company", {}, {}, 0, 0, 0, 0, false});
    for (auto &company : shared.companyWorld->companies) company.administrator = "Shared administrator";
    const auto bytes = encodeSessionRecord(shared, content);
    require(decodeSessionRecord(bytes, state.profile, content).sameWorld(shared),
            "Administrator storage imposed person resolution or uniqueness absent from native names");
    std::cout << "Company administrator unknown/empty/raw identities, byte bounds, legacy rejection and complete-world equality passed\n";
}
void companyManagingDirectors(SessionState state, const ContentSet &content) {
    Test::addCompanyWorld(state); state.generation = 1;
    state.companyWorld->companies[0].administrator = "Saved administrator";
    const auto encoded = encodeSessionRecord(state, content);
    const auto body = Json::parse(encoded.begin()+8,encoded.end()-4);
    require(body["version"]==62 && !body["state"]["company_world"]["companies"][0].contains("managing_director"),
            "Encoding invented an unknown managing director");
    for (const auto &name : {std::string{},std::string("Unlisted"),std::string("Unresolved director é"),std::string(125,'x')+"é"}) {
        auto known=state; known.companyWorld->companies[0].managingDirector=name;
        require(!known.sameWorld(state),"Complete-world authority ignored a director change");
        const auto bytes=encodeSessionRecord(known,content);
        const auto restored=decodeSessionRecord(bytes,state.profile,content);
        require(restored.sameWorld(known) && encodeSessionRecord(restored,content)==bytes &&
                restored.companyWorld->companies[0].administrator=="Saved administrator" && !restored.population,
                "Director storage changed identity, inferred people or lost independent administrator facts");
    }
    auto unknown=body; unknown["state"]["company_world"]["companies"][0]["managing_director"]=nullptr;
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(unknown),state.profile,content),content)==encoded,
            "Null managing director did not retain unknown semantics");
    for (const auto &bad : std::vector<Json>{false,1,Json::array(),Json::object(),std::string(128,'x'),std::string("bad\0name",8)}) {
        auto malformed=body;malformed["state"]["company_world"]["companies"][0]["managing_director"]=bad;
        rejects([&]{decodeSessionRecord(wireFrame(malformed),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    for (const auto &bad : {std::string(126,'x')+"é",std::string(1,char(0xff)),std::string("bad\0name",8)}) {
        auto invalid=state;invalid.companyWorld->companies[0].managingDirector=bad;
        rejects([&]{encodeSessionRecord(invalid,content);},SessionRecordCode::InvalidFields);
    }
    auto legacy=body;legacy["version"]=43;stripActorConnections(legacy);
    require(encodeSessionRecord(decodeSessionRecord(wireFrame(legacy),state.profile,content),content)==encoded,
            "Body-43 conversion generated a director or changed existing facts");
    for(const auto &value : std::vector<Json>{nullptr,"Unlisted"}) {
        legacy["state"]["company_world"]["companies"][0]["managing_director"]=value;
        rejects([&]{decodeSessionRecord(wireFrame(legacy),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    auto shared=state;shared.companyWorld->companies.push_back({"Other company",{},{},0,0,0,0,false});
    for(auto &company:shared.companyWorld->companies)company.managingDirector="Shared director";
    require(decodeSessionRecord(encodeSessionRecord(shared,content),state.profile,content).sameWorld(shared),
            "Director storage imposed name uniqueness or person resolution");
}
void actorRecords(SessionState state, const ContentSet &content) {
    const auto base = state;
    Test::addFinancialWorld(state);
    Test::addNpcWorld(state);
    useLegacyScheduleRows(state);
    state.generation = 1;
    const auto absent = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(absent, state.profile, content).actorWorld,
            "Encoding inferred a canonical actor cohort");
    Test::addActorWorld(state);
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes,
            "Actor references, mailbox facts or cohort order changed on restore");
    require(restored.actorFacts(PlayerActor{})->name == "PLAYER" &&
            restored.actorFacts(PlayerActor{})->localHost == "127.0.0.1" &&
            restored.actorFacts(PlayerActor{})->status == INT32_MIN &&
            restored.actorFacts(MailboxActor{"Fixture Company"})->name == "internal@Fixture Company.net" &&
            restored.actorFacts(MailboxActor{"Fixture Company"})->localHost == Test::companyInternal,
            "Actor binding duplicated Player or inferred the mailbox's public host");
    auto campaign = state;
    campaign.setCampaignProgramVersion("revelation", 0.2f);
    campaign.findPerson(7)->agent = SessionAgentFacts{"Saved alias"};
    campaign.findPerson(7)->ratings.uplink = 0;
    campaign.plotAgents.emplace("station-manager", 7);
    const auto campaignBytes = encodeSessionRecord(campaign, content);
    auto campaignBody = Json::parse(campaignBytes.begin() + 8, campaignBytes.end() - 4);
    Test::convertToLegacyRecurringRows(campaignBody, {"loan-interest"});
    campaignBody["version"] = 99;
    auto &campaignFacts = campaignBody["state"];
    campaignFacts["plot_revelation_version"] = campaignFacts.at("campaign_programs").at("revelation");
    campaignFacts.erase("campaign_programs");
    const auto reopenedCampaign = decodeSessionRecord(campaignBytes, state.profile, content);
    require(reopenedCampaign.sameWorld(campaign) &&
                encodeSessionRecord(reopenedCampaign, content) == campaignBytes &&
                decodeSessionRecord(wireFrame(campaignBody), state.profile, content).sameWorld(campaign),
            "Campaign role or Person identity changed on record round trip");
    for (const auto &[path, value] : std::initializer_list<std::pair<const char *, Json>>{
             {"/version", 98u},
             {"/state/plot_agents/0/role", "bad role"},
             {"/state/plot_agents/0/person", 9u},
             {"/state/plot_agents/0/person", 999u},
             {"/state/plot_agents", Json::array({campaignBody["state"]["plot_agents"][0],
                                                campaignBody["state"]["plot_agents"][0]})}}) {
        auto malformed = campaignBody;
        malformed[Json::json_pointer(path)] = value;
        rejects([&] { decodeSessionRecord(wireFrame(malformed), state.profile, content); },
                SessionRecordCode::InvalidFields);
    }
    campaign.plotAgents.clear();
    campaign.plotPersonNames.emplace("station-manager", "Original name");
    const auto namedBytes = encodeSessionRecord(campaign, content);
    auto namedBody = Json::parse(namedBytes.begin() + 8, namedBytes.end() - 4);
    Test::convertToLegacyRecurringRows(namedBody, {"loan-interest"});
    namedBody["version"] = 137;
    const auto reopenedName = decodeSessionRecord(namedBytes, state.profile, content);
    require(reopenedName.sameWorld(campaign) &&
                decodeSessionRecord(wireFrame(namedBody), state.profile, content).sameWorld(campaign) &&
                reopenedName.plotPersonNames == campaign.plotPersonNames &&
                encodeSessionRecord(reopenedName, content) == namedBytes,
            "A campaign name without an Agent binding did not survive reopening");
    for (const auto &[path, value] : std::initializer_list<std::pair<const char *, Json>>{
             {"/version", 136u},
             {"/state/plot_agent_names/0/role", "bad role"},
             {"/state/plot_agent_names/0/name", ""},
             {"/state/plot_agent_names/0/name", std::string(128, 'a')},
             {"/state/plot_agent_names", Json::array({namedBody["state"]["plot_agent_names"][0],
                                                     namedBody["state"]["plot_agent_names"][0]})}}) {
        auto malformed = namedBody;
        malformed[Json::json_pointer(path)] = value;
        rejects([&] { decodeSessionRecord(wireFrame(malformed), state.profile, content); },
                SessionRecordCode::InvalidFields);
    }
    auto changed = state;
    changed.npcWorld->people[0].status = 17;
    require(changed.actorFacts(PersonActor{7})->status == 17 && changed.actorWorld == state.actorWorld,
            "Population actor status has a second owner");
    std::swap(changed.actorWorld->order[0], changed.actorWorld->order[2]);
    require(!changed.sameWorld(state), "Actor insertion order escaped the full-world guard");
    changed = state; changed.actorWorld->mailboxes[0].status = INT32_MAX;
    require(!changed.sameWorld(state), "Mailbox facts escaped the full-world guard");
    changed.actorWorld->mailboxes[0].status = 0;
    require(decodeSessionRecord(encodeSessionRecord(changed, content), state.profile, content)
                .actorFacts(MailboxActor{"Fixture Company"})->status == 0,
            "A captured zero mailbox status became unknown");
    changed.actorWorld->mailboxes[0].localHost.reset();
    changed.actorWorld->mailboxes[0].status.reset();
    changed.npcWorld.reset();
    const auto unknown = decodeSessionRecord(encodeSessionRecord(changed, content), state.profile, content);
    require(!unknown.actorFacts(PlayerActor{})->status && !unknown.actorFacts(PersonActor{7})->status &&
            !unknown.actorFacts(MailboxActor{"Fixture Company"})->status &&
            !unknown.actorFacts(MailboxActor{"Fixture Company"})->localHost,
            "Unknown actor facts became invented hosts or zero statuses");
    auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    const auto reject = [&](const Json &invalid) {
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/version", 31}, {"/state/actor_world", Json::array()}, {"/state/actor_world/extra", 0},
        {"/state/actor_world/order", Json::array()}, {"/state/actor_world/order/0/kind", "unknown"},
        {"/state/actor_world/order/0/company", "missing"}, {"/state/actor_world/order/1/person", 0},
        {"/state/actor_world/order/1/person", 7.0}, {"/state/actor_world/order/1/person", 1000},
        {"/state/actor_world/order/1/person", -1}, {"/state/actor_world/order/2/person", 7},
        {"/state/actor_world/order/2", {{"kind", "player"}, {"company", "Fixture Company"}}},
        {"/state/actor_world/mailboxes", Json::array()}, {"/state/actor_world/mailboxes/0/company", "missing"},
        {"/state/actor_world/mailboxes/0/local_host", "missing"}, {"/state/actor_world/mailboxes/0/local_host", ""},
        {"/state/actor_world/mailboxes/0/status", 2147483648LL}, {"/state/actor_world/mailboxes/0/status", -2147483649LL},
        {"/state/actor_world/mailboxes/0/status", true}, {"/state/actor_world/mailboxes/0/status", 0.0},
        {"/state/actor_world/mailboxes/0/extra", 0}, {"/state/company_world", nullptr}, {"/state/population", nullptr}}) {
        auto invalid = body; invalid[Json::json_pointer(path)] = value; reject(invalid);
    }
    for (const auto key : {"order", "mailboxes"}) {
        auto invalid = body; invalid["state"]["actor_world"].erase(key); reject(invalid);
    }
    for (const auto key : {"company", "local_host", "status"}) {
        auto invalid = body; invalid["state"]["actor_world"]["mailboxes"][0].erase(key); reject(invalid);
    }
    auto duplicate = body; duplicate["state"]["actor_world"]["order"][0] = {{"kind", "player"}}; reject(duplicate);
    duplicate = body; duplicate["state"]["actor_world"]["mailboxes"].push_back(duplicate["state"]["actor_world"]["mailboxes"][0]); reject(duplicate);
    auto reversed = body;
    std::swap(reversed["state"]["actor_world"]["order"][1], reversed["state"]["actor_world"]["order"][3]); reject(reversed);
    auto collision = body;
    collision["state"]["company_world"]["companies"][0]["mailbox"] = state.population->people[0].name; reject(collision);
    auto older = body; older["version"] = 31; legacyRatings(older); older["state"].erase("actor_world");
    Test::convertToLegacyRecurringRows(older, {"loan-interest"});
    auto expected = state; expected.actorWorld.reset();
    require(decodeSessionRecord(wireFrame(older), state.profile, content).sameWorld(expected),
            "Body-31 decoding inferred an actor order or changed accepted facts");
    auto explicitUnknown = older; explicitUnknown["version"] = 32; legacyRatings(explicitUnknown); explicitUnknown["state"]["actor_world"] = nullptr;
    require(decodeSessionRecord(wireFrame(explicitUnknown), state.profile, content).sameWorld(expected),
            "Explicit unknown cohort was initialized");
    state.npcWorld->people[0].missions[1].traceHacker = "internal@Fixture Company.net";
    require(decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content).sameWorld(state),
            "A type-6 captured mailbox lost its canonical binding");
    state.actorWorld.reset();
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
    auto empty = base; empty.generation = 1;
    empty.companyWorld.emplace(); empty.population.emplace();
    empty.actorWorld = SessionActorWorld{{PlayerActor{}}, {}};
    require(decodeSessionRecord(encodeSessionRecord(empty, content), empty.profile, content).sameWorld(empty),
            "A Player-only known cohort was lost");
    auto full = base; full.generation = 1; Test::addCompanyWorld(full); full.population.emplace();
    full.actorWorld.emplace();
    while (full.companyWorld->companies.size() < 256) {
        const auto suffix = std::to_string(full.companyWorld->companies.size());
        full.companyWorld->companies.push_back({"Actor company " + suffix, "mailbox" + suffix, "", 0, 0, 0, 0, false});
    }
    for (const auto &company : full.companyWorld->companies) {
        full.actorWorld->mailboxes.push_back({company.name, {}, {}});
        full.actorWorld->order.push_back(MailboxActor{company.name});
    }
    for (PersonId id = 1; id <= 256; ++id) {
        full.population->people.push_back({id, "Person " + std::to_string(id), Test::companyPublic,
            Test::companyInternal, Test::companyPublic, 30, 0, 0, false, {}});
        full.actorWorld->order.push_back(PersonActor{id});
        if (id == 128) full.actorWorld->order.push_back(PlayerActor{});
    }
    full.population->nextPersonId = 257;
    const auto fullBytes = encodeSessionRecord(full, content);
    require(decodeSessionRecord(fullBytes, full.profile, content).sameWorld(full),
            "The complete 513-actor storage bound dropped an actor");
    auto oversized = Json::parse(fullBytes.begin() + 8, fullBytes.end() - 4);
    oversized["state"]["actor_world"]["order"].push_back({{"kind", "player"}}); reject(oversized);
    std::cout << "Canonical actor cohort, unknown mailbox facts, exact references and body-31 conversion passed\n";
}
void npcRecords(SessionState state, const ContentSet &content) {
    Test::addFinancialWorld(state);
    state.generation = 1;
    const auto unknown = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(unknown, state.profile, content).npcWorld,
            "Unknown NPC status was initialized during decoding");
    const auto unknownBody = Json::parse(unknown.begin() + 8, unknown.end() - 4);
    require(!unknownBody["state"].contains("npc_world"), "Unknown NPC domain was serialized as prepared");
    auto old = unknownBody; old["version"] = 27; legacyRatings(old);
    require(decodeSessionRecord(wireFrame(old), state.profile, content).sameWorld(state),
            "Body-27 decode invented NPC facts");
    auto explicitNull = unknownBody; explicitNull["state"]["npc_world"] = nullptr;
    require(!decodeSessionRecord(wireFrame(explicitNull), state.profile, content).npcWorld,
            "Explicit unknown NPC domain became captured state");
    auto empty = state;
    empty.population->people.clear();
    empty.financial.reset();
    empty.npcWorld = SessionNpcWorld{0, {}};
    require(decodeSessionRecord(encodeSessionRecord(empty, content), empty.profile, content).npcWorld == empty.npcWorld,
            "Known empty NPC cohort was regenerated");

    Test::addNpcWorld(state);
    useLegacyScheduleRows(state, true);
    const auto bytes = encodeSessionRecord(state, content);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(restored.sameWorld(state) && restored.npcWorld == state.npcWorld &&
                restored.worldSchedule == state.worldSchedule && encodeSessionRecord(restored, content) == bytes,
            "NPC status, queue order, grants, event names or RNG changed on reload");
    auto changed = restored;
    changed.npcWorld->people[0].status = -1;
    require(!changed.sameWorld(state), "NPC status escaped stale-state comparison");
    changed = restored; changed.npcWorld->playerStatus = 1;
    require(!changed.sameWorld(state), "Player status escaped stale-state comparison");
    changed = restored; std::ranges::reverse(changed.npcWorld->people[0].missions);
    require(!changed.sameWorld(state), "NPC queue head escaped stale-state comparison");
    changed = restored; changed.npcWorld->people[0].codes[0].value = "CODE:'replacement'";
    require(!changed.sameWorld(state), "NPC code grant escaped stale-state comparison");
    changed = restored; changed.npcWorld->people[0].missions.clear();
    changed.validate(content);
    require(changed.worldSchedule == state.worldSchedule,
            "An attempt required its originally assigned mission instead of a person");
    changed = restored; changed.worldSchedule->events[0].date++;
    changed.validate(content);
    require(decodeSessionRecord(encodeSessionRecord(changed, content), state.profile, content).sameWorld(changed),
            "Fast-clock head movement lost NPC event identity or tie order");

    auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    Test::convertToLegacyNpcAttemptRows(body);
    const auto reject = [&](const Json &forged) {
        rejects([&] { decodeSessionRecord(wireFrame(forged), state.profile, content); }, SessionRecordCode::InvalidFields);
    };
    for (const auto &[path, value] : std::vector<std::pair<const char *, Json>>{
        {"/state/npc_world", false}, {"/state/npc_world/player_status", 2147483648LL},
        {"/state/npc_world/player_status", 0.0}, {"/state/npc_world/people", Json::object()},
        {"/state/npc_world/people/0/status", -2147483649LL}, {"/state/npc_world/people/0/status", nullptr},
        {"/state/npc_world/people/0/person", 0}, {"/state/npc_world/people/0/person", 8},
        {"/state/npc_world/people/1/person", 7}, {"/state/npc_world/people/0/links/0", "missing"},
        {"/state/npc_world/people/0/links", Json::array({"127.0.0.1", "127.0.0.1"})},
        {"/state/npc_world/people/0/codes/0/address", "missing"},
        {"/state/npc_world/people/0/codes/0/value", "opaque"},
        {"/state/npc_world/people/0/codes/0/value", "CODE:'bad\ncode'"},
        {"/state/npc_world/people/0/codes/0/value", std::string(128, 'x')},
        {"/state/npc_world/people/0/missions/0/id", state.missions.front().id},
        {"/state/npc_world/people/0/missions/1/id", state.npcWorld->people[0].missions[0].id},
        {"/state/npc_world/people/0/missions/1/trace_hacker", "unknown"},
        {"/state/npc_world/people/0/missions/1/details/behavior", "org.missing:authority"},
        {"/state/npc_world/people/0/missions/1/extra", nullptr},
        {"/state/mission_board", nullptr}, {"/state/mission_board/next_mission_id", 1},
        {"/state/population", nullptr}, {"/state/world_schedule/events/0/agent", "unexpected"},
        {"/state/world_schedule/events/1/agent", "missing"},
        {"/state/world_schedule/events/1/agent", "PLAYER"},
        {"/state/world_schedule/events/1/agent", ""}, {"/state/world_schedule/events/1/agent", nullptr},
        {"/state/world_schedule/events/1/agent", std::string("bad\0name", 8)},
        {"/state/world_schedule/events/1/agent", std::string(128, 'x')},
        {"/state/world_schedule/events/1/mission", 2}}) {
        auto forged = body; forged[Json::json_pointer(path)] = value; reject(forged);
    }
    for (const auto field : {"person", "status", "links", "codes", "missions"}) {
        auto forged = body; forged["state"]["npc_world"]["people"][0].erase(field); reject(forged);
    }
    auto forged = body; forged["state"]["npc_world"]["people"].erase(1); reject(forged);
    forged = body; forged["state"]["world_schedule"]["events"][1].erase("agent"); reject(forged);
    forged = body; forged["state"].erase("npc_world"); reject(forged);
    forged = body; forged["state"]["npc_world"]["people"][0]["codes"].push_back(
        Json{{"address", state.npcWorld->people[0].codes[0].address}, {"value", "NAME:'npc', CODE:'different'"}}); reject(forged);
    forged = body; forged["state"]["npc_world"]["people"][0]["missions"] =
        std::vector<Json>(257, body["state"]["npc_world"]["people"][0]["missions"][0]); reject(forged);
    forged = body; forged["state"]["draft"]["claims"] = Json::array({
        {{"mission", state.npcWorld->people[0].missions[0].id}, {"description", "stale NPC claim"}}}); reject(forged);
    forged = body; forged["state"]["mission_board"]["offers"].push_back({
        {"mission", body["state"]["npc_world"]["people"][0]["missions"][0]}, {"date", state.date},
        {"public_details", body["state"]["npc_world"]["people"][0]["missions"][0]["details"]},
        {"minimum_rating", 0}, {"accept_rating", -1}}); reject(forged);
    auto legacy = body;
    Test::convertToLegacyRecurringRows(legacy, {"loan-interest", "npc-dispatch"});
    auto body28 = legacy;
    body28["version"] = 28;
    legacyRatings(body28);
    const auto migrated = decodeSessionRecord(wireFrame(body28), state.profile, content);
    require(migrated.sameWorld(state) && encodeSessionRecord(migrated, content) == bytes,
            "Body-28 NPC events did not preserve the queue and RNG in the canonical record");

    // Older bodies reject both the domain and each event tag independently.
    forged = body28; forged["version"] = 27; reject(forged);
    forged["state"].erase("npc_world"); reject(forged);
    forged["state"]["world_schedule"]["events"].erase(0); reject(forged);
    auto legacy55=legacy;legacy55["version"]=55;
    require(decodeSessionRecord(wireFrame(legacy55),state.profile,content).sameWorld(state),
            "Body-55 history changed without type-8 missions");
    for(unsigned owner=0;owner<3;++owner) {
        auto stopped=state;auto mission=stopped.npcWorld->people[0].missions.front();
        mission.id=stopped.missionBoard->nextMissionId++;mission.type=8;mission.data=Test::companyPublic;
        mission.target=Test::companyInternal;mission.displayFile="Shutdown display";
        mission.traceHacker.reset();mission.allFileTheft.reset();mission.allDeletionCategory.reset();
        if(owner==0)stopped.npcWorld->people[0].missions.push_back(mission);
        else if(owner==1)stopped.missions.push_back(mission);
        else stopped.missionBoard->offers.push_back({mission,stopped.date,mission.details,0,-1});
        std::ranges::find(stopped.companyWorld->computers,Test::companyPublic,&SessionComputer::address)->running=false;
        const auto bytes=encodeSessionRecord(stopped,content);const auto restored=decodeSessionRecord(bytes,stopped.profile,content);
        require(restored.sameWorld(stopped)&&encodeSessionRecord(restored,content)==bytes,
                "Body-56 shutdown kind, raw target or offline fact changed during decoding");
        auto wire=Json::parse(bytes.begin()+8,bytes.end()-4);
        Test::convertToLegacyRecurringRows(wire, {"loan-interest", "npc-dispatch"});
        Test::convertToLegacyNpcAttemptRows(wire);
        wire["version"]=55;reject(wire);
        wire["version"]=56;
        require(decodeSessionRecord(wireFrame(wire),stopped.profile,content).sameWorld(stopped),
                "Body-56 shutdown history changed during conversion");
        auto &value=owner==0?wire["state"]["npc_world"]["people"][0]["missions"].back():
            owner==1?wire["state"]["missions"].back():wire["state"]["mission_board"]["offers"].back()["mission"];
        for(const auto &invalid:std::vector<std::string>{"","missing",std::string(24,'x'),std::string("bad\0target",10)}) {
            value["data"]=invalid;reject(wire);
        }
    }
    auto removal = state;
    auto mission = removal.missions.front();
    mission.id = removal.missionBoard->nextMissionId++;
    mission.type = 10;
    mission.data = "Former Target é";
    mission.target.clear();
    mission.displayFile.clear();
    mission.links.clear();
    mission.codes.clear();
    mission.traceHacker.reset();
    removal.missions.push_back(mission);
    mission.id = removal.missionBoard->nextMissionId++;
    removal.missionBoard->offers.push_back({mission, removal.date, mission.details, 0, -1});
    mission.id = removal.missionBoard->nextMissionId++;
    removal.npcWorld->people[0].missions.push_back(mission);
    const auto removalBytes = encodeSessionRecord(removal, content);
    require(decodeSessionRecord(removalBytes, removal.profile, content).sameWorld(removal),
            "Type-10 objective did not round-trip across all three mission owners");
    const auto wire = Json::parse(removalBytes.begin() + 8, removalBytes.end() - 4);
    auto invalid = wire;
    invalid["version"] = 60;
    reject(invalid);
    for (const auto &[key, value] : std::vector<std::pair<std::string, Json>>{
            {"data", ""}, {"data", "PLAYER"}, {"data", std::string(64, 'x')},
            {"target", Test::companyInternal}, {"links", Json::array({Test::companyPublic})}}) {
        invalid = wire;
        invalid["state"]["missions"].back()[key] = value;
        reject(invalid);
    }
    std::cout << "NPC unknown/empty/status/queues/grants/event identities and malformed storage passed\n";
}
void bankRobberyRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    state.loanInterestNext = state.date + 100;
    state.worldSchedule = WorldSchedule{};
    state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
    const auto before = state;
    BankRobberyEventData payload{{{"Captured retired bank", "0012"}, {"", "+012"}, INT32_MIN}, UINT32_MAX};
    queueBankRobberyAttempt(*state.worldSchedule, state.date + 5, payload);
    const std::string escapedKey(127, char(1));
    const BankRobberyEventData second{{{escapedKey, escapedKey}, {escapedKey, escapedKey}, INT32_MAX}, 1};
    queueBankRobberyAttempt(*state.worldSchedule, state.date + 5, second);
    const auto bytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bytes.begin()+8, bytes.end()-4);
    const auto restored = decodeSessionRecord(bytes, state.profile, content);
    require(body["version"] == 148 && restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes,
        "Robbery payload, raw keys, independent dates or equal-date order changed on reload");
    require(bankRobberyEventData(restored.worldSchedule->events[0]) == payload &&
                bankRobberyEventData(restored.worldSchedule->events[1]) == second &&
                restored.worldSchedule->events[0].sequence == 2 && restored.worldSchedule->events[1].sequence == 3,
            "Robbery events were merged, normalized or reordered");
    auto changed = restored;
    auto &packed = changed.worldSchedule->events[0].pack.value().payload;
    auto changedAttempt = Json::parse(packed);
    changedAttempt["attempt_date"] = 1;
    packed = changedAttempt.dump();
    require(!changed.sameWorld(state) && encodeSessionRecord(changed, content) != bytes,
        "Robbery attempt-date changes escaped complete-world authority");
    auto invalid = body;
    changedAttempt["attempt_date"] = 0;
    invalid["state"]["world_schedule"]["events"][0]["pack"]["payload"] = changedAttempt.dump();
    bool rejected = false;
    try {
        (void)decodeSessionRecord(wireFrame(invalid), state.profile, content);
    } catch (const SessionRecordError &error) {
        rejected = error.code() == SessionRecordCode::InvalidFields;
    }
    require(rejected, "A saved pack event accepted a missing attempt date");
    changed = restored; changed.worldSchedule = before.worldSchedule;
    require(changed.sameWorld(before), "Robbery storage changed unrelated world facts");
    auto queue = *state.worldSchedule; const auto saved = queue;
    payload.attemptDate = 0;
    bool failed = false; try { queueBankRobberyAttempt(queue, state.date, payload); } catch (...) { failed = true; }
    require(failed && queue == saved, "Invalid robbery insertion changed the queue or sequence");
    payload.attemptDate = 1; payload.transfer.source.account = std::string(1, char(0xff));
    failed = false; try { queueBankRobberyAttempt(queue, state.date, payload); } catch (...) { failed = true; }
    require(failed && queue == saved, "Malformed robbery key entered the queue");
    std::cout << "Saved robbery raw keys, signed amount, independent dates, ordering and world authority passed\n";
}
void accountLogRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    for (const bool number : {false,true}) {
        auto signedAccount=state;
        if (number) signedAccount.account.number=INT32_MIN;
        else signedAccount.account.loan=INT32_MIN;
        const auto bytes=encodeSessionRecord(signedAccount,content);
        require(decodeSessionRecord(bytes,state.profile,content).sameWorld(signedAccount),
                "Signed current-account field changed during persistence");
        auto old=Json::parse(bytes.begin()+8,bytes.end()-4); old["version"]=57u;
        rejects([&]{decodeSessionRecord(wireFrame(old),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    const auto before = state;
    SessionAccountLog catalog{state.date, "unknown", "Agent", 1, 0, state.missions.front().description};
    state.account.logs.append(catalog);
    const auto legacyBytes = encodeSessionRecord(state, content);
    auto legacy = Json::parse(legacyBytes.begin()+8, legacyBytes.end()-4);
    require(legacy["state"]["account"]["logs"][0].contains("description"), "Catalog shorthand changed");
    legacy["version"] = 49u;
    require(decodeSessionRecord(wireFrame(legacy),state.profile,content).sameWorld(state),
        "Legacy catalog entries did not acquire independent identical copies");
    AccessLog raw{UINT32_MAX,"23-byte-source-address!","Captured raw owner é",7,INT32_MIN,
        {std::string(""),std::nullopt,std::string(32768,'x')}};
    state.account.logs.appendRaw(raw);
    auto values = state.account.logs.entries();
    std::get<AccessLog>(*values[1].visible).data[0]="visible edit";
    values.push_back({{},SessionAccountLogValue(raw)}); values.push_back({{}, {}});
    state.account.logs=SessionAccountLogBank::restore(std::move(values));
    const auto bytes=encodeSessionRecord(state,content);
    const auto body=Json::parse(bytes.begin()+8,bytes.end()-4);
    const auto restored=decodeSessionRecord(bytes,state.profile,content);
    require(body["version"]==62&&restored.sameWorld(state)&&encodeSessionRecord(restored,content)==bytes,
        "Mixed current-account log bank did not round trip exactly");
    const auto evidence=restored.account.logs.originalEvidence();
    require(evidence.entries().size()==4&&!evidence.entries()[0].visible&&
        evidence.entries()[0].original->type==1&&!evidence.entries()[0].original->data[0]&&
        evidence.entries()[1].original==std::optional(raw)&&evidence.entries()[2].original==std::optional(raw)&&
        !evidence.entries()[3].original,"Evidence projection formatted catalog text, read visible data or lost slots");
    auto changed=restored;values=changed.account.logs.entries();
    std::get<AccessLog>(*values[2].original).data[1]="original edit";
    changed.account.logs=SessionAccountLogBank::restore(std::move(values));
    require(!changed.sameWorld(state)&&encodeSessionRecord(changed,content)!=bytes,
        "Original-only changes escaped complete-world authority");
    auto appended=restored.account.logs;appended.appendRaw(raw);
    require(appended.size()==5&&!appended.entries()[3].visible&&appended.entries()[4].visible==appended.entries()[4].original,
        "Append reused a hole or aliased the independent original");
    auto unrelated=state;unrelated.account.logs=before.account.logs;
    require(unrelated.sameWorld(before),"Log storage changed other account/world facts");
    for (unsigned version=4;version<=49;++version) {
        auto invalid=legacy;invalid["version"]=version;
        // Latest legacy body isolates the new shape; older bodies also reject it.
        invalid["state"]["account"]["logs"]=body["state"]["account"]["logs"];
        rejects([&]{decodeSessionRecord(wireFrame(invalid),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    for (int defect=0;defect<7;++defect) {
        auto invalid=body;auto &logs=invalid["state"]["account"]["logs"];
        if(defect==0)logs[1]["original"]=nullptr;
        if(defect==1)logs[2]["original"]["date"]=0;
        if(defect==2)logs[2]["original"]["data"].push_back(nullptr);
        if(defect==3)logs[1]["visible"]["data"][0]=std::string(32769,'x');
        if(defect==4)logs[1]["visible"]["description"]=logs[0]["description"];
        if(defect==5)logs[1]["extra"]=true;
        if(defect==6)logs[0]["owner"]="";
        rejects([&]{decodeSessionRecord(wireFrame(invalid),state.profile,content);},SessionRecordCode::InvalidFields);
    }
    auto full=legacy;full["version"]=50u;
    for(int count=1;count<256;++count)full["state"]["account"]["logs"].push_back(full["state"]["account"]["logs"][0]);
    auto bounded=decodeSessionRecord(wireFrame(full),state.profile,content);
    bounded.account.logs.appendRaw(raw);
    require(bounded.account.logs.size()==257,"Loaded legacy current history retained its old runtime limit");
    full["state"]["account"]["logs"].push_back(full["state"]["account"]["logs"][0]);
    rejects([&]{decodeSessionRecord(wireFrame(full),state.profile,content);},SessionRecordCode::InvalidFields);
    full["version"]=57u;
    while(full["state"]["account"]["logs"].size()<SessionAccountLogBank::maxSlots)
        full["state"]["account"]["logs"].push_back(full["state"]["account"]["logs"][0]);
    auto maximum=decodeSessionRecord(wireFrame(full),state.profile,content);
    bool failed=false;try{maximum.account.logs.appendRaw(raw);}catch(...){failed=true;}
    require(failed&&maximum.account.logs.size()==SessionAccountLogBank::maxSlots,"Full current bank changed on failed append");
    full["state"]["account"]["logs"].push_back(full["state"]["account"]["logs"][0]);
    rejects([&]{decodeSessionRecord(wireFrame(full),state.profile,content);},SessionRecordCode::InvalidFields);
}

void gatewaySnapshotRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    auto &gateway = state.gateway;
    GatewayDefinition definition;
    definition.name = gateway.definition;
    definition.description = "Legacy description \xe9";
    definition.artworkStem = "owned_gateway";
    definition.cost = 15000;
    definition.bandwidth = 12;
    definition.width = 200;
    definition.height = 140;
    definition.cpus.resize(gateway.cpus.size());
    definition.memory.resize((gateway.memory + 7) / 8);
    definition.security.resize(gateway.security.size());
    gateway.definitionValue = 15500;
    gateway.snapshot = definition;
    const auto bytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(body["version"] == 146 && decodeSessionRecord(bytes, state.profile, content).gateway == gateway,
            "Purchased gateway definition did not round trip");

    auto invalid = body;
    invalid["version"] = 145;
    rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    for (const auto &[key, value] : std::array<std::pair<const char *, Json>, 4>{{
             {"artwork_stem", "../outside"}, {"bandwidth", 0}, {"cost", -1}, {"cpus", Json::array()}}}) {
        invalid = body;
        invalid["state"]["gateway"]["definition_snapshot"][key] = value;
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    auto combined = state;
    combined.randomSeed = SessionRandom::fromLinuxSeed(7).state();
    combined.campaignState.set("org.example.text", "clue", std::string("128.185.0.4"));
    const auto verifyVersion = [&](unsigned version) {
        const auto encoded = encodeSessionRecord(combined, content);
        const auto wire = Json::parse(encoded.begin() + 8, encoded.end() - 4);
        const auto restored = decodeSessionRecord(encoded, combined.profile, content);
        require(wire["version"] == version, "Combined features selected the wrong record version");
        require(restored.sameWorld(combined) && encodeSessionRecord(restored, content) == encoded,
                "Combined features changed during record round trip");
    };
    verifyVersion(146);
    combined.gateway.snapshot.reset();
    verifyVersion(144);
    combined.campaignState = state.campaignState;
    verifyVersion(140);

    auto order = GatewayExchange{definition.name, std::uint32_t(definition.cpus.size()),
        std::uint32_t(definition.memory.size() * 8), std::uint32_t(definition.security.size()), definition.cost};
    auto rawName = order;
    rawName.definition = "Legacy model \xe9";
    auto withSnapshot = order;
    withSnapshot.snapshot = definition;
    for (const auto &[saved, version] : {std::pair{order, 119u}, std::pair{rawName, 145u},
                                        std::pair{withSnapshot, 146u}}) {
        using namespace SessionRecordCodec;
        const auto payload = exchangeJson(saved);
        const Json row{{"kind", "gateway-exchange"}, {"date", 100u}, {"sequence", 2u}, {"exchange", payload}};
        const Json legacy{{"next_sequence", 3u}, {"events", Json::array({row})}};
        const auto migrated = scheduleValue(legacy, version);
        const auto &entry = migrated.events.front();
        require(entry.date == 100 && entry.sequence == 2 && migrated.nextSequence == 3 &&
                    isStatelessPackEvent(entry, "hacker-elite", "gateway-exchange") &&
                    gatewayExchangeOrder(entry) == saved && scheduleRecordVersion(migrated) == 148,
                "Legacy gateway conversion changed the order, date, sequence or snapshot");
        rejects([&] { scheduleValue(legacy, version - 1); }, SessionRecordCode::InvalidFields);
        auto malformed = legacy;
        malformed["events"][0]["pack"] = Json::object();
        rejects([&] { scheduleValue(malformed, version); }, SessionRecordCode::InvalidFields);
    }
}

void campaignStateRecords(SessionState state, const ContentSet &content) {
    state.generation = 1;
    state.setCampaignProgramVersion("revelation", 0.2f);
    const auto original = encodeSessionRecord(state, content);
    auto legacy = Json::parse(original.begin() + 8, original.end() - 4);
    legacy["version"] = 121;
    legacy["state"]["plot_site_visited"] = true;
    auto migrated = decodeSessionRecord(wireFrame(legacy), state.profile, content);
    require(migrated.campaignState.get(baseCampaignOwner, campaignSiteVisitedKey) == 1,
            "The legacy ARC site visit did not migrate to the base campaign namespace");

    migrated.campaignState.set("org.example.story", "clue", INT64_MIN);
    migrated.campaignState.set("org.example.other", "clue", INT64_MAX);
    const auto bytes = encodeSessionRecord(migrated, content);
    const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    require(body["version"] == 125 && !body["state"].contains("plot_site_visited") &&
                decodeSessionRecord(bytes, state.profile, content).sameWorld(migrated),
            "Campaign state did not round trip with the legacy flag retired");

    for (bool armed : {false, true}) {
        auto prior = Json::parse(original.begin() + 8, original.end() - 4);
        prior["version"] = 113;
        prior["state"]["plot_recovery_gate"] = armed;
        const auto imported = decodeSessionRecord(wireFrame(prior), state.profile, content);
        const auto written = encodeSessionRecord(imported, content);
        const auto normalized = Json::parse(written.begin() + 8, written.end() - 4);
        require(imported.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == std::int64_t(armed) &&
                    !normalized["state"].contains("plot_recovery_gate") &&
                    decodeSessionRecord(written, state.profile, content).sameWorld(imported),
                "The legacy recovery gate did not migrate to pack state");
    }

    auto duplicateGate = body;
    duplicateGate["state"]["plot_recovery_gate"] = true;
    duplicateGate["state"]["campaign_state"]["hacker-elite"][campaignRecoveryGateKey] = 0;
    rejects([&] { decodeSessionRecord(wireFrame(duplicateGate), state.profile, content); },
            SessionRecordCode::InvalidFields);

    auto retired = body;
    auto &namespaces = retired["state"]["campaign_state"];
    namespaces["org.hackerelite.base"] = namespaces.at("hacker-elite");
    rejects([&] { decodeSessionRecord(wireFrame(retired), state.profile, content); }, SessionRecordCode::InvalidFields);
    namespaces.erase("hacker-elite");
    require(decodeSessionRecord(wireFrame(retired), state.profile, content).sameWorld(migrated),
            "Legacy campaign namespace lost state or changed another owner");

    auto mixed = migrated;
    mixed.campaignState.set("org.example.text", "clue", std::string("128.185.0.4"));
    mixed.campaignState.set("org.example.text", "empty", std::string{});
    const auto mixedBytes = encodeSessionRecord(mixed, content);
    auto mixedBody = Json::parse(mixedBytes.begin() + 8, mixedBytes.end() - 4);
    const auto decoded = decodeSessionRecord(mixedBytes, state.profile, content);
    require(mixedBody["version"] == 144 && decoded.sameWorld(mixed) &&
                decoded.campaignState.getText("org.example.text", "clue") == "128.185.0.4" &&
                decoded.campaignState.getText("org.example.text", "empty") == "" &&
                !decoded.campaignState.getText("org.example.other", "empty") &&
                decoded.campaignState.get("org.example.other", "clue") == INT64_MAX,
            "Campaign text changed an integer, namespace, or absent value on roundtrip");
    try {
        mixed.campaignState.set("org.example.text", "clue", 7);
        require(false, "A stored string accepted an integer update");
    } catch (const std::invalid_argument &) {}
    mixedBody["version"] = 143;
    rejects([&] { decodeSessionRecord(wireFrame(mixedBody), state.profile, content); }, SessionRecordCode::InvalidFields);
    mixedBody["version"] = 144;
    mixedBody["state"]["campaign_state"]["org.example.text"]["clue"] =
        std::string(CampaignState::maxTextBytes + 1, 'x');
    rejects([&] { decodeSessionRecord(wireFrame(mixedBody), state.profile, content); }, SessionRecordCode::InvalidFields);

    auto full = body;
    full["version"] = 124;
    full["state"]["plot_faction"] = -1;
    auto &owners = full["state"]["campaign_state"];
    owners = Json::object();
    for (unsigned index = 0; index < 32; ++index)
        owners["org.example.story" + std::to_string(index)] = Json{{"clue", index}};
    auto reorganized = decodeSessionRecord(wireFrame(full), state.profile, content);
    require(reorganized.campaignState.owners().size() == 33 &&
                reorganized.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                decodeSessionRecord(encodeSessionRecord(reorganized, content), state.profile, content).sameWorld(reorganized),
            "Migrating a full campaign state lost an old namespace or faction");
    require(reorganized.campaignState.get("org.example.story31", "clue") == 31,
            "Faction migration replaced captured state from another pack");

    owners = Json::object();
    auto &baseValues = owners["hacker-elite"];
    for (unsigned index = 0; index < 64; ++index)
        baseValues["clue-" + std::to_string(index)] = index;
    reorganized = decodeSessionRecord(wireFrame(full), state.profile, content);
    require(reorganized.campaignState.owners().at("hacker-elite").size() == 65 &&
                reorganized.campaignState.get(baseCampaignOwner, campaignFactionKey) == -1 &&
                decodeSessionRecord(encodeSessionRecord(reorganized, content), state.profile, content).sameWorld(reorganized),
            "Migrating a full base namespace lost captured values");
    full["version"] = 125;
    rejects([&] { decodeSessionRecord(wireFrame(full), state.profile, content); }, SessionRecordCode::InvalidFields);

    auto fullGate = body;
    fullGate["state"]["plot_recovery_gate"] = true;
    auto &fullGateOwners = fullGate["state"]["campaign_state"];
    fullGateOwners = Json::object();
    for (unsigned index = 0; index < 33; ++index)
        fullGateOwners["org.example.story" + std::to_string(index)] = Json{{"clue", index}};
    auto imported = decodeSessionRecord(wireFrame(fullGate), state.profile, content);
    require(imported.campaignState.owners().size() == 34 &&
                imported.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                decodeSessionRecord(encodeSessionRecord(imported, content), state.profile, content).sameWorld(imported),
            "Recovery gate migration could not add a base namespace to a full save");

    fullGateOwners = Json::object();
    for (unsigned index = 0; index < 65; ++index)
        fullGateOwners["hacker-elite"]["clue-" + std::to_string(index)] = index;
    imported = decodeSessionRecord(wireFrame(fullGate), state.profile, content);
    require(imported.campaignState.owners().at("hacker-elite").size() == 66 &&
                imported.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 &&
                decodeSessionRecord(encodeSessionRecord(imported, content), state.profile, content).sameWorld(imported),
            "Recovery gate migration could not add a field to a full base namespace");

    auto malformed = body;
    malformed["state"]["campaign_state"]["org.example.story"]["clue"] = UINT64_MAX;
    rejects([&] { decodeSessionRecord(wireFrame(malformed), state.profile, content); }, SessionRecordCode::InvalidFields);
    malformed = body;
    malformed["state"]["campaign_state"]["org..bad"]["clue"] = 1;
    rejects([&] { decodeSessionRecord(wireFrame(malformed), state.profile, content); }, SessionRecordCode::InvalidFields);
}
void revelationRecords(SessionState state, const ContentSet &content) {
    Test::addCompanyWorld(state);
    Test::useCompanyMission(state);
    state.generation = 1;
    const auto original = state;
    for (const auto value : {std::optional<float>{}, std::optional(0.0f), std::optional(-0.0f),
                             std::optional(1.25f), std::optional(std::numeric_limits<float>::denorm_min()),
                             std::optional(1000.0f)}) {
        state = original;
        state.companyWorld->computers[0].revelationVersion = value;
        const auto bytes = encodeSessionRecord(state, content);
        const auto body = Json::parse(bytes.begin() + 8, bytes.end() - 4);
        require(body["version"] == 62 &&
                    body["state"]["company_world"]["computers"][0].contains("revelation_version") == value.has_value() &&
                    !body["state"]["company_world"]["computers"][1].contains("revelation_version"),
                "Revelation wire state lost known versus unknown history");
        const auto restored = decodeSessionRecord(bytes, state.profile, content);
        require(restored.sameWorld(state) && encodeSessionRecord(restored, content) == bytes,
                "Revelation observation changed during round trip");
        if (value)
            require(std::bit_cast<std::uint32_t>(*restored.companyWorld->computers[0].revelationVersion) ==
                        std::bit_cast<std::uint32_t>(*value), "Revelation binary32 bits changed");
        auto legacy = body;
        legacy["version"] = 59;
        if (value)
            rejects([&] { decodeSessionRecord(wireFrame(legacy), state.profile, content); }, SessionRecordCode::InvalidFields);
        legacy["state"]["company_world"]["computers"][0].erase("revelation_version");
        const auto unknown = decodeSessionRecord(wireFrame(legacy), state.profile, content);
        require(!unknown.companyWorld->computers[0].revelationVersion &&
                    !unknown.companyWorld->computers[1].revelationVersion,
                "Legacy decoding invented a clean computer");
        const auto converted = encodeSessionRecord(unknown, content);
        require(!Json::parse(converted.begin() + 8, converted.end() - 4)
                    ["state"]["company_world"]["computers"][0].contains("revelation_version"),
                "Legacy conversion invented Revelation history");
    }
    state = original;
    auto bodyBytes = encodeSessionRecord(state, content);
    const auto body = Json::parse(bodyBytes.begin() + 8, bodyBytes.end() - 4);
    for (const auto &value : {Json(nullptr), Json(true), Json("0"), Json::array(), Json::object(),
                              Json(-1), Json(1001), Json(1.1), Json(1e300)}) {
        auto bad = body;
        bad["state"]["company_world"]["computers"][0]["revelation_version"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    for (float value : {-1.0f, std::nextafter(1000.0f, 1001.0f),
                        std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        auto bad = state;
        bad.companyWorld->computers[0].revelationVersion = value;
        rejects([&] { encodeSessionRecord(bad, content); }, SessionRecordCode::InvalidFields);
    }
    state.setCampaignProgramVersion("revelation", 0.2f);
    state.companyWorld->computers[0].revelationVersion = 1.25f;
    const auto host = state.companyWorld->computers[0].address;
    state.plotInfections = std::vector{host};
    const auto tracked = encodeSessionRecord(state, content);
    const auto trackedBody = Json::parse(tracked.begin() + 8, tracked.end() - 4);
    require(trackedBody["version"] == 100 && decodeSessionRecord(tracked, state.profile, content).sameWorld(state),
            "Plot infection membership did not round trip");
    for (const auto &list : {Json::array({host, host}), Json::array({"255.255.255.255"}), Json(nullptr)}) {
        auto invalid = trackedBody;
        invalid["state"]["plot_infections"] = list;
        rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    auto invalid = trackedBody;
    invalid["version"] = 99;
    rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    invalid = trackedBody;
    invalid["state"]["company_world"]["computers"][0]["revelation_version"] = 0.0;
    rejects([&] { decodeSessionRecord(wireFrame(invalid), state.profile, content); }, SessionRecordCode::InvalidFields);
    state.plotInfections->clear();
    require(decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content).sameWorld(state),
            "Known empty plot infection membership became unknown");

    state.companyWorld->computers[0].revelationDate = state.date - 180;
    const auto dated = encodeSessionRecord(state, content);
    const auto datedBody = Json::parse(dated.begin() + 8, dated.end() - 4);
    require(datedBody["version"] == 101 && decodeSessionRecord(dated, state.profile, content).sameWorld(state),
            "Infection date did not survive save and reopen");
    auto bad = datedBody;
    bad["version"] = 100;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    for (const auto value : {0u, state.date + 1}) {
        bad = datedBody;
        bad["state"]["company_world"]["computers"][0]["revelation_date"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    bad = datedBody;
    bad["state"]["company_world"]["computers"][0]["revelation_version"] = 0.0;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);

    auto disinfected = state;
    disinfected.companyWorld->computers[0].revelationVersion = 0.0f;
    const auto historical = encodeSessionRecord(disinfected, content);
    const auto historicalBody = Json::parse(historical.begin() + 8, historical.end() - 4);
    require(historicalBody["version"] == 130 &&
                decodeSessionRecord(historical, state.profile, content).sameWorld(disinfected),
            "A cleared infection lost its saved date");
    bad = historicalBody;
    bad["version"] = 129;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    bad = historicalBody;
    bad["state"]["company_world"]["computers"][0].erase("revelation_version");
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);

    for (const auto attempts : {0u, std::numeric_limits<std::uint32_t>::max()}) {
        state.plotInfectionAttempts = attempts;
        const auto counted = encodeSessionRecord(state, content);
        const auto countedBody = Json::parse(counted.begin() + 8, counted.end() - 4);
        require(countedBody["version"] == 102 && countedBody["state"]["plot_infection_attempts"] == attempts &&
                    decodeSessionRecord(counted, state.profile, content).sameWorld(state),
                "Plot infection attempt count did not round trip");
    }
    require(!decodeSessionRecord(dated, state.profile, content).plotInfectionAttempts,
            "Older infection records acquired an attempt count");
    bad = datedBody;
    bad["state"]["plot_infection_attempts"] = 0;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    bad["version"] = 102;
    for (const auto &value : {Json(nullptr), Json(-1), Json(std::uint64_t{1} << 32)}) {
        bad["state"]["plot_infection_attempts"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }

    const auto beforeTracer = encodeSessionRecord(state, content);
    require(!decodeSessionRecord(beforeTracer, state.profile, content).plotTracerAddress,
            "An older world acquired a tracer address");
    state.plotTracerAddress = host;
    const auto traced = encodeSessionRecord(state, content);
    const auto tracedBody = Json::parse(traced.begin() + 8, traced.end() - 4);
    require(tracedBody["version"] == 103 && tracedBody["state"]["plot_tracer_address"] == host &&
                decodeSessionRecord(traced, state.profile, content).sameWorld(state),
            "The saved tracer address did not round trip");
    bad = tracedBody;
    bad["version"] = 102;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    for (const auto &value : {Json(nullptr), Json(""), Json("255.255.255.254"), Json(std::string(24, '1'))}) {
        bad = tracedBody;
        bad["state"]["plot_tracer_address"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }

    auto &mission = state.missions.front();
    if (!state.missionBoard) {
        state.missionBoard.emplace();
        state.missionBoard->nextMissionId = mission.id + 1;
    }
    mission.type = 0;
    mission.specialMission = 0;
    mission.target.clear();
    mission.data.clear();
    mission.displayFile.clear();
    const auto special = encodeSessionRecord(state, content);
    const auto specialBody = Json::parse(special.begin() + 8, special.end() - 4);
    require(specialBody["version"] == 104 && specialBody["state"]["missions"][0]["special_mission"] == 0 &&
                decodeSessionRecord(special, state.profile, content).sameWorld(state),
            "Special objective zero did not survive save and reopen");
    bad = specialBody;
    bad["version"] = 103;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    bad = specialBody;
    bad["state"]["missions"][0].erase("special_mission");
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    for (const auto &value : {Json(nullptr), Json(-1), Json(32)}) {
        bad = specialBody;
        bad["state"]["missions"][0]["special_mission"] = value;
        rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    }
    bad = specialBody;
    bad["state"]["missions"][0]["type"] = 1;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    bad = specialBody;
    auto duplicate = bad["state"]["missions"][0];
    duplicate["id"] = state.missionBoard->nextMissionId;
    bad["state"]["mission_board"]["next_mission_id"] = state.missionBoard->nextMissionId + 1;
    bad["state"]["missions"].push_back(std::move(duplicate));
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    auto repeated = state;
    auto second = mission;
    second.id = static_cast<std::uint32_t>(repeated.missionBoard->nextMissionId++);
    repeated.missions.push_back(std::move(second));
    const auto repeatRecord = encodeSessionRecord(repeated, content);
    auto repeatBody = Json::parse(repeatRecord.begin() + 8, repeatRecord.end() - 4);
    require(repeatBody["version"] == 132 &&
                decodeSessionRecord(repeatRecord, state.profile, content).sameWorld(repeated),
            "Body 132 lost the order or identity of repeated special assignments");
    repeatBody["state"]["missions"].back()["id"] = mission.id;
    rejects([&] { decodeSessionRecord(wireFrame(repeatBody), state.profile, content); }, SessionRecordCode::InvalidFields);

    const auto offered = SessionMissionOffer{mission, state.date, mission.description, 2, 3};
    state.missions.erase(state.missions.begin());
    state.missionBoard->offers.push_back(offered);
    const auto listed = encodeSessionRecord(state, content);
    const auto listedBody = Json::parse(listed.begin() + 8, listed.end() - 4);
    require(listedBody["version"] == 105 && listedBody["state"]["mission_board"]["offers"][0]["mission"]["special_mission"] == 0 &&
                decodeSessionRecord(listed, state.profile, content).sameWorld(state),
            "A saved campaign offer lost its objective");
    bad = listedBody;
    bad["version"] = 104;
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);
    bad = listedBody;
    auto assigned = bad["state"]["mission_board"]["offers"][0]["mission"];
    assigned["id"] = state.missionBoard->nextMissionId;
    bad["state"]["mission_board"]["next_mission_id"] = state.missionBoard->nextMissionId + 1;
    bad["state"]["missions"].push_back(std::move(assigned));
    rejects([&] { decodeSessionRecord(wireFrame(bad), state.profile, content); }, SessionRecordCode::InvalidFields);

    auto another = offered;
    another.mission.id = static_cast<std::uint32_t>(state.missionBoard->nextMissionId++);
    state.missionBoard->offers.push_back(another);
    auto record = encodeSessionRecord(state, content);
    auto parallel = Json::parse(record.begin() + 8, record.end() - 4);
    require(parallel["version"] == 133 && decodeSessionRecord(record, state.profile, content).sameWorld(state),
            "Body 133 lost the order or identities of repeated special offers");
    auto previous = parallel;
    previous["version"] = 132;
    rejects([&] { decodeSessionRecord(wireFrame(previous), state.profile, content); }, SessionRecordCode::InvalidFields);
    state.missions.push_back(another.mission);
    state.missionBoard->offers.pop_back();
    record = encodeSessionRecord(state, content);
    parallel = Json::parse(record.begin() + 8, record.end() - 4);
    require(parallel["version"] == 133 && decodeSessionRecord(record, state.profile, content).sameWorld(state),
            "An assigned mission and a remaining offer lost their shared objective on reopen");
}

enum class RecordScope { All, AllFileTheft, Financial, Revelation };
void run(const ContentSet &content, const ContentSet &withState, const std::filesystem::path &destination,
         RecordScope scope) {
    OnboardingProfile agent{{"Agent", "M9-private-secret"}, {3, true}, OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, agent, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    if (scope == RecordScope::AllFileTheft) { allFileTheftObjectives(state, content); return; }
    if (scope == RecordScope::Revelation) { revelationRecords(state, content); return; }
    // Legacy conversion cases start with uncaptured totals; known scores have their own vectors.
    state.highSecurityHacks.reset();
    if (scope == RecordScope::Financial) { financialRecords(state, content); return; }
    bankRobberyRecords(state, content);
    accountLogRecords(state, content);
    legalNewsRecords(state, content);
    actorConnectionRecords(state, content);
    incomingMailRecords(state, content, destination.parent_path() / "incoming-opening");
    ratingRecords(state, content);
    scheduleRecords(state, content);
    missionDueRecords(state, content);
    missionDefinitionRecords(state, content);
    missionRuleStateRecords(state, content);
    npcRecords(state, content);
    actorRecords(state, content);
    gatewayValueRecords(state, content);
    progressRecords(state, content);
    winningCodeRecords(state, content);
    linuxRandomRecords(state, content);
    seizureRecords(state, content);
    personNameRecords(state, content);
    gatewayInstanceRecords(state, content);
    companyAdministrators(state, content);
    companyManagingDirectors(state, content);
    wireRejections(state, content);
    companyWorldRecords(state, content);
    revelationRecords(state, content);
    campaignStateRecords(state, content);
    gatewaySnapshotRecords(state, content);
    populationRecords(state, content);
    socialSecurityRecords(state, content);
    initializedWorldRecords(state, content);
    criminalDatabaseRecords(state, content);
    passwordChallengeRecords(state, content);
    highSecurityRecords(state, content);
    financialRecords(state, content);
    playerFinancialRecords(state, content);
    auto logDestination = destination;
    logDestination += ".logs";
    accessLogRecords(state, content, logDestination);
    contactRecords(state, content);
    deletionRecords(state, content);
    recordChangeObjectives(state, content);
    financialObjectives(state, content);
    traceObjectives(state, content);
    accountChangeObjectives(state, content);
    fineObjectives(state, content);
    allDeletionCategories(state, content);
    frameUserRecords(state, content);
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
    state.generation = 42; state.bootComplete = true; state.connected = true;
    state.route.push_back("128.185.0.8"); state.savedRoute = {"127.0.0.1", "128.185.0.4"};
    state.gateway.cpus.push_back(80); state.gateway.security = {"security fixture"}; state.gateway.upgrades = {"upgrade fixture"};
    Test::editFile(state.gateway.files, 0, [](FileData &file) { file.version = 1.1f; });
    state.account.balance = INT32_MIN; state.account.loan = 123; state.speed = 4; state.age = 34;
    state.messages[0].subject = {"hacker-elite:session.initialize", "org.example.session:typed",
        {{"count", std::int64_t{-9007199254740991LL}}, {"ratio", -0.125}, {"label", std::string{"Résumé 👩🏽‍💻"}}}};
    auto second = state.messages[0]; second.id = 2; second.date -= 60; second.codes.clear();
    second.subject.arguments["ratio"] = 2.0;
    state.messages.push_back(second);
    state.missions[0].payment = INT32_MAX;
    state.draft = {"agent@fixture", "Résumé", "A draft\nwith Unicode 👩🏽‍💻", state.gateway.files.at(0)->data};
    state.draft.claims = {{1, "Captured claim\nRésumé 👩🏽‍💻"}, {999, "A mission removed before delivery"}};
    state.missionBoard->nextMissionId = 1000;
    state.messages[0].sender = "internal@Uplink.net";
    state.messages[1].body = {"hacker-elite:world.mail", "hacker-elite:mail.completed.full",
        {{"payment", std::int64_t{0}}}, {{"employer", state.missions[0].employer}}};
    state.missions[0].paymentStatus = 1;
    state.playerConvictions = "None\n";
    state.missions[0].contactTerms = SessionMissionContact{110,state.missions[0].description,{},state.missions[0].employer};
    state.hosts[0].targetable = false;
    state.hosts[1].targetable = true;
    state.worldNextUpdate = state.date + 2;
    state.loanInterestNext = state.date - 1;
    state.mail = SessionMailState{17, -32, 8, 10, {
        {5, state.date, "PLAYER", "internal@Uplink.net", state.draft},
        {7, state.date + 1, "PLAYER", "custom@recipient", state.draft}}};
    state.draft.body = "Edited after sending";
    state.gateway.files.erase(state.gateway.files.at(1)->id);
    state.gateway.files.erase(state.gateway.files.at(2)->id);
    state.gateway.files.insert({"Document",1,2,4,1,1.25f,0},4);
    const auto bytes = encodeSessionRecord(state, content);
    auto restored = decodeSessionRecord(bytes, agent, content);
    require(encodeSessionRecord(restored, content) == bytes, "Session round trip lost fields, text types or float precision");
    auto legacy = Json::parse(bytes.begin() + 8, bytes.end() - 4);
    auto &employer = legacy["state"]["messages"][1]["body"]["references"]["employer"];
    employer["behavior"] = "org.hackerelite.base:session.initialize";
    employer["key"] = "org.hackerelite.base:session.owner.uplink";
    legacy["state"]["draft"]["body"] = "org.hackerelite.base:session.initialize";
    auto expected = state;
    expected.draft.body = "org.hackerelite.base:session.initialize";
    require(decodeSessionRecord(wireFrame(legacy), agent, content).sameWorld(expected),
            "Nested references or literal draft text changed during migration");
    require(restored.mail == state.mail && restored.draft == state.draft &&
        restored.loanInterestNext == state.loanInterestNext &&
        restored.worldNextUpdate == state.worldNextUpdate && restored.messages[0].sender == "internal@Uplink.net" &&
        restored.messages[1].body == state.messages[1].body && restored.missions[0].paymentStatus == 1 &&
        restored.hosts[0].targetable == false && restored.hosts[1].targetable == true &&
        !restored.hosts[2].targetable, "Mail facts, claims, references or shared cursor changed");
    require(restored.mail->pending[0].draft.body != restored.draft.body &&
        restored.mail->pending[0].draft.attachment == restored.draft.attachment,
        "Queued mail borrowed the current draft or gateway data");
    require(formatSessionText(content, "en", restored.messages[1].body).find("0c") != std::string::npos &&
        formatSessionText(content, "fr", restored.messages[1].body) == formatSessionText(content, "en", restored.messages[1].body),
        "Saved response references lost display-time localization");
    require(restored.gateway.files == state.gateway.files && restored.draft.attachment == state.draft.attachment &&
                !restored.gateway.files.entries().back(), "Bank holes, identity, metadata or copied attachment changed");
    require(restored.generation == 42 && restored.connected && restored.route == state.route && restored.savedRoute == state.savedRoute,
        "Record decoding applied live connection policy");
    require(restored.gateway.files.at(0)->data.version == 1.1f && restored.randomSeed == state.randomSeed && restored.date == state.date,
        "Record decoding changed numeric state");
    require(std::get<std::int64_t>(restored.messages[0].subject.arguments.at("count")) == -9007199254740991LL
        && std::get<double>(restored.messages[0].subject.arguments.at("ratio")) == -0.125
        && std::get<double>(restored.messages[1].subject.arguments.at("ratio")) == 2.0,
        "Typed text arguments changed");
    auto damaged = bytes; damaged[10] ^= 1;
    rejects([&] { restored = decodeSessionRecord(damaged, agent, content); }, SessionRecordCode::Checksum);
    require(encodeSessionRecord(restored, content) == bytes, "Failed decode replaced the caller's state");
    auto wrong = agent; wrong.registration.password = "another code";
    rejects([&] { decodeSessionRecord(bytes, wrong, content); }, SessionRecordCode::AgentMismatch);
    wrong = agent; wrong.identity->sha256 = std::string(64, 'f');
    rejects([&] { decodeSessionRecord(bytes, wrong, content); }, SessionRecordCode::AgentMismatch);
    auto unsupported = agent; unsupported.identity = captureOnboardingIdentity(withState);
    rejects([&] { decodeSessionRecord(bytes, unsupported, withState); }, SessionRecordCode::UnsupportedState);
    auto invalid = state; invalid.profile = unsupported;
    rejects([&] { encodeSessionRecord(invalid, withState); }, SessionRecordCode::UnsupportedState);
    invalid = state; invalid.randomSeed = 0;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.loanInterestNext.reset();
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.loanInterestNext = 0;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.mail->nextMessageId = 2;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.mail->pending[1].id = 5;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.draft.claims.push_back(invalid.draft.claims[0]);
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.messages[1].body.references["employer"].references["nested"] = state.missions[0].employer;
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    invalid = state; invalid.messages[1].body.arguments["employer"] = std::string("Collision");
    rejects([&] { encodeSessionRecord(invalid, content); }, SessionRecordCode::InvalidFields);
    std::ofstream output(destination, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    output.close(); require(!output.fail(), "Could not write private test fixture");
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const bool inspectLogs = argc == 7 && std::filesystem::path(argv[6]) == "--inspect-logs";
        const bool allTheftOnly = argc == 7 && std::filesystem::path(argv[6]) == "--all-file-theft";
        const bool financialOnly = argc == 7 && std::filesystem::path(argv[6]) == "--financial-records";
        const bool revelationOnly = argc == 7 && std::filesystem::path(argv[6]) == "--revelation";
        if (argc != 6 && !inspectLogs && !allTheftOnly && !financialOnly && !revelationOnly) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto base = std::filesystem::path(argv[2]);
        const auto content = ContentSet::load({base, std::filesystem::path(argv[3])}, &data);
        if (inspectLogs) {
            auto path = std::filesystem::path(argv[5]);
            path += ".logs";
            inspectAccessLogs(content, path);
            return 0;
        }
        const auto withState = ContentSet::load({base, std::filesystem::path(argv[4])}, &data);
        run(content, withState, std::filesystem::path(argv[5]), revelationOnly ? RecordScope::Revelation : financialOnly ? RecordScope::Financial :
            allTheftOnly ? RecordScope::AllFileTheft : RecordScope::All);
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
