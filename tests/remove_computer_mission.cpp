// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/remove_computer_mission.h"
#include "scripts/program.h"
#include <array>
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
template<class F> void rejects(F operation, std::optional<ScriptFailure> category = {}) {
    try { operation(); }
    catch (const ScriptError &e) {
        require(!category || e.reason == *category, "Query lost its script failure category");
        require(std::string_view(e.what()).find("remove-computer-private") == std::string_view::npos,
                "Query exposed private text");
        return;
    } catch (const std::exception &e) {
        require(!category, "Query lost its script failure type");
        require(std::string_view(e.what()).find("remove-computer-private") == std::string_view::npos,
                "Query exposed private text");
        return;
    }
    throw std::runtime_error("Expected remove-computer rejection");
}
std::string_view name(RemoveComputerMissionOutcome result) {
    constexpr std::array names{"completed", "partial", "awaiting-news", "unsupported"};
    return names.at(static_cast<unsigned>(result));
}
void vectors(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "vectors.json") >> cases;
    Json results = Json::array();
    for (const auto &input : cases) {
        std::vector<MissionNews> news;
        for (const auto &row : input.at("news")) news.push_back({row.at(0).get<std::int32_t>(), row.at(1).get<std::string>()});
        const auto before = input;
        results.push_back(name(evaluateRemoveComputerMission(content, input.at("address").get<std::string>(), news)));
        Json captured = Json::array();
        for (const auto &row : news) captured.push_back(Json::array({row.type, row.target}));
        require(captured == before.at("news"), "Query changed its input");
    }
    std::cout << results.dump() << '\n';
}
void replacements(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto load = [&](std::string_view which) { return ContentSet::load({base, root / which}, &data); };
    const std::array news{MissionNews{5, "target"}};
    const auto call = [&](const ContentSet &content) {
        return evaluateRemoveComputerMission(content, "target", news);
    };
    const auto custom = load("custom");
    require(call(custom) == RemoveComputerMissionOutcome::Completed, "Replacement did not select completion");
    const auto fresh = load("fresh");
    require(call(fresh) == RemoveComputerMissionOutcome::Partial && call(fresh) == RemoveComputerMissionOutcome::Partial,
            "Query reused a VM");
    for (const auto which : {"feature", "schema", "signature", "extra-export", "no-gameplay", "result", "return",
                             "forbidden", "module", "load-call", "negative", "out-of-range", "fraction"})
        rejects([&] { const auto content = load(which); call(content); });
    for (const auto &[which, category] : std::array{
             std::pair{"error", ScriptFailure::Runtime}, std::pair{"budget", ScriptFailure::Instructions},
             std::pair{"heap", ScriptFailure::Heap}})
        rejects([&] { const auto content = load(which); call(content); }, category);
    const auto content = ContentSet::load({base}, &data);
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { evaluateRemoveComputerMission(content, "target", news, cancelled); }, ScriptFailure::Cancelled);
    for (const auto &address : {std::string{}, std::string(24, 'x'), std::string(1, char(255)), std::string("x\0y",3)})
        rejects([&] { evaluateRemoveComputerMission(content, address, news); });
    for (const auto &target : {std::string(128,'x'), std::string(1,char(255)), std::string("x\0y",3)}) {
        const std::array invalid{MissionNews{6,target}};
        rejects([&] { evaluateRemoveComputerMission(content, "target", invalid); });
    }
    std::vector<MissionNews> excessive(4097, {6,"target"});
    rejects([&] { evaluateRemoveComputerMission(content, "target", excessive); });
    require(call(content) == RemoveComputerMissionOutcome::Partial, "Failure changed a later query");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5) return 2;
        const IcuData data{fs::path(argv[1])};
        const fs::path base(argv[2]), root(argv[3]);
        if (fs::path(argv[4]) == "vectors") {
            const auto content = ContentSet::load({base}, &data); vectors(content,root);
        } else replacements(data,base,root);
        return 0;
    } catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
