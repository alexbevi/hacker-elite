// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/view_route.h"
#include "engine/view.h"
#include "game/tutorial_progression.h"

namespace HackerElite::GameEntry {
inline constexpr std::string_view target = "hacker-elite:entry";

inline ViewRoute lookup(const ContentSet &content, std::string_view operation) {
    return lookupView(content, target, operation);
}

inline std::string loginTarget(const ContentSet &content, std::string_view operation, std::string_view form) {
    auto route = lookup(content, operation);
    if (route.target.empty()) throw std::runtime_error("The requested view is no longer registered");
    if (route.collection != "codes" || !route.parent.empty())
        throw std::runtime_error(std::string(form) + " requires the connected computer's codes");
    return std::move(route.target);
}

inline std::string handle(const ContentSet &content, std::string_view operation, const Engine::Input &input,
                          bool repeated) {
    const std::array<ScriptValue, 6> args{std::string(operation), input.kind, input.key, input.x, input.y, repeated};
    return content.invokeView(target, "handle", args, {});
}

inline TutorialRemotePage observe(const ContentSet &content, std::string_view operation, const std::string &role) {
    const std::array<ScriptValue, 2> args{std::string(operation), role};
    return tutorialRemotePage(content.invokeView(target, "compose", args, {}));
}
} // namespace HackerElite::GameEntry
