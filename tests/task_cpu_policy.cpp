// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/task_cpu_policy.h"
#include <nlohmann/json.hpp>
#include <bit>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
using namespace HackerElite;
constexpr std::string_view cpuPolicyTarget = "hacker-elite:tasks.cpu-policy";
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template <class F> void rejects(F operation, std::string_view expected = {}) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos, "Unexpected CPU policy error");
        return;
    }
    throw std::runtime_error("Expected CPU policy rejection");
}
std::uint64_t hex(const Json &value) { return std::stoull(value.get<std::string>(), nullptr, 16); }
double number(const Json &value) { return std::bit_cast<double>(hex(value)); }
void equal(double value, const Json &expected) {
    require(std::bit_cast<std::uint64_t>(value) == hex(expected), "CPU result differs from exact rational reference");
}
std::vector<TaskCpuState> evaluate(TaskCpuPolicy &rule, const std::vector<TaskCpuState> &input, const Json &record) {
    const auto event = record.at("event").get<std::string>();
    const auto index = record.at("index").get<std::size_t>();
    if (event == "add") return rule.add(input);
    if (event == "remove") return rule.remove(input, index);
    return rule.change(input, index, event == "increase" ? TaskPriorityChange::Increase : TaskPriorityChange::Decrease);
}
void run(const fs::path &dataPath, const fs::path &base, const fs::path &root, const fs::path &example) {
    const IcuData data(dataPath);
    const auto content = ContentSet::load({base}, &data);
    TaskCpuPolicy rule(content, cpuPolicyTarget);
    std::ifstream stream(root / "reference.json");
    const auto reference = Json::parse(stream);
    for (const auto &record : reference.at("allocations")) {
        std::vector<TaskCpuState> input;
        for (const auto &value : record.at("priorities")) input.push_back({number(value), std::ldexp(double(input.size() + 1), -10)});
        const auto original = input;
        const auto result = evaluate(rule, input, record);
        require(input == original && result.size() == record.at("expected").size(), "Allocation mutated input or changed cardinality");
        for (std::size_t i = 0; i < result.size(); ++i) {
            equal(result[i].priority, record.at("expected")[i]);
            auto source = i;
            if (record.at("event") == "remove" && source >= record.at("index").get<std::size_t>()) ++source;
            require(result[i].accumulator == (source < original.size() ? original[source].accumulator : 0.0),
                    "Allocation changed or reordered accumulated work");
        }
    }
    for (const auto &record : reference.at("cycles")) {
        const TaskCpuState input{number(record.at("priority")), number(record.at("accumulator"))};
        const auto result = rule.work(record.at("work").get<std::int32_t>(), input);
        equal(result.accumulated, record.at("stored"));
        equal(result.remainder, record.at("remainder"));
        require(result.units == record.at("units").get<std::int32_t>(), "Lua work count or strict comparison changed");
    }
    const std::vector<TaskCpuState> pair{{0.7, 0.25}, {0.3, 0.75}};
    const auto increased = rule.change(pair, 0, TaskPriorityChange::Increase);
    require(increased[0].priority + increased[1].priority > 1.0, "CPU allocation was silently normalized");
    require(rule.remove(std::vector<TaskCpuState>{{1.0, 0.25}}, 0).empty(), "Removing last task divided by zero");
    const auto maximum = rule.work(0, {0.0, double(INT32_MAX)});
    require(maximum.units == INT32_MAX && maximum.remainder == 0.0, "Signed-32 work boundary changed");
    TaskCpuPolicy overflow(content, cpuPolicyTarget);
    rejects([&] { overflow.work(INT32_MAX, {1.0, 1.0}); }, "hacker-elite:tasks.cpu-policy");
    require(!overflow.checkActive() && rule.checkActive(), "Invalid count wrapped or poisoned another owner");
    for (unsigned speed = 0; speed <= 4; ++speed) {
        for (const std::uint32_t elapsed : {0u, 99u, 100u, 5000u, UINT32_MAX}) {
            const auto cycle = rule.cycle(95, elapsed, speed);
            const bool due = speed > 0 && elapsed >= 100;
            require(cycle.due == due && cycle.budget == (due ? 9 : 0), "CPU cadence, pause, rate or speed scaling changed");
        }
    }
    const auto zeroBudget = rule.cycle(1, 100, 1), maximumBudget = rule.cycle(INT32_MAX, UINT32_MAX, 4);
    require(zeroBudget.due && zeroBudget.budget == 0 && maximumBudget.budget == INT32_MAX / 10, "Due zero-work cycle or integer division changed");

    std::vector<TaskCpuState> many(TaskCpuPolicy::maxTasks - 1, {1.0 / (TaskCpuPolicy::maxTasks - 1), 0.5});
    const auto full = rule.add(many);
    require(full.size() == TaskCpuPolicy::maxTasks, "Maximum-size default allocation exhausted its contract");
    const auto adjusted = rule.change(full, 0, TaskPriorityChange::Decrease);
    require(adjusted.size() == full.size() && rule.remove(adjusted, adjusted.size() - 1).size() == many.size(), "Maximum-size change/removal failed");
    rejects([&] { rule.add(full); }, "count limit");
    rejects([&] { rule.remove({}, 0); });
    rejects([&] { rule.change(pair, 2, TaskPriorityChange::Increase); });
    rejects([&] { rule.change(pair, 0, static_cast<TaskPriorityChange>(99)); });
    rejects([&] { rule.work(-1, {0.5, 0.0}); });
    rejects([&] { rule.cycle(-1, 100, 1); });
    rejects([&] { rule.cycle(95, 100, 5); });
    for (const auto bad : {TaskCpuState{-0.1, 0}, {1.1, 0}, {0.5, -0.1}, {0.5, 2147483648.0},
                           {std::numeric_limits<double>::quiet_NaN(), 0}, {0.5, std::numeric_limits<double>::infinity()}}) {
        rejects([&] { rule.work(1, bad); });
        rejects([&] { rule.add(std::span(&bad, 1)); });
    }
    require(rule.checkActive() && rule.work(1, {1.0, 0.0}).units == 0, "Bad caller input poisoned the policy");
    const auto translated = ContentSet::load({base, root / "translation"}, &data);
    require(translated.sha256() == content.sha256() &&
            translated.catalogs().lookup("en", "hacker-elite:hud.cpu.title").message.text == "Localized CPU", "Translation fixture changed gameplay identity");
    TaskCpuPolicy localized(translated, cpuPolicyTarget);
    require(localized.change(pair, 0, TaskPriorityChange::Increase) == increased, "Translation changed allocation");

    const auto custom = ContentSet::load({base, example}, &data);
    TaskCpuPolicy replacement(custom, cpuPolicyTarget);
    const auto first = replacement.add({});
    const auto second = replacement.add(first);
    require(replacement.provider() == "org.example.cpu-policy:cpu" && second[0].priority == 0.0 && second[1].priority == 1.0,
            "Custom newest-task allocation was bypassed");
    require(replacement.change(second, 0, TaskPriorityChange::Increase) == second, "Custom change fell back to default");
    const auto customWork = replacement.work(3, {0.5, 0.25});
    require(customWork.units == 6 && customWork.accumulated == 0.0 && customWork.remainder == 0.0, "Custom work policy was bypassed");
    const auto customCycle = replacement.cycle(95, 5, 1);
    require(customCycle.due && customCycle.budget == 19 && !replacement.cycle(95, 4, 1).due, "Custom cadence/rate was bypassed");
    std::unique_ptr<TaskCpuPolicy> retained;
    { const auto temporary = ContentSet::load({base, example}, &data); retained = std::make_unique<TaskCpuPolicy>(temporary, cpuPolicyTarget); }
    require(retained->work(3, {0.5, 0.25}).units == 6, "Numeric callbacks borrowed a destroyed selection");

    for (const auto variant : {"partial", "missing", "duplicate", "index", "negative", "large", "integer", "nan", "wrong-result", "no-return",
                              "wrong-phase", "invalid-handle", "wrong-handle-type", "integer-range", "arithmetic", "arena", "host-budget", "instructions"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        TaskCpuPolicy broken(selected, cpuPolicyTarget);
        const auto before = pair;
        rejects([&] { broken.change(pair, 0, TaskPriorityChange::Increase); }, "org.example.flow:cpu");
        require(!broken.checkActive() && pair == before, "Failed allocation published partial output or stayed active");
        rejects([&] { broken.work(1, {0.5, 0.25}); }, "inactive");
    }
    for (const auto variant : {"work-partial", "work-missing", "work-duplicate", "work-negative", "work-large", "work-fraction",
                              "work-phase", "work-remainder", "stale"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        TaskCpuPolicy broken(selected, cpuPolicyTarget);
        require(broken.change(pair, 0, TaskPriorityChange::Increase) == pair, "Work-error fixture failed allocation");
        rejects([&] { broken.work(3, {0.5, 0.25}); }, "org.example.flow:cpu");
        require(!broken.checkActive(), "Failed work context retried or fell back");
        rejects([&] { broken.add({}); }, "inactive");
    }
    for (const auto variant : {"module", "module-host", "feature", "signature", "schema", "requires"}) {
        rejects([&] { const auto selected = ContentSet::load({base, root / variant}, &data); TaskCpuPolicy invalid(selected, cpuPolicyTarget); });
    }
    for (const auto variant : {"cycle-missing", "cycle-budget", "cycle-range", "cycle-large", "cycle-duplicate", "cycle-phase", "cycle-result"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        TaskCpuPolicy broken(selected, cpuPolicyTarget);
        rejects([&] { broken.cycle(95, 100, 1); }, "org.example.flow:cpu");
        require(!broken.checkActive(), "Failed cycle candidate stayed active");
        rejects([&] { broken.add({}); }, "inactive");
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    TaskCpuPolicy cancelled(content, cpuPolicyTarget, token);
    const auto accepted = cancelled.add({});
    token->store(true);
    rejects([&] { cancelled.work(1, accepted.front()); }, "inactive");
    token->store(false);
    require(!cancelled.checkActive(), "Cleared cancellation revived numeric/CPU context");
    rejects([&] { cancelled.add({}); }, "inactive");
    token->store(true);
    rejects([&] { TaskCpuPolicy invalid(content, cpuPolicyTarget, token); });
    std::cout << "Selected Lua CPU cadence/allocation/work, rational rounding, custom policy, numeric lifetime, failure and cancellation contracts passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
