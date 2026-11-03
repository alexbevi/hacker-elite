// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "scripts/program.h"
#include "content/json_detail.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace HackerElite::Probe {
inline std::vector<ScriptValue> scriptArguments(const std::filesystem::path &arguments) {
    const auto parsed = ContentDetail::parseJson(Detail::readFile(arguments, 1024 * 1024), Detail::pathString(arguments));
    if (!parsed.is_array() || parsed.size() > 16) throw std::runtime_error("Script arguments must be an array of at most 16 typed primitives");
    std::vector<ScriptValue> values;
    for (const auto &item : parsed) {
        if (!item.is_object() || item.size() != 2 || !item.contains("kind") || !item["kind"].is_string() || !item.contains("value"))
            throw std::runtime_error("Each argument needs kind and value fields");
        const auto kind = item["kind"].get<std::string>();
        const auto &input = item["value"];
        if (kind == "nil" && input.is_null()) values.emplace_back(std::monostate{});
        else if (kind == "boolean" && input.is_boolean()) values.emplace_back(input.get<bool>());
        else if (kind == "integer" && input.is_number_integer()) {
            if (input.is_number_unsigned() && input.get<std::uint64_t>() > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                throw std::runtime_error("Script integer exceeds signed 64-bit range");
            values.emplace_back(input.get<std::int64_t>());
        } else if (kind == "number" && input.is_number()) values.emplace_back(input.get<double>());
        else if (kind == "string" && input.is_string()) values.emplace_back(input.get<std::string>());
        else throw std::runtime_error("Script argument kind/value mismatch");
    }
    return values;
}

inline nlohmann::json scriptResult(const ScriptValue &result) {
    nlohmann::json output{{"kind", scriptKindNames[result.index()]}};
    std::visit([&](const auto &value) {
        if constexpr (std::is_same_v<std::decay_t<decltype(value)>, std::monostate>) output["value"] = nullptr;
        else output["value"] = value;
    }, result);
    return output;
}
} // namespace HackerElite::Probe
