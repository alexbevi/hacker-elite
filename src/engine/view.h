// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <utility>

namespace HackerElite::Engine {
struct Input {
    std::string kind, key{};
    std::int64_t x = 0, y = 0;

    std::array<ScriptValue, 5> arguments(const std::string &state) const {
        return {state, kind, key, x, y};
    }
};

struct ViewCommand {
    std::string name, argument;
};

inline ScriptHostFunction commandBinding(ScriptKind result, std::function<ScriptValue(ViewCommand)> stage) {
    return {"command", {ScriptKind::String, ScriptKind::String}, result,
            [stage = std::move(stage)](std::span<const ScriptValue> values) {
        return stage({std::get<std::string>(values[0]), std::get<std::string>(values[1])});
    }};
}

inline ScriptHostFunction commandBinding(std::optional<ViewCommand> &command) {
    return commandBinding(ScriptKind::Nil, [&](ViewCommand request) -> ScriptValue {
        if (command) throw std::runtime_error("Only one command is allowed per action");
        command.emplace(std::move(request));
        return {};
    });
}

inline ScriptValue invokeView(ScriptProgram &program, std::string_view entry, std::span<const ScriptValue> args = {}) {
    static const std::array<std::string, 3> exports{"open", "handle", "compose"};
    if (std::ranges::find(exports, entry) == exports.end()) throw std::invalid_argument("Unknown view operation");
    program.requireExports(exports);
    return program.invoke(entry, args);
}
} // namespace HackerElite::Engine
