// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_seizure.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> Json query(const ContentSet &content, const ScriptCancellation &token, F action) {
    std::unique_ptr<GatewaySeizureRule> rule;
    try {
        rule = std::make_unique<GatewaySeizureRule>(content, token);
        const auto first = action(*rule);
        require(rule->checkActive() && action(*rule) == first, "Repeated query retained VM state or changed facts");
        return first;
    } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-seizure-error") == std::string_view::npos,
            "Private provider failure escaped");
        const bool active = rule && rule->checkActive();
        if (rule && !active) {
            bool failed = false;
            try { (void)action(*rule); } catch (...) { failed = true; }
            require(failed, "Failed provider ran again or fell back to defaults");
        }
        return {{"error", true}, {"active", active}};
    }
}
void run(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "cases.json") >> cases;
    Json output = Json::array();
    for (const auto &test : cases) {
        const GatewaySeizureFacts facts{test.at("player").get<bool>(), test.at("captured").get<std::int32_t>(),
            test.at("current").is_null() ? std::nullopt : std::optional(test.at("current").get<std::int32_t>())};
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        const auto schedule = query(content, token, [&](auto &rule) -> Json {
            Json result = Json::array();
            for (const auto &item : rule.schedule(test.at("now").get<std::uint32_t>()))
                result.push_back({{"kind", item.kind == GatewaySeizureEvent::Seizure ? "seizure" : "warning"}, {"date", item.date}});
            return result;
        });
        const auto warning = query(content, token, [&](auto &rule) -> Json {
            return rule.warning(facts, test.at("proximity").get<std::int32_t>());
        });
        const auto resolved = query(content, token, [&](auto &rule) -> Json {
            const auto result = rule.resolve(facts);
            return {{"kind", int(result.kind)}, {"uplink", result.uplinkDelta}, {"neuro", result.neuromancerDelta}};
        });
        output.push_back({{"schedule", schedule}, {"warning", warning}, {"resolve", resolved}});
    }
    std::cout << output.dump() << '\n';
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
        const auto content = ContentSet::load(packs, &data); run(content, fs::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
