// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"

namespace HackerElite::ViewObservation {
inline ScriptHostFunction field(std::string name, ScriptValue value) {
    const auto kind = static_cast<ScriptKind>(value.index());
    return {std::move(name), {}, kind, [value = std::move(value)](auto) { return value; }};
}

// Samples are borrowed for a single view invocation.
inline void addSamples(std::vector<ScriptHostFunction> &hosts, std::span<const int> samples) {
    using enum ScriptKind;
    hosts.push_back(field("sample_count", std::int64_t(samples.size())));
    hosts.push_back({"sample_height", {Integer}, Integer, [samples](auto args) -> ScriptValue {
        const auto index = std::get<std::int64_t>(args[0]);
        if (index < 1 || std::uint64_t(index) > samples.size())
            throw std::runtime_error("View sample index is out of range");
        return std::int64_t(samples[static_cast<std::size_t>(index - 1)]);
    }});
}
} // namespace HackerElite::ViewObservation
