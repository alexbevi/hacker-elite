// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "scripts/contract.h"

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace HackerElite {

struct BehaviorExport {
    std::string function;
    std::vector<ScriptKind> arguments;
    ScriptKind result;
    bool optional = false;
};

struct BehaviorDeclaration {
    std::string script;
    std::vector<std::string> imports, moduleOrder;
    std::map<std::string, BehaviorExport, std::less<>> exports;
    std::optional<std::uint32_t> stateSchema;
    ScriptLimits limits;
    bool oneShot = false;
    bool requiresCapture = false;
    std::string eventEffect;
};

struct ScriptSnapshot {
    std::string source, sha256;
};

struct ScriptModuleSource {
    std::string script, source;
    std::vector<std::string> imports;
};

using ScriptModules = std::map<std::string, ScriptModuleSource, std::less<>>;

struct GameplayPack {
    std::set<std::string> requirements;
    std::map<std::string, BehaviorDeclaration, std::less<>> behaviors;
    std::map<std::string, ScriptSnapshot, std::less<>> scripts;
    ScriptModules modules;
    std::map<std::string, std::string, std::less<>> replacements;
    std::map<std::string, std::string, std::less<>> registeredBehaviors;
    // This pack's canonical record/digest. Resolved selection identity is a separate layer.
    std::string canonical, sha256;
};

} // namespace HackerElite
