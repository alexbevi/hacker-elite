// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/account_change_mission.h"
#include "scripts/program.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::optional<ScriptFailure> failure = {}) {
    try { operation(); }
    catch (const ScriptError &error) {
        require(!failure || error.reason == *failure, "Wrong account-change failure category");
        require(std::string_view(error.what()).find("account-change-private-marker") == std::string_view::npos,
                "Account-change failure disclosed private text"); return;
    } catch (const std::exception &error) {
        require(!failure, "Account-change failure lost its category");
        require(std::string_view(error.what()).find("account-change-private-marker") == std::string_view::npos,
                "Account-change failure disclosed private text"); return;
    }
    throw std::runtime_error("Expected account-change rejection");
}
auto values(const Json &input) -> std::optional<AccountChangeMissionValues> {
    if (input.is_null()) return {};
    std::vector<AccessLogPair> logs;
    for (const auto &item : input.at("logs")) {
        if (item.is_null()) { logs.push_back({}); continue; }
        AccessLog log{17, "ignored source", "ignored actor", item.at("type").get<std::int32_t>(), -7};
        for (std::size_t i = 0; i < 3; ++i) if (!item.at("data")[i].is_null())
            log.data[i] = item.at("data")[i].get<std::string>();
        auto visible = log;
        if (item.contains("visible_data")) for (std::size_t i = 0; i < 3; ++i)
            visible.data[i] = item.at("visible_data")[i].is_null() ? std::nullopt :
                std::optional(item.at("visible_data")[i].get<std::string>());
        logs.push_back({item.value("visible", false) ? std::optional(visible) : std::nullopt, log});
    }
    return AccountChangeMissionValues{input.at("balance").get<std::int32_t>(), AccessLogBank::restore(std::move(logs))};
}
std::string_view name(AccountChangeMissionOutcome value) {
    switch (value) {
    case AccountChangeMissionOutcome::Completed: return "completed";
    case AccountChangeMissionOutcome::NotTransferred: return "not-transferred";
    case AccountChangeMissionOutcome::IncorrectAmount: return "incorrect-amount";
    case AccountChangeMissionOutcome::Unsupported: return "unsupported";
    }
    throw std::runtime_error("Unknown account-change result");
}
void vectors(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "vectors.json") >> cases;
    Json results = Json::array();
    for (const auto &input : cases) {
        const AccountChangeObjective objective{{input.at("from").get<std::string>(), input.at("from_no").get<std::int32_t>()},
            {input.at("to").get<std::string>(), input.at("to_no").get<std::int32_t>()}, input.at("amount").get<std::int32_t>(),
            input.at("source_start").get<std::int32_t>(), input.at("destination_start").get<std::int32_t>()};
        const auto source = values(input.at("source")), destination = values(input.at("destination"));
        const auto beforeSource = source, beforeDestination = destination;
        results.push_back(name(evaluateAccountChangeMission(content, objective, source, destination)));
        require(source == beforeSource && destination == beforeDestination, "Query changed financial evidence or balances");
    }
    std::cout << results.dump() << '\n';
}
void replacements(const IcuData &data, const fs::path &base, const fs::path &root) {
    const AccountChangeObjective objective{{"1.2.3.4", 12}, {"5.6.7.8", -34}, 300, 1000, 200};
    const std::optional<AccountChangeMissionValues> source{{1000, {}}}, destination{{200, {}}};
    const auto selected = [&](const char *folder) { return ContentSet::load({base, root / folder}, &data); };
    const auto custom = selected("custom");
    for (unsigned i = 0; i < 3; ++i)
        require(evaluateAccountChangeMission(custom, objective, source, destination) == AccountChangeMissionOutcome::Completed,
                "Custom query fell back or retained VM state");
    require(evaluateAccountChangeMission(custom, objective, {}, {}) == AccountChangeMissionOutcome::Completed,
            "C++ imposed the default missing-fact policy on a replacement");
    const std::optional<AccountChangeMissionValues> observed{{-7, AccessLogBank::restore({{std::nullopt,
        AccessLog{17, "ignored", "ignored", 6, 0, {"counterpart", std::nullopt, "é"}}}})}};
    const auto observations = selected("observations");
    require(evaluateAccountChangeMission(observations, objective, observed, destination) == AccountChangeMissionOutcome::IncorrectAmount,
            "Custom query lost nullable original fields or byte observations");
    for (const auto folder : {"feature", "schema", "signature", "extra-export"})
        rejects([&] { const auto content = selected(folder); evaluateAccountChangeMission(content, objective, source, destination); });
    const std::optional<AccountChangeMissionValues> sparse{{1000, AccessLogBank::restore({{},
        {std::nullopt, AccessLog{17, "ignored source", "ignored actor", 6}}})}};
    for (const auto folder : {"module", "side", "index", "hole", "field", "null-data", "unknown-balance", "load-host", "result", "return"})
        rejects([&] {
            const auto content = selected(folder);
            evaluateAccountChangeMission(content, objective, std::string_view(folder) == "unknown-balance" ? std::nullopt : sparse, destination);
        });
    rejects([&] { const auto content = selected("budget"); evaluateAccountChangeMission(content, objective, source, destination); }, ScriptFailure::Instructions);
    const auto native = ContentSet::load({base}, &data);
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { evaluateAccountChangeMission(native, objective, source, destination, cancellation); }, ScriptFailure::Cancelled);
    require(evaluateAccountChangeMission(native, objective, source, destination) == AccountChangeMissionOutcome::NotTransferred,
            "Discarded query changed a later invocation");
    auto invalid = objective; invalid.destination = invalid.source;
    rejects([&] { evaluateAccountChangeMission(native, invalid, source, destination); });
    invalid = objective; invalid.source.bank = std::string("bank\0private", 12);
    rejects([&] { evaluateAccountChangeMission(native, invalid, source, destination); });
    invalid.source.bank = std::string(1, char(255));
    rejects([&] { evaluateAccountChangeMission(native, invalid, source, destination); });
    std::cout << "Account-change replacements, fresh VM, invalid facts, cancellation and safe failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5) return 2;
        const IcuData data{fs::path(argv[1])}; const fs::path base(argv[2]), root(argv[3]);
        const auto content = ContentSet::load({base}, &data);
        if (fs::path(argv[4]) == "vectors") vectors(content, root);
        else replacements(data, base, root);
        return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
