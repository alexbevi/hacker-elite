// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace HackerElite {

// Bump when Lua/numeric patches, binding semantics or the exposed VM surface change.
inline constexpr std::string_view scriptRuntimeContract = "org.hackerelite.lua-5.5.1.v105";
inline constexpr std::size_t maxScriptSourceBytes = 1024 * 1024;
enum class ScriptKind { Nil, Boolean, Integer, Number, String };
inline constexpr std::array<std::string_view, 5> scriptKindNames{"nil", "boolean", "integer", "number", "string"};

inline std::optional<ScriptKind> scriptKind(std::string_view name) {
    for (std::size_t i = 0; i < scriptKindNames.size(); ++i)
        if (name == scriptKindNames[i]) return static_cast<ScriptKind>(i);
    return {};
}

inline bool scriptIdentifier(std::string_view name) {
    const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
    if (name.empty() || name.size() > 64 || !letter(name.front())) return false;
    for (const auto c : name) if (!letter(c) && !(c >= '0' && c <= '9')) return false;
    return true;
}

struct ScriptLimits {
    std::size_t heapBytes = 8 * 1024 * 1024;
    std::uint64_t instructions = 100000;
    unsigned hostCalls = 256;
    constexpr bool valid() const {
        return heapBytes >= 256 * 1024 && heapBytes <= 64 * 1024 * 1024
            && instructions && instructions <= 10000000 && hostCalls && hostCalls <= 65536;
    }
};

} // namespace HackerElite
