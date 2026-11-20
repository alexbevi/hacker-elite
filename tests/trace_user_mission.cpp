// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/trace_user_mission.h"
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
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation, std::optional<ScriptFailure> category = {}) {
    try {
        operation();
    } catch (const ScriptError &error) {
        require(!category || error.reason == *category, "Trace-user failure lost its category");
        require(std::string_view(error.what()).find("trace-user-private-marker") == std::string_view::npos,
                "Trace-user failure exposed private data");
        return;
    } catch (const std::exception &error) {
        require(!category, "Trace-user failure lost its script category");
        require(std::string_view(error.what()).find("trace-user-private-marker") == std::string_view::npos,
                "Trace-user failure exposed private data");
        return;
    }
    throw std::runtime_error("Expected trace-user rejection");
}
std::string_view name(TraceUserMissionOutcome result) {
    switch (result) {
    case TraceUserMissionOutcome::Completed:
        return "completed";
    case TraceUserMissionOutcome::ReceiverOnly:
        return "receiver-only";
    case TraceUserMissionOutcome::NotResponsible:
        return "not-responsible";
    case TraceUserMissionOutcome::Unsupported:
        return "unsupported";
    }
    throw std::runtime_error("Unknown trace-user outcome");
}
void vectors(const ContentSet &content, const fs::path &root) {
    Json cases;
    std::ifstream(root / "vectors.json") >> cases;
    Json results = Json::array();
    for (std::size_t index = 0; index < cases.size(); ++index) {
        const auto &input = cases[index];
        const auto hacker = input.at("hacker").get<std::string>(), body = input.at("body").get<std::string>();
        const auto receiver = input.at("receiver").is_null()
                                  ? std::nullopt
                                  : std::optional(input.at("receiver").get<std::string>());
        const auto before = Json{
            {"hacker", hacker}, {"receiver", receiver ? Json(*receiver) : Json(nullptr)}, {"body", body}};
        try {
            results.push_back(name(evaluateTraceUserMission(content, hacker, receiver, body)));
        } catch (const ScriptError &error) {
            throw std::runtime_error("Trace-user vector " + std::to_string(index) +
                                     " failed with script category " +
                                     std::to_string(static_cast<int>(error.reason)));
        }
        require(before == Json{{"hacker", hacker},
                               {"receiver", receiver ? Json(*receiver) : Json(nullptr)},
                               {"body", body}},
                "Trace-user query changed its input");
    }
    std::cout << results.dump() << '\n';
}
void replacements(const IcuData &data, const fs::path &base, const fs::path &root) {
    const auto load = [&](std::string_view which) { return ContentSet::load({base, root / which}, &data); };
    const auto call = [&](const ContentSet &content) {
        return evaluateTraceUserMission(content, "trace-user-private-marker", {}, "unknown");
    };
    const auto custom = load("custom");
    require(call(custom) == TraceUserMissionOutcome::Completed,
            "Replacement did not control unknown receiver policy");
    const auto fresh = load("fresh");
    require(call(fresh) == TraceUserMissionOutcome::ReceiverOnly &&
                call(fresh) == TraceUserMissionOutcome::ReceiverOnly,
            "Trace-user query retained a prior VM");
    for (const auto which :
         {"feature", "schema", "signature", "extra-export", "no-gameplay", "result", "return", "forbidden",
          "module", "load-call", "host-utf8", "host-nul", "host-large", "host-name"})
        rejects([&] {
            const auto content = load(which);
            call(content);
        });
    for (const auto &[which, category] :
         std::array{std::pair{"error", ScriptFailure::Runtime},
                    std::pair{"budget", ScriptFailure::Instructions}, std::pair{"heap", ScriptFailure::Heap}})
        rejects(
            [&] {
                const auto content = load(which);
                call(content);
            },
            category);
    const auto content = ContentSet::load({base}, &data);
    auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { evaluateTraceUserMission(content, "Hacker", {}, "trace-user-private-marker", cancelled); },
            ScriptFailure::Cancelled);
    for (const auto &hacker : {std::string{}, std::string(64, 'x'), std::string(1, char(255)),
                               std::string("x\0trace-user-private-marker", 27)})
        rejects([&] { evaluateTraceUserMission(content, hacker, {}, "unknown"); });
    for (const auto &receiver :
         {std::string(64, 'x'), std::string(1, char(255)), std::string("x\0trace-user-private-marker", 27)})
        rejects([&] { evaluateTraceUserMission(content, "Hacker", receiver, "unknown"); });
    for (const auto &body : {std::string(32769, 'x'), std::string(1, char(255)),
                             std::string("x\0trace-user-private-marker", 27)})
        rejects([&] { evaluateTraceUserMission(content, "Hacker", {}, body); });
    require(evaluateTraceUserMission(content, "Hacker", {}, "hAcKeR") == TraceUserMissionOutcome::Completed,
            "Discarded query changed a later invocation");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5)
            return 2;
        const IcuData data{fs::path(argv[1])};
        const fs::path base(argv[2]), root(argv[3]);
        if (fs::path(argv[4]) == "vectors") {
            const auto content = ContentSet::load({base}, &data);
            vectors(content, root);
        } else
            replacements(data, base, root);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
