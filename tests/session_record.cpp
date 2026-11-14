// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_bank_fixture.h"
#include "game/session_record.h"
#include "game/session_creation.h"
#include "content/content_set.h"
#include "profiles/onboarding_identity.h"
#include <fstream>
#include <iostream>

using namespace HackerElite;
namespace {
void require(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
template<class F> void rejects(F operation, SessionRecordCode expected) {
    try { operation(); }
    catch (const SessionRecordError &error) { require(error.code() == expected, "Wrong session record error"); return; }
    throw std::runtime_error("Expected session record rejection");
}
void run(const ContentSet &content, const ContentSet &withState, const std::filesystem::path &destination) {
    OnboardingProfile agent{{"Agent", "M9-private-secret"}, {3, true}, OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, agent, Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    rejects([&] { encodeSessionRecord(state, content); }, SessionRecordCode::InvalidFields);
    state.generation = 42; state.bootComplete = true; state.connected = true;
    state.route.push_back("128.185.0.8"); state.savedRoute = {"127.0.0.1", "128.185.0.4"};
    state.gateway.cpus.push_back(80); state.gateway.security = {"security fixture"}; state.gateway.upgrades = {"upgrade fixture"};
    Test::editFile(state.gateway.files, 0, [](FileData &file) { file.version = 1.1f; });
    state.account.balance = INT32_MIN; state.account.loan = 123; state.speed = 4; state.age = 34;
    state.messages[0].subject = {"org.hackerelite.base:session.initialize", "org.example.session:typed",
        {{"count", std::int64_t{-9007199254740991LL}}, {"ratio", -0.125}, {"label", std::string{"Résumé 👩🏽‍💻"}}}};
    auto second = state.messages[0]; second.id = 2; second.date -= 60; second.codes.clear();
    second.subject.arguments["ratio"] = 2.0;
    state.messages.push_back(second);
    state.missions[0].payment = INT32_MAX;
    state.draft = {"agent@fixture", "Résumé", "A draft\nwith Unicode 👩🏽‍💻", state.gateway.files.at(0)->data};
    state.draft.claims = {{1, "Captured claim\nRésumé 👩🏽‍💻"}, {999, "A mission removed before delivery"}};
    state.missionBoard->nextMissionId = 1000;
    state.messages[0].sender = "internal@Uplink.net";
    state.messages[1].body = {"org.hackerelite.base:world.mail", "org.hackerelite.base:mail.completed.full",
        {{"payment", std::int64_t{0}}}, {{"employer", state.missions[0].employer}}};
    state.missions[0].paymentStatus = 1;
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
        if (argc != 6) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        const auto base = std::filesystem::path(argv[2]);
        const auto content = ContentSet::load({base, std::filesystem::path(argv[3])}, &data);
        const auto withState = ContentSet::load({base, std::filesystem::path(argv[4])}, &data);
        run(content, withState, std::filesystem::path(argv[5]));
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
