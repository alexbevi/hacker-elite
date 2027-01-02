// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "engine/view.h"

namespace HackerElite {
inline ScriptHostFunction literalSearch() {
    using enum ScriptKind;
    return {"find", {String, String}, Integer, [](std::span<const ScriptValue> args) {
        const auto pos = std::get<std::string>(args[0]).find(std::get<std::string>(args[1]));
        return pos == std::string::npos ? std::int64_t{0} : std::int64_t(pos + 1);
    }};
}

using Engine::ViewCommand;

struct ViewAction {
    std::string state;
    std::optional<ViewCommand> command;
};

inline ViewAction handleView(const ContentSet &content, std::string_view target, std::span<const ScriptValue> args,
                             std::vector<ScriptHostFunction> host = {}, std::string_view stateTransition = {}) {
    ViewAction result;
    host.push_back(Engine::commandBinding(result.command));
    result.state = content.invokeView(target, "handle", args, std::move(host));
    if (result.state.size() > 256) throw std::runtime_error("View state is too large");
    if (result.command && result.state != std::get<std::string>(args.front()) &&
        (stateTransition.empty() || result.command->name != stateTransition))
        throw std::runtime_error("A command cannot change view state");
    return result;
}
} // namespace HackerElite
