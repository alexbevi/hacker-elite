// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/log_deleter.h"
#include <nlohmann/json.hpp>

namespace LogDeleterFixture {
using namespace HackerElite;
using Json = nlohmann::json;

inline std::optional<AccessLog> log(const Json &value) {
    if (value.is_null()) return {};
    AccessLog result{value.at("date").get<std::uint32_t>(),value.at("source").get<std::string>(),value.at("owner").get<std::string>(),
        value.at("type").get<std::int32_t>(),value.at("suspicious").get<std::int32_t>(),{}};
    for (unsigned i=0;i<3;++i) if (!value.at("data").at(i).is_null()) result.data[i]=value.at("data").at(i).get<std::string>();
    return result;
}
inline AccessLogBank bank(const Json &value) {
    std::vector<AccessLogPair> entries;
    for (const auto &pair:value) entries.push_back({log(pair.at(0)),log(pair.at(1))});
    return AccessLogBank::restore(std::move(entries));
}
inline LogDeletionWork work(const Json &value) {
    return {LogDeletionPhase(value.at(0).get<int>()),value.at(1).get<std::int32_t>(),value.at(2).get<std::int32_t>(),
        value.at(3).get<std::int32_t>(),value.at(4).get<std::int32_t>(),value.at(5).get<std::int32_t>()};
}

inline LogDeletionResult evaluate(const ContentSet &content, const AccessLogBank &before, const Json &input) {
    LogDeleterRule rule(content);
    const auto state = work(input.at("work"));
    const auto version = input.at("version").get<float>();
    const auto value = input.at("value").get<std::int32_t>();
    if (input.at("operation") == "target") {
        const auto admitted = rule.target(before, state, version, value);
        return {before, admitted.work, 0, admitted.outcome, {}};
    }
    return rule.advance(before, state, version, value, input.at("connected").get<bool>(),
                        input.at("seed").get<std::uint32_t>(), input.at("locations").get<std::vector<std::string>>());
}

inline std::string gameplayResult(const LogDeletionResult &result) {
    const auto &state = result.work;
    const Json fields = {static_cast<int>(state.phase), state.slot, state.cursor, state.required,
                         state.completed, state.shiftWork};
    auto edits = Json::array();
    for (const auto &edit : result.edits)
        edits.push_back({static_cast<int>(edit.kind), edit.slot, edit.source});
    return Json::array({fields, static_cast<int>(result.outcome), edits}).dump();
}
}
