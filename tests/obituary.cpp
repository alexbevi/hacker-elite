// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/obituary.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
Json capture(const ContentSet &content, const Json &test) {
    const SessionText reason{"org.hackerelite.base:session.initialize", "org.hackerelite.base:session.mail.welcome.subject", {}};
    ObituaryFacts facts{test.at("handle").get<std::string>(), test.at("date").get<std::uint32_t>(), reason, test.at("balance").get<std::int32_t>(), test.at("uplink").get<std::int32_t>(),
        test.at("neuromancer").get<std::int32_t>(), test.at("special_missions").get<std::int32_t>(), test.at("lives_ruined").get<std::int32_t>(), test.at("systems_destroyed").get<std::int32_t>(),
        test.at("high_security_hacks").get<std::int32_t>(), test.at("uplink_score").get<std::int32_t>(), test.at("gateway_value").get<std::int32_t>(), test.at("demo").get<bool>(), test.at("warez").get<bool>()};
    if (test.value("bad_reason", false)) facts.reason.key = "org.hackerelite.base:missing.reason";
    if (test.value("bad_utf8", false)) facts.handle = std::string("bad\xff", 4);
    const auto before = facts;
    const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
    Json output;
    try {
        const auto value = prepareObituary(content, facts, token);
        require(value == prepareObituary(content, facts, token), "Repeated capture retained VM state");
        require(value.handle == facts.handle && value.date == facts.date && value.reason == facts.reason &&
                value.demo == facts.demo && value.warez == facts.warez, "Provider changed captured identity, reason or flags");
        output = {{"money", value.money}, {"uplink", value.uplink}, {"neuromancer", value.neuromancer},
            {"special_missions", value.specialMissions}, {"lives_ruined", value.livesRuined},
            {"systems_destroyed", value.systemsDestroyed}, {"high_security_hacks", value.highSecurityHacks}, {"score", value.score}};
        require(!test.contains("failure"), "Expected typed failure did not occur");
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-obituary-error") == std::string_view::npos,
                "Private provider failure escaped");
        if (test.contains("failure")) {
            const auto *script = dynamic_cast<const ScriptError *>(&error);
            require(script && int(script->reason) == test.at("failure").get<int>(), "Lost typed script failure");
        }
        output = {{"error", true}};
    }
    require(facts == before, "Calculation changed captured input facts");
    return output;
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        require(argc == 4 || argc == 5, "Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc == 5) packs.emplace_back(argv[4]);
        const auto content = ContentSet::load(packs, &data);
        Json cases; std::ifstream(fs::path(argv[3]) / "cases.json") >> cases;
        Json output = Json::array();
        for (const auto &test : cases) output.push_back(capture(content, test));
        std::cout << output.dump() << '\n';
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
