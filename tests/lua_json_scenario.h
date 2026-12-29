// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "resources/detail.h"
#include "scripts/program.h"
#include <nlohmann/json.hpp>

namespace HackerElite::Test {
inline void checkJsonScenario(const std::filesystem::path &path, const nlohmann::json &results) {
    const auto source = Detail::readFile(path, maxScriptSourceBytes);
    using enum ScriptKind;
    ScriptProgram scenario(std::string(source.begin(), source.end()), path.filename().string(), {
        {"value", {String}, String, [&](auto args) -> ScriptValue {
            const auto &value = results.at(nlohmann::json::json_pointer(std::get<std::string>(args[0])));
            if (!value.is_primitive()) throw std::runtime_error("Expected a scalar scenario result");
            return value.is_string() ? value.get<std::string>() : value.dump();
        }},
    });
    scenario.invoke("run");
}
}
