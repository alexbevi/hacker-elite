// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/computer_activity.h"
#include "game/session_state.h"
#include <nlohmann/json.hpp>

namespace ComputerActivityFixture {
using namespace HackerElite;
using Json = nlohmann::json;

// Rows are supplied by the scenario in insertion order. A null name is a location without a computer.
inline SessionState world(const Json &input) {
    SessionState state;
    state.date = input.at("date").get<std::uint32_t>();
    state.randomSeed = input.at("seed").get<std::uint32_t>();
    state.companyWorld.emplace();
    for (const auto &row : input.at("hosts")) {
        const auto address = row.at(0).get<std::string>();
        if (row.at(1).is_null()) {
            state.hosts.push_back({address, {}, {}, {}, 0, false, {}});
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
            computer.revelationVersion = 2.0f;
            computer.revelationDate = row.at(6).get<std::uint32_t>();
            if (!state.plotInfections) state.plotInfections.emplace();
            state.plotInfections->push_back(address);
        }
    }
    return state;
}

inline std::string sweep(const ContentSet &content, const std::string &source) {
    auto state = world(Json::parse(source));
    const auto before = state;
    bool accepted = true;
    try {
        applyComputerActivity(content, state);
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
    return Json::array({accepted, state.sameWorld(before), std::get<std::uint32_t>(state.randomSeed.value()), rows}).dump();
}
} // namespace ComputerActivityFixture
