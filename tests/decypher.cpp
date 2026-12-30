// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decypher.h"
#include "game/world_security.h"
#include "resources/detail.h"
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("decypher-private-marker") == std::string_view::npos,
                "Provider diagnostic exposed arbitrary payload");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto raw = Detail::readFile(root / "vectors.json", 4 * 1024 * 1024);
    const auto vectors = nlohmann::json::parse(raw);
    DecypherRule rule(content);
    const std::array<SecuritySystemState, 1> activeMonitor{{{4, 1, true, false}}};
    const std::span<const SecuritySystemState> monitored = activeMonitor;
    const auto work = [](const nlohmann::json &v) {
        return DecypherWork{v.at("required").get<std::int32_t>(), v.at("completed").get<std::int32_t>(),
            v.at("units").get<std::int32_t>(), v.at("version").get<float>(), v.at("locked").get<unsigned>()};
    };
    for (const auto &v : vectors) {
        if (v.at("expected").contains("error")) {
            DecypherRule unsupported(content);
            rejects([&] { unsupported.advance(work(v)); });
            require(!unsupported.checkActive(), "Nonterminating native arithmetic stayed active");
            continue;
        }
        const auto result = [&] {
            try {
                const auto systems = v.at("monitor").get<bool>() ? monitored : std::span<const SecuritySystemState>{};
                return rule.target(v.at("difficulty").get<std::int32_t>(), systems,
                                   SessionRandom(v.at("seed").get<std::uint32_t>()));
            } catch (const std::exception &why) {
                throw std::runtime_error(v.dump() + ": " + why.what());
            }
        }();
        const nlohmann::json actual{
            {"required", result.required},
            {"trace", result.trace},
            {"random", std::get<std::uint32_t>(result.random.state().value())},
        };
        if (actual != v.at("expected"))
            throw std::runtime_error("Native candidate differs: " + v.dump() + " actual " + actual.dump());
    }
    rejects([&] { rule.target(-1, monitored, SessionRandom(1)); });
    rejects([&] { rule.advance({1, 0, -1, 1, 0}); });
    rejects([&] { rule.advance({1, 0, 1, 1, 421}); });
    for (float version :
         {0.f, -1.f, 1001.f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
        rejects([&] { rule.advance({1, 0, 1, version, 0}); });
    require(rule.checkActive(), "Caller validation retired a healthy rule");
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    {
        const auto customContent = selected("custom");
        DecypherRule custom(customContent);
        SessionRandom input(12345), expected = input;
        (void)expected.draw(0, INT32_MAX);
        const auto target = custom.target(180, monitored, input);
        require(target.required == 7 && !target.trace && target.random.state() == expected.state() &&
                    input.state() == 12345,
                "Custom target candidates changed input RNG or used default policy");
        require(custom.advance({7, 0, 0, 1, 17}) == DecypherProgress{-3, DecypherOutcome::Complete, 17},
                "C++ imposed native completion or cell policy on a custom rule");
    }
    {
        const auto customContent = selected("hold");
        DecypherRule custom(customContent);
        require(custom.advance({7, 0, 1, 1, 4}) == DecypherProgress{8, DecypherOutcome::Progress, 4},
                "C++ inferred completion above required work");
    }
    {
        const auto customContent = selected("fresh");
        DecypherRule fresh(customContent);
        require(fresh.target(180, {}, SessionRandom(1)).required == 1 &&
                    fresh.target(180, {}, SessionRandom(1)).required == 1 &&
                    fresh.advance({7, 0, 1, 1, 0}).completed == 1 &&
                    fresh.advance({7, 0, 1, 1, 0}).completed == 1,
                "Rule queries retained VM globals");
    }
    for (const auto name : {"feature", "schema", "signature", "extra-export"})
        rejects([&] {
            const auto customContent = selected(name);
            DecypherRule invalid(customContent);
        });
    for (const auto name : {"target-missing", "target-overflow", "target-type", "target-duplicate",
                            "target-after", "target-error", "target-phase", "module-host", "module-math", "bad-index"}) {
        const auto customContent = selected(name);
        DecypherRule broken(customContent);
        SessionRandom random(12345);
        rejects([&] { broken.target(180, monitored, random); });
        require(random.state() == 12345 && !broken.checkActive(),
                "Failed target changed RNG or stayed active");
        rejects([&] { broken.advance({7560, 0, 1, 1, 0}); });
    }
    for (const auto name :
         {"missing", "duplicate", "overflow", "locked", "unlock", "unknown", "type", "result", "late-error",
          "random", "phase", "budget", "heap", "module-host", "module-math"}) {
        const auto customContent = selected(name);
        DecypherRule broken(customContent);
        rejects([&] { broken.advance({7560, 0, 1, 1, 4}); });
        require(!broken.checkActive(), "Failed work provider stayed active");
        rejects([&] { broken.target(180, {}, SessionRandom(1)); });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    DecypherRule cancelled(content, token);
    (void)cancelled.target(180, {}, SessionRandom(1));
    token->store(true);
    rejects([&] { cancelled.advance({7560, 0, 1, 1, 0}); });
    token->store(false);
    require(!cancelled.checkActive(), "Cancellation did not latch");
    const auto featureRoot = root / "no-behaviors";
    fs::create_directory(featureRoot);
    const auto source = Detail::readFile(base / "manifest.json", 1024 * 1024);
    auto manifest = nlohmann::json::parse(source);
    manifest["requires"] = {"catalogs-v1", "messageformat-v1", "decypher-v1"};
    for (const auto key : {"script_api", "lua", "behaviors", "replacements"})
        manifest.erase(key);
    manifest["catalogs"] = {{"en", "en.json"}};
    const auto json = manifest.dump();
    std::ofstream(featureRoot / "manifest.json", std::ios::binary) << json;
    const auto catalog = Detail::readFile(base / "locales/en.json", 1024 * 1024);
    std::ofstream(featureRoot / "en.json", std::ios::binary).write(
        reinterpret_cast<const char *>(catalog.data()), static_cast<std::streamsize>(catalog.size()));
    try {
        (void)ContentSet::load({featureRoot}, &icu);
        throw std::runtime_error("Feature without behaviors was admitted");
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("decypher-v1 requires behaviors-v1") != std::string_view::npos,
                "Feature rejected for an unrelated reason");
    }
    std::cout << "Decypher target RNG, replacement outcomes, fresh VMs and publication guards passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4)
            return 2;
        run(argv[1], argv[2], argv[3]);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
