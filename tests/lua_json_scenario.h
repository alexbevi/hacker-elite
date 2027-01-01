// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "resources/detail.h"
#include "scripts/program.h"
#include <nlohmann/json.hpp>

namespace HackerElite::Test {
inline void checkJsonScenario(const std::filesystem::path &path, const nlohmann::json &results,
                              ScriptLimits limits = {}) {
    const auto source = Detail::readFile(path, maxScriptSourceBytes);
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    const auto pointer = [](const ScriptValue &path) {
        return nlohmann::json::json_pointer(std::get<std::string>(path));
    };
    ScriptProgram scenario(std::string(source.begin(), source.end()), path.filename().string(), {
        {"size", {String}, Integer, [&](Args args) { return std::int64_t(results.at(pointer(args[0])).size()); }},
        {"exists", {String}, Boolean, [&](Args args) { return results.contains(pointer(args[0])); }},
        {"equal", {String, String}, Boolean, [&](Args args) {
            return results.at(pointer(args[0])) == results.at(pointer(args[1]));
        }},
        {"value", {String}, String, [&](Args args) -> ScriptValue {
            const auto &value = results.at(pointer(args[0]));
            if (!value.is_primitive()) throw std::runtime_error("Expected a scalar scenario result");
            return value.is_string() ? value.get<std::string>() : value.dump();
        }},
    }, limits);
    scenario.invoke("run");
}
}
