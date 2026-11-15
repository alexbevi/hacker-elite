// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/social_security_record.h"
#include "game/session_random.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
void require(bool value, std::string_view reason) { if (!value) throw std::runtime_error(std::string(reason)); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("social-private-marker") == std::string_view::npos,
                "Provider failure leaked private error text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    SocialSecurityRecordRule rule(content);
    nlohmann::json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    for (const auto &vector : vectors) {
        const auto actual = rule.generate("Zoë O'Connor", vector.at("age").get<std::int32_t>(),
                                          vector.at("seed").get<std::uint32_t>());
        require(actual.fields == vector.at("fields").get<RecordFields>() &&
                    actual.randomSeed == vector.at("after").get<std::uint32_t>(),
                "Social fields or five-draw order differs at seed " + vector.at("seed").dump());
    }
    const RecordFields player{{"Name", "Registered Agent"}, {"D.O.B", "24 - 3 - 1989"},
        {"Social Security", "14011401"}, {"Marital Status", "Single"}, {"Personal Status", "Self-Employed"}};
    require(rule.registered("Registered Agent", 12345) == SocialSecurityRecordCandidate{player, 12345},
            "Registered social fields changed or consumed RNG");
    rejects([&] { rule.generate("Agent", -1, 1); });
    rejects([&] { rule.generate("Agent", 151, 1); });
    rejects([&] { rule.registered("Agent", 0); });
    require(rule.checkActive(), "Bad caller input retired a healthy social rule");
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    {
        const auto selection = selected("custom"); SocialSecurityRecordRule custom(selection);
        SessionRandom random(12345); random.draw(7, 7);
        const RecordFields fields{{"Name", "Agent"}, {"Personal Status", "Lua status 21"},
                                   {"Extra", "Résumé\r\n"}, {"Empty", ""}};
        require(custom.generate("Agent", 21, 12345) == SocialSecurityRecordCandidate{fields, random.state()},
                "Custom social content/RNG fell back to native values");
        auto registered = fields; registered["Personal Status"] = "Lua status 99";
        require(custom.registered("Agent", 12345) == SocialSecurityRecordCandidate{registered, random.state()},
                "Registered social fields bypassed the selected provider");
    }
    {
        const auto selection = selected("minimal"); SocialSecurityRecordRule minimal(selection);
        require(minimal.generate("Agent", 0, 17) == SocialSecurityRecordCandidate{{{"Name", "Agent"}}, 17},
                "C++ imposed a default social vocabulary or required optional fields");
    }
    {
        const auto selection = selected("fresh"); SocialSecurityRecordRule fresh(selection);
        for (int i = 0; i < 2; ++i)
            require(fresh.generate("Agent", 21, 17).fields.at("Count") == "1" &&
                        fresh.registered("Agent", 17).fields.at("Count") == "1", "Social exports retained VM locals");
    }
    for (const auto name : {"feature", "schema", "signature", "extra-export", "no-gameplay"}) rejects([&] {
        const auto selection = selected(name); SocialSecurityRecordRule invalid(selection);
    });
    for (const auto name : {"module-host", "module-random", "random31", "math", "bank", "late-error", "wrong-person", "budget"}) {
        const auto selection = selected(name); SocialSecurityRecordRule broken(selection);
        rejects([&] { broken.generate("Agent", 21, 12345); });
        require(!broken.checkActive(), "Failed social provider stayed active");
        rejects([&] { broken.registered("Agent", 12345); });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    SocialSecurityRecordRule cancelled(content, token);
    require(cancelled.registered("Agent", 12345).randomSeed == 12345, "Cancellable social query failed");
    token->store(true);
    rejects([&] { cancelled.generate("Agent", 21, 12345); });
    token->store(false);
    require(!cancelled.checkActive(), "Cleared cancellation revived a retired social rule");
    std::cout << vectors.size() << " independent social field/RNG vectors, registered/custom records and guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
