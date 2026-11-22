// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/computer_activity.h"
#include "content/content_set.h"
#include "game/session_random.h"
#include "game/session_state.h"
#include "game/world_name_index.h"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.computer-activity";

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

std::int32_t integer(const ScriptValue &argument) {
    const auto value = std::get<std::int64_t>(argument);
    require(value >= INT32_MIN && value <= INT32_MAX, "Computer activity integer is out of range");
    return static_cast<std::int32_t>(value);
}

struct Update {
    SessionComputer &computer;
    SessionHost &host;
    std::optional<FileBank> files{};
    std::optional<AccessLogBank> logs{};
    bool fileRequested = false, logRequested = false;
};
}

void applyComputerActivity(const ContentSet &content, SessionState &state, ScriptCancellation cancellation) {
    require(state.companyWorld && state.date, "Computer activity requires a dated computer world");
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("computer-activity-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("update") &&
            exports.at("update").arguments == std::vector{Integer, Integer} && exports.at("update").result == Nil,
            "Computer activity requires stateless update(computers, locations) -> nil");

    std::map<std::string_view, SessionHost *, std::less<>> hosts;
    for (auto &host : state.hosts) hosts.emplace(host.address, &host);
    const auto locations = namePreorder(state.hosts.size(), [&](auto i) -> std::string_view { return state.hosts[i].address; });
    auto &computers = state.companyWorld->computers;
    const auto order = namePreorder(computers.size(), [&](auto i) -> std::string_view { return computers[i].name; });
    std::vector<Update> updates;
    updates.reserve(order.size());
    for (const auto i : order) updates.push_back({computers[i], *hosts.at(computers[i].address)});

    SessionRandom random(state.randomSeed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Computer activity cancelled");
        require(invoking, "Computer activity hosts require an active sweep");
    };
    const auto index = [&](const ScriptValue &value, std::size_t count) {
        active();
        const auto i = std::get<std::int64_t>(value);
        require(i > 0 && std::uint64_t(i) <= count, "Unknown computer activity index");
        return static_cast<std::size_t>(i - 1);
    };
    const auto entry = [&](const ScriptValue &value) -> Update & { return updates[index(value, updates.size())]; };
    try {
        auto rule = content.activate(target, {
            {"running", {Integer}, Boolean, [&](auto a) -> ScriptValue { return entry(a[0]).computer.running; }},
            {"has_files", {Integer}, Boolean, [&](auto a) -> ScriptValue {
                const auto &bank = entry(a[0]).host.files;
                return bank && std::ranges::any_of(bank->entries(), [](const auto &file) { return file.has_value(); });
            }},
            {"random", {Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active();
                return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
            {"add_file", {Integer, String, Integer}, Boolean, [&](auto a) -> ScriptValue {
                auto &update = entry(a[0]);
                require(update.computer.running && !std::exchange(update.fileRequested, true), "Invalid background file request");
                FileData data{std::get<std::string>(a[1]), 1, integer(a[2]), 0, 0, 1.0f, 0};
                require(data.size > 0, "Background file needs positive size");
                data.validate();
                if (!update.host.files || update.host.files->nextId() == std::numeric_limits<FileId>::max()) return false;
                auto bank = *update.host.files;
                if (!bank.insert(std::move(data))) return false;
                update.files.emplace(std::move(bank));
                return true;
            }},
            {"add_log", {Integer, Integer, String}, Boolean, [&](auto a) -> ScriptValue {
                auto &update = entry(a[0]);
                require(update.computer.running && !std::exchange(update.logRequested, true), "Invalid background log request");
                const auto &source = state.hosts[locations[index(a[1], locations.size())]].address;
                const auto caption = content.lookupOwnerDefaultText(target, std::get<std::string>(a[2]));
                if (!update.computer.logs || update.computer.logs->entries().size() == AccessLogBank::maxSlots) return false;
                update.logs = *update.computer.logs;
                update.logs->append({state.date, source, " ", 1, 0, {caption, {}, {}}});
                return true;
            }}}, cancellation);
        const std::array<ScriptValue, 2> arguments{std::int64_t(updates.size()), std::int64_t(locations.size())};
        invoking = true;
        (void)rule->invoke("update", arguments, cancellation);
        active();
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Computer activity failed: " + selected.provider);
    }
    for (auto &update : updates) {
        if (update.files) *update.host.files = std::move(*update.files);
        if (update.logs) *update.computer.logs = std::move(*update.logs);
    }
    state.randomSeed = random.state();
}
}
