// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
inline ScriptHostFunction literalSearch() {
    using enum ScriptKind;
    return {"find", {String, String}, Integer, [](std::span<const ScriptValue> args) {
        const auto pos = std::get<std::string>(args[0]).find(std::get<std::string>(args[1]));
        return pos == std::string::npos ? std::int64_t{0} : std::int64_t(pos + 1);
    }};
}

struct ViewCommand {
    std::string name, argument;
};

struct ViewAction {
    std::string state;
    std::optional<ViewCommand> command;
};

inline ViewAction handleView(const ContentSet &content, std::string_view target, std::span<const ScriptValue> args) {
    ViewAction result;
    using enum ScriptKind;
    const ScriptHostFunction submit{"command", {String, String}, Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
        if (result.command) throw std::runtime_error("Only one command is allowed per action");
        result.command.emplace(std::get<std::string>(values[0]), std::get<std::string>(values[1]));
        return {};
    }};
    result.state = content.invokeView(target, "handle", args, {submit});
    if (result.state.size() > 256) throw std::runtime_error("View state is too large");
    if (result.command && result.state != std::get<std::string>(args.front()))
        throw std::runtime_error("A command cannot change view state");
    return result;
}
} // namespace HackerElite
