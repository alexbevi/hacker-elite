// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_security.h"
#include <functional>

namespace HackerElite {

inline std::vector<ScriptHostFunction> securitySystemFacts(std::span<const SecuritySystemState> systems,
                                                          std::function<void()> check) {
    using enum ScriptKind;
    const auto at = [systems, check](const ScriptValue &value) -> const SecuritySystemState & {
        check();
        const auto index = std::get<std::int64_t>(value);
        if (index < 0 || std::uint64_t(index) >= systems.size())
            throw std::runtime_error("Security system index outside the snapshot");
        return systems[static_cast<std::size_t>(index)];
    };
    return {
        {"system_count", {}, Integer, [systems, check](auto) -> ScriptValue {
            check();
            return std::int64_t(systems.size());
        }},
        {"system_type", {Integer}, Integer, [at](auto args) -> ScriptValue { return std::int64_t(at(args[0]).type); }},
        {"system_enabled", {Integer}, Boolean, [at](auto args) -> ScriptValue { return at(args[0]).enabled; }},
        {"system_bypassed", {Integer}, Boolean, [at](auto args) -> ScriptValue { return at(args[0]).bypassed; }},
    };
}

inline bool selectActiveMonitor(const ContentSet &content, std::string_view behavior,
                                std::span<const SecuritySystemState> systems, const ScriptCancellation &cancellation) {
    bool running = false;
    auto hosts = securitySystemFacts(systems, [&] {
        if (!running) throw std::runtime_error("Security system facts require an active query");
    });
    const auto provider = content.behavior(behavior).provider;
    try {
        auto selector = content.activate(behavior, std::move(hosts), cancellation);
        running = true;
        return std::get<bool>(selector->invoke("active", {}, cancellation));
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Monitor observation failed: " + provider);
    } catch (...) {
        throw std::runtime_error("Monitor observation failed: " + provider);
    }
}

} // namespace HackerElite
