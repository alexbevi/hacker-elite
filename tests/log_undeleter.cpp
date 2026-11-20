// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_undeleter.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
std::string scenario = "native vectors";
void require(bool value, std::string_view why) {
    if (!value)
        throw std::runtime_error(std::string(why));
}
template <class F> void rejects(F action, std::source_location at = std::source_location::current()) {
    try {
        action();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("log-undeleter-private-marker") == std::string_view::npos,
                "Provider error leaked private text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
std::optional<AccessLog> log(const Json &value) {
    if (value.is_null())
        return {};
    AccessLog result{value.at("date").get<std::uint32_t>(),      value.at("source").get<std::string>(),
                     value.at("owner").get<std::string>(),       value.at("type").get<std::int32_t>(),
                     value.at("suspicious").get<std::int32_t>(), {}};
    for (unsigned i = 0; i < 3; ++i)
        if (!value.at("data").at(i).is_null())
            result.data[i] = value.at("data").at(i).get<std::string>();
    return result;
}
AccessLogBank bank(const Json &value) {
    std::vector<AccessLogPair> entries;
    for (const auto &pair : value)
        entries.push_back({log(pair.at(0)), log(pair.at(1))});
    return AccessLogBank::restore(std::move(entries));
}
LogRecoveryWork work(const Json &value) {
    return {LogRecoveryPhase(value.at(0).get<int>()), value.at(1).get<std::int32_t>(),
            value.at(2).get<std::int32_t>(), value.at(3).get<std::int32_t>()};
}
void run(const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    Json vectors;
    std::ifstream(root / "vectors.json") >> vectors;
    std::size_t count = 0;
    for (const auto &v : vectors) {
        LogUndeleterRule rule(content);
        const auto before = bank(v.at("bank"));
        const auto state = work(v.at("work"));
        const auto version = v.at("version").get<float>();
        const auto value = v.at("value").get<std::int32_t>();
        auto result = LogRecoveryResult{before, state, LogRecoveryOutcome::Unchanged};
        if (v.at("operation") == "target") {
            const auto admitted = rule.target(before, state, version, value);
            result.work = admitted.work;
            result.outcome = admitted.outcome;
        } else
            result = rule.advance(before, state, version, value, v.at("connected").get<bool>());
        const auto &expected = v.at("expected");
        require(result.bank == bank(expected.at("bank")) && result.work == work(expected.at("work")) &&
                    int(result.outcome) == expected.at("outcome"),
                "Native recovery oracle differs at vector " + std::to_string(count));
        const auto restored = expected.at("restored").is_null()
                                  ? std::optional<std::int32_t>{}
                                  : std::optional{expected.at("restored").get<std::int32_t>()};
        require(result.restoredSlot == restored,
                "Recovery descriptor differs at vector " + std::to_string(count));
        require(result.samples.size() <= 3,
                "Default recovery expanded a batched allocation into per-unit samples");
        if (!result.samples.empty())
            require(result.samples.back().work == result.work, "Last sample lost final work");
        if (restored)
            require(std::ranges::any_of(
                        result.samples,
                        [](const auto &sample) { return sample.outcome == LogRecoveryOutcome::Restored; }),
                    "Batched recovery lost the completed sample");
        require(before == bank(v.at("bank")), "Recovery changed its input evidence");
        ++count;
    }
    Json baseline;
    std::ifstream(root / "baseline.json") >> baseline;
    const auto before = bank(baseline);
    scenario = "chunked work";
    LogUndeleterRule chunked(content), batched(content);
    auto state = chunked.target(before, {}, 1, 0).work;
    auto candidate = before;
    for (int i = 0; i < 62; ++i) {
        const auto next = chunked.advance(candidate, state, 1, 1, true);
        candidate = next.bank;
        state = next.work;
    }
    const auto complete = batched.advance(before, batched.target(before, {}, 1, 0).work, 1, 62, true);
    require(candidate == complete.bank && state == complete.work,
            "CPU allocation changed recovered evidence");
    scenario = "declaration rejection";
    for (const auto name : {"feature", "schema", "signature", "extra-export"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / name}, &icu);
            LogUndeleterRule rule(selected);
        });
    for (const auto name : {"module-host", "missing", "duplicate", "invalid-phase", "invalid-slot",
                            "invalid-counter", "invalid-outcome", "late-error", "target-restore",
                            "restore-twice", "caught-restore-twice", "forged-restored", "retarget",
                            "post-publish", "sample-overflow", "budget", "heap", "wrong-result"}) {
        scenario = name;
        const auto selected = ContentSet::load({base, root / name}, &icu);
        LogUndeleterRule rule(selected);
        if (std::string_view(name) == "target-restore")
            rejects([&] { rule.target(before, {}, 1, 0); });
        else
            rejects([&] { rule.advance(before, {LogRecoveryPhase::Recovering, 0, 60, 59}, 1, 1, true); });
        require(!rule.checkActive(), "Failed recovery rule remained active");
        rejects([&] { rule.target(before, {}, 1, 0); });
        require(before == bank(baseline), "Failed recovery modified original evidence");
    }
    {
        scenario = "custom";
        const auto selected = ContentSet::load({base, root / "custom"}, &icu);
        LogUndeleterRule rule(selected);
        const auto admitted = rule.target(before, {}, 1, 0);
        require(admitted.work.required == 2 && admitted.outcome == LogRecoveryOutcome::Admitted,
                "Custom recovery admission fell back to 60");
        const auto result = rule.advance(before, admitted.work, 1, 3, true);
        require(result.restoredSlot == 0 && result.bank.entries()[0].visible == before.entries()[0].original,
                "Custom recovery did not restore captured original");
        require(result.bank.entries()[1] == before.entries()[1] &&
                    result.bank.entries()[0].original == before.entries()[0].original,
                "Custom recovery altered another pair or original");
    }
    {
        scenario = "suppress";
        const auto selected = ContentSet::load({base, root / "suppress"}, &icu);
        LogUndeleterRule rule(selected);
        const auto result =
            rule.advance(before, {LogRecoveryPhase::Recovering, 0, 60, 59}, 1, INT32_MAX, true);
        require(result.bank == before && !result.restoredSlot && result.work.completed == 59,
                "C++ inferred native recovery after custom suppression");
    }
    {
        scenario = "fresh";
        const auto selected = ContentSet::load({base, root / "fresh"}, &icu);
        LogUndeleterRule rule(selected);
        require(rule.target(before, {}, 1, 0).work.required == 1 &&
                    rule.target(before, {}, 1, 0).work.required == 1,
                "Recovery retained VM locals between calls");
    }
    scenario = "caller validation";
    LogUndeleterRule rule(content);
    rejects([&] { rule.advance(before, {}, 1, -1, true); });
    rejects([&] { rule.target(before, {LogRecoveryPhase::Target, 4096}, 1, 0); });
    rejects([&] { rule.target(before, {}, std::numeric_limits<float>::infinity(), 0); });
    require(rule.checkActive(), "Caller validation poisoned recovery rule");
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    LogUndeleterRule stopping(content, cancelled);
    cancelled->store(true);
    rejects([&] { stopping.target(before, {}, 1, 0); });
    require(!stopping.checkActive(), "Cancelled recovery rule remained active");
    std::cout
        << count
        << " independent recovery vectors, selected replacements, atomic failure and cancellation passed\n";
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
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << scenario << ": " << why.what() << '\n';
        return 1;
    }
}
