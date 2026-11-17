// SPDX-License-Identifier: GPL-3.0-or-later
#include "contact_record_fixture.h"
#include "game/access_codes.h"
#include "content/content_set.h"
#include "game/bank_loan_interest.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <iostream>
#include <miniz.h>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected access-code rejection");
}
Json body(const std::vector<std::uint8_t> &bytes) { return Json::parse(bytes.begin() + 8, bytes.end() - 4); }
std::vector<std::uint8_t> record(const Json &body) {
    std::vector<std::uint8_t> bytes{'H', 'E', 'S', 'E', 'S', 'S', '0', '1'};
    const auto payload = body.dump();
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    const auto crc = static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()));
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(crc >> shift));
    return bytes;
}
Json version4(Json value) {
    value["version"] = 4; HackerElite::Test::stripContactFacts(value);
    auto &state = value["state"];
    state.erase("mail");
    state.erase("world_next_update");
    state.erase("mission_board");
    state.erase("loan_interest_next");
    state.erase("company_world");
    state.erase("world_schedule");
    for (const auto *key : {"population", "social_security", "initialized_world", "criminal",
                            "high_security_hacks", "financial", "npc_world"}) state.erase(key);
    state["draft"].erase("claims");
    for (auto &host : state["hosts"]) {
        host.erase("recent_hacks");
        host.erase("targetable");
    }
    for (auto &message : state["messages"])
        message.erase("sender");
    for (auto &mission : state["missions"])
        mission.erase("payment_status");
    const auto plain = [](auto &&self, Json &item) -> void {
        if (item.is_object()) item.erase("references");
        if (item.is_structured())
            for (auto &child : item)
                self(self, child);
    };
    plain(plain, state);
    return value;
}
void run(const std::filesystem::path &icu, const std::filesystem::path &base) {
    const IcuData data(icu);
    const auto content = ContentSet::load({base}, &data);
    const OnboardingProfile agent{{"Agent", "codebook-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewayConnected,
                                  captureOnboardingIdentity(content)};
    auto world = createSession(content, agent, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                               SessionRandom(12345));
    world.generation = 1;
    auto oldBody = body(encodeSessionRecord(world, content));
    oldBody = version4(std::move(oldBody));
    const auto oldBytes = record(oldBody), originalBytes = oldBytes;
    const auto restored = decodeSessionRecord(oldBytes, agent, content);
    const auto prepared = prepareLoanInterestSchedule(content, restored);
    const auto rewritten = decodeSessionRecord(encodeSessionRecord(prepared, content), agent, content);
    require(oldBytes == originalBytes && restored.codes == world.codes && rewritten.codes == world.codes,
            "Version-4 conversion changed input or lost remembered codes");

    const auto pair = parseAccessCode("labels ignored 'agent', anything 'password'");
    require(pair && pair->key == "agent" && pair->code == "password" && pair->hasName,
            "Native parser unexpectedly interpreted protocol labels");
    const auto single = parseAccessCode("CODE:'rosebud'");
    require(single && single->key == "rosebud" && single->code == "rosebud" && !single->hasName,
            "Password-only storage key incorrectly became admin");
    const auto empty = parseAccessCode("'' ''");
    require(empty && empty->key.empty() && empty->code.empty(), "Empty native quoted fields stopped parsing");
    for (const auto malformed : {"", "unquoted", "'one", "'one' quote'", "'a' 'b' 'c'"})
        require(!parseAccessCode(malformed), "Malformed quote count parsed");
    require(!parseAccessCode(std::string(256, 'x')) && !parseAccessCode(std::string("'a'\0'b'", 7)),
            "Parser accepted native-buffer overflow or embedded NUL");
    require(userIdAccessCode("Agént", "clé") == "NAME:'Agént', CODE:'clé'", "Generated protocol bytes changed");
    require(passwordAccessCode("clé")=="CODE:'clé'" && passwordAccessCode("")=="CODE:''" &&
                passwordAccessCode("a'b")=="CODE:'a'b'", "Raw access code invented a name, normalization or escaping");
    require(passwordAccessCode(std::string(120,'x')).size()==127,"Raw code rejected the native output-buffer boundary");
    rejects([&]{passwordAccessCode(std::string(121,'x'));});
    rejects([&]{passwordAccessCode(std::string("a\0b",3));});
    rejects([&]{passwordAccessCode(std::string(1,char(255)));});
    require(!parseAccessCode(userIdAccessCode("O'Brien", "code")), "Generator invented a native escaping convention");
    require(userIdAccessCode(std::string(111, 'x'), "").size() == 127, "Native store boundary rejected");
    rejects([&] { userIdAccessCode(std::string(112, 'x'), ""); });
    rejects([&] { userIdAccessCode("Agent", std::string(1, char(255))); });
    rejects([&] { userIdAccessCode(std::string("a\0b", 3), "code"); });

    constexpr std::string_view host = "128.185.0.4";
    const auto remember = [&](std::string value) { return world.rememberCode({std::string(host), std::move(value)}); };
    const auto initialCodes = world.codes;
    const auto initialRandom = world.randomSeed;
    require(remember(userIdAccessCode("alice", "one")) && remember(userIdAccessCode("bob", "two")),
            "Different accounts at one host did not accumulate");
    require(!remember(userIdAccessCode("alice", "one")), "Exact duplicate changed the code bank");
    require(remember(userIdAccessCode("alice", "new")), "Changed account credential was ignored");
    require(world.codes[initialCodes.size()].value == userIdAccessCode("bob", "two") &&
                world.codes.back().value == userIdAccessCode("alice", "new"),
            "Replacement did not remove and append in native per-host order");
    require(remember("CODE:'first'") && remember("CODE:'second'"),
            "Password-only values incorrectly shared an admin key");
    require(remember(userIdAccessCode("first", "named")) &&
                world.codes.back().value == userIdAccessCode("first", "named"),
            "Native two-/four-quote key collision was ignored");
    require(remember("opaque alpha") && remember("opaque beta") && !remember("opaque alpha"),
            "Opaque protocol values were dropped or incorrectly merged");
    require(world.rememberCode({"128.185.0.8", userIdAccessCode("alice", "other-host")}),
            "Account keys leaked across hosts");
    require(world.randomSeed == initialRandom, "Code storage consumed RNG");
    world.validate(content);
    const auto encoded = encodeSessionRecord(world, content);
    const auto loaded = decodeSessionRecord(encoded, agent, content);
    require(loaded.codes == world.codes && loaded.randomSeed == world.randomSeed,
            "Multiple codes did not survive record round-trip");
    auto legacyMultiple = body(encoded);
    legacyMultiple = version4(std::move(legacyMultiple));
    rejects([&] { decodeSessionRecord(record(legacyMultiple), agent, content); });
    auto duplicate = world;
    duplicate.codes.push_back(duplicate.codes.back());
    rejects([&] { duplicate.validate(content); });
    duplicate = world;
    duplicate.codes.push_back({std::string(host), userIdAccessCode("alice", "stale")});
    rejects([&] { duplicate.validate(content); });
    // Mail can carry several updates for one account; applying them is a later rule.
    world.messages.front().codes = {{std::string(host), userIdAccessCode("alice", "older")},
                                    {std::string(host), userIdAccessCode("alice", "newer")}};
    world.validate(content);
    const auto mailRecord = encodeSessionRecord(world, content);
    require(decodeSessionRecord(mailRecord, agent, content).messages.front().codes == world.messages.front().codes,
            "Message code bundles used player-bank replacement semantics");
    auto legacyMail = body(mailRecord);
    legacyMail["state"]["codes"] = oldBody.at("state").at("codes");
    legacyMail = version4(std::move(legacyMail));
    rejects([&] { decodeSessionRecord(record(legacyMail), agent, content); });

    const auto before = world.codes;
    for (const auto &bad : {SessionCode{"unknown", "code"}, SessionCode{std::string(host), std::string(128, 'x')},
                            SessionCode{std::string(host), std::string("a\0b", 3)},
                            SessionCode{std::string(host), std::string(1, char(255))}})
        rejects([&] { world.rememberCode(bad); });
    require(world.codes == before && world.randomSeed == initialRandom, "Rejected code changed the world");
    world.codes.push_back({std::string(host), std::string(128, 'x')});
    world.validate(content);
    require(!world.rememberCode(world.codes.back()), "Exact legacy-bound duplicate was rejected");
    require(decodeSessionRecord(encodeSessionRecord(world, content), agent, content).codes == world.codes,
            "Persisted legacy-bound opaque value did not survive");
    world.codes.clear();
    for (unsigned i = 0; i < 256; ++i)
        remember(userIdAccessCode("account" + std::to_string(i), "code"));
    const auto full = world.codes;
    rejects([&] { remember(userIdAccessCode("extra", "code")); });
    require(world.codes == full && !remember(full.front().value), "Full bank changed on rejection or duplicate");
    require(remember(userIdAccessCode("account0", "replacement")) && world.codes.size() == 256,
            "Full bank could not replace an existing account");
    world.validate(content);
    std::cout << "Native code parsing/replacement, bounded publication and v4/current record compatibility passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
