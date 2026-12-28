// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace HackerElite {

struct ResolvedBehavior;

struct PackBehaviorId {
    std::string_view owner, name;
    std::string qualified() const { return std::string(owner) + ":" + std::string(name); }
};
std::optional<PackBehaviorId> resolvePackBehavior(std::string_view id, std::string_view defaultOwner,
                                                 std::string_view provider);
std::string requirePackBehavior(std::string_view id, std::string_view owner, std::string_view provider,
                                const char *unavailable);
ScriptHostFunction packRuleOperation(std::string name, ScriptKind result, std::string_view owner,
                                     const ResolvedBehavior &handler, const char *unavailable,
                                     std::function<ScriptValue(std::string_view)> apply);

}
