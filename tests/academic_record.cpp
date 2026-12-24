// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/academic_record.h"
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
        require(std::string_view(error.what()).find("academic-private-marker") == std::string_view::npos,
                "Provider failure leaked private error text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    AcademicRecordRule rule(content);
    nlohmann::json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    for (const auto &vector : vectors) {
        const auto actual = rule.generate("Zoë O'Connor", vector.at("age").get<std::int32_t>(),
                                          vector.at("seed").get<std::uint32_t>());
        require(actual.fields == vector.at("fields").get<RecordFields>() &&
                    actual.randomSeed == vector.at("after").get<std::uint32_t>(),
                "Academic field bytes, numeric boundary or conditional RNG sequence differs at seed " +
                    vector.at("seed").dump() + " age " + vector.at("age").dump());
    }
    const RecordFields player{{"Name", "Registered Agent"}, {"IQ", "172"},
        {"College", "Maths    -   A\nPhysics    -    A\nElectronics    -   A\nComputing    -    A"},
        {"University", "Computer Science, Class 1"}, {"Other", "Registered Uplink Agent"}};
    require(rule.registered("Registered Agent", 12345) == AcademicRecordCandidate{player, 12345},
            "Registered academic record changed native field bytes or consumed RNG");
    for (const auto &name : {std::string{}, std::string(128, 'X'), std::string("bad\0name", 8), std::string("\xff", 1)})
        rejects([&] { rule.generate(name, 21, 1); });
    rejects([&] { rule.generate("Agent", -1, 1); });
    rejects([&] { rule.generate("Agent", 151, 1); });
    rejects([&] { rule.registered("Agent", 0); });
    require(rule.checkActive() && rule.registered("Registered Agent", 12345).fields == player,
            "Invalid caller input retired a healthy rule");
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    {
        const auto selection = selected("custom"); AcademicRecordRule custom(selection);
        SessionRandom random(12345); random.draw(7, 7);
        const RecordFields fields{{"Name", "Agent"}, {"IQ", "Lua-owned IQ"}, {"Other", "Qualification 21"},
                                   {"Extra", "Résumé\r\n"}, {"Empty", ""}};
        require(custom.generate("Agent", 21, 12345) == AcademicRecordCandidate{fields, random.state()},
                "Custom qualification fields/RNG fell back to native rules");
        auto registered = fields; registered["Other"] = "Qualification 99";
        require(custom.registered("Agent", 12345) == AcademicRecordCandidate{registered, random.state()},
                "Registered records bypassed the selected provider");
    }
    {
        const auto selection = selected("minimal"); AcademicRecordRule minimal(selection);
        require(minimal.generate("Agent", 0, 17) == AcademicRecordCandidate{{{"Name", "Agent"}}, 17},
                "C++ required default academic fields or inferred a qualification");
    }
    {
        const auto selection = selected("fresh"); AcademicRecordRule fresh(selection);
        for (int i = 0; i < 2; ++i)
            require(fresh.generate("Agent", 21, 17).fields.at("IQ") == "1" &&
                        fresh.registered("Agent", 17).fields.at("IQ") == "1",
                    "Academic exports retained VM locals");
    }
    for (const auto name : {"feature", "schema", "signature", "extra-export", "no-gameplay"}) rejects([&] {
        const auto selection = selected(name); AcademicRecordRule invalid(selection);
    });
    for (const auto name : {"missing", "duplicate", "other-person", "value-type", "empty-key", "long-key",
                           "long-value", "embedded-nul", "utf8", "field-count", "range", "range-overflow", "result",
                           "bank", "late-error", "budget", "heap", "module-host", "module-random"}) {
        const auto selection = selected(name); AcademicRecordRule broken(selection);
        rejects([&] { broken.generate("Agent", 21, 12345); });
        require(!broken.checkActive(), "Failed academic provider stayed active");
        rejects([&] { broken.registered("Agent", 12345); });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    AcademicRecordRule cancelled(content, token);
    require(cancelled.registered("Agent", 12345).randomSeed == 12345, "Cancellable academic query failed");
    token->store(true);
    rejects([&] { cancelled.generate("Agent", 21, 12345); });
    require(!cancelled.checkActive(), "Cancelled academic owner remained active");
    std::cout << vectors.size() << " independent academic field/RNG vectors, registered/custom records and guards passed\n";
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
