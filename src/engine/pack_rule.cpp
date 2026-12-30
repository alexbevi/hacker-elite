// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/pack_rule.h"
#include "content/content_set.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace HackerElite {

std::optional<PackBehaviorId> resolvePackBehavior(std::string_view id, std::string_view defaultOwner,
                                                 std::string_view provider) {
    const auto separator = id.find(':');
    const auto owner = separator == id.npos ? defaultOwner : id.substr(0, separator);
    const auto name = separator == id.npos ? id : id.substr(separator + 1);
    const auto providerOwner = provider.substr(0, provider.find(':'));
    if ((owner != defaultOwner && owner != providerOwner) || name.empty() || name.find(':') != name.npos)
        return {};
    return PackBehaviorId{owner, name};
}

std::string requirePackBehavior(std::string_view id, std::string_view owner, std::string_view provider,
                                const char *unavailable) {
    const auto target = resolvePackBehavior(id, owner, provider);
    if (!target) throw std::runtime_error(unavailable);
    return target->qualified();
}

void selectPackPolicyTargets(const ContentSet &content, std::string_view selector, std::string_view feature,
                             std::span<std::string> targets, ScriptCancellation cancellation,
                             std::span<const ScriptValue> arguments) {
    using enum ScriptKind;
    const auto selected = content.behavior(selector);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    if (!selected.requirements.contains(std::string(feature)) || selected.declaration.stateSchema ||
        exports.size() != 1 || select == exports.end() || select->second.arguments.size() != arguments.size() ||
        select->second.result != Nil)
        throw std::runtime_error("Invalid pack policy selector");

    const auto owner = selector.substr(0, selector.find(':'));
    std::vector<std::string> selection;
    auto rule = content.activate(selector, {{"bind", std::vector(targets.size(), String), Nil, [&](auto args) -> ScriptValue {
        if (!selection.empty()) throw std::runtime_error("Pack policies already selected");
        std::vector<std::string> candidate;
        candidate.reserve(args.size());
        for (const auto &arg : args)
            candidate.push_back(requirePackBehavior(std::get<std::string>(arg), owner, selected.provider,
                                                    "Pack policy must belong to the owner or selected provider"));
        selection = std::move(candidate);
        return {};
    }}}, cancellation);
    rule->invoke("select", arguments, std::move(cancellation));
    if (selection.size() != targets.size()) throw std::runtime_error("Pack policies are missing");
    std::ranges::move(selection, targets.begin());
}

ScriptHostFunction packRuleOperation(std::string name, ScriptKind result, std::string_view owner,
                                     const ResolvedBehavior &handler, const char *unavailable,
                                     std::function<ScriptValue(std::string_view)> apply) {
    return {std::move(name), {ScriptKind::String}, result,
        [owner = std::string(owner), provider = handler.provider, unavailable, apply = std::move(apply)](auto args) {
            return apply(requirePackBehavior(std::get<std::string>(args[0]), owner, provider, unavailable));
        }};
}

}
