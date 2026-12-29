// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/computer_activity.h"
#include "game/plot.h"
#include "game/session_state.h"
#include <algorithm>
#include <nlohmann/json.hpp>

namespace ComputerActivityFixture {
using namespace HackerElite;
using Json = nlohmann::json;

// A null name denotes a location without a computer. Its optional third field names a modem target.
inline SessionState world(const Json &input) {
    SessionState state;
    state.date = input.at("date").get<std::uint32_t>();
    state.randomSeed = input.at("seed").get<std::uint32_t>();
    state.companyWorld.emplace();
    if (input.contains("dialed")) {
        state.connected = true;
        state.route = {"127.0.0.1", input.at("dialed").get<std::string>()};
        state.worldSchedule.emplace();
    }
    for (const auto &row : input.at("hosts")) {
        const auto address = row.at(0).get<std::string>();
        if (row.at(1).is_null()) {
            auto &location = state.hosts.emplace_back(SessionHost{address, {}, {}, {}, 0, false, {}});
            if (row.size() > 2) location.lanDialUp = LanDialUp{row.at(2).get<std::string>(), 1};
            continue;
        }
        FileBank files(row.at(3).get<std::size_t>());
        if (!row.at(4).is_null() && !files.insert({row.at(4).get<std::string>(), 1, 1}))
            throw std::runtime_error("Cannot prepare activity fixture file");
        state.hosts.push_back({address, {}, {}, {}, 0, true, std::move(files)});
        auto &computer = state.companyWorld->computers.emplace_back();
        computer.address = address;
        computer.name = row.at(1).get<std::string>();
        computer.running = row.at(2).get<bool>();
        if (row.size() == 5 || row.at(5).get<bool>()) computer.logs.emplace();
        if (row.size() > 6) {
            computer.security.type = 2;
            state.hosts.back().targetable = true;
            computer.revelationVersion = 2.0f;
            computer.revelationDate = row.at(6).get<std::uint32_t>();
            if (!state.plotInfections) state.plotInfections.emplace();
            state.plotInfections->push_back(address);
        }
    }
    return state;
}

inline std::string sweep(const ContentSet &content, const std::string &source) {
    const auto input = Json::parse(source);
    auto state = world(input);
    const auto before = state;
    bool accepted = true;
    try {
        const ComputerActivityContext context{
            .disconnect = [](SessionState &candidate) {
                const auto address = candidate.computerAddressAt(candidate.route.back());
                auto &computers = candidate.companyWorld->computers;
                const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
                if (computer == computers.end() || !computer->logs || computer->running)
                    throw std::runtime_error("Expected a stopped endpoint with a log bank");
                computer->logs->append({candidate.date, candidate.route.front(), " ", 3, 0, {"Fixture disconnect", {}, {}}});
                candidate.route.pop_back();
                candidate.connected = false;
            },
            .security = [] { return PlotTransmissionContext{}; },
        };
        prepareComputerActivity(content, state, state.randomSeed, {}, context).apply(state);
    } catch (const ScriptError &) {
        accepted = false;
    }
    auto rows = Json::array();
    for (const auto &computer : state.companyWorld->computers) {
        const auto &bank = *state.findHost(computer.address)->files;
        auto files = Json::array();
        for (std::size_t i = 0; i < bank.entries().size(); ++i) {
            if (const auto &file = bank.entries()[i]) {
                files.push_back({file->data.title, file->data.type, file->data.size,
                                 bank.memoryIndex(static_cast<std::int32_t>(i)), file->data.encrypted,
                                 file->data.compressed, file->data.version, file->data.softwareType});
            }
        }
        auto logs = Json::array();
        if (computer.logs) {
            for (const auto &pair : computer.logs->entries()) {
                const auto &log = pair.visible.value();
                logs.push_back({log.date, log.source, log.owner, log.type, log.suspicious,
                                log.data[0].value_or(""), pair.original == pair.visible});
            }
        }
        rows.push_back({computer.address, computer.running, bank.memory().size(), bank.nextId(), files, logs});
    }
    auto result = Json::array({accepted, state.sameWorld(before), std::get<std::uint32_t>(state.randomSeed.value()), rows});
    if (input.contains("dialed")) result.push_back(state.connected ? state.route.back() : std::string{});
    return result.dump();
}
} // namespace ComputerActivityFixture
