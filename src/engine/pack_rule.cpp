// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/pack_rule.h"
#include "content/content_set.h"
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

std::array<std::string, 3> selectPackPolicyTargets(const ContentSet &content, std::string_view selector,
                                                   std::string_view feature, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto selected = content.behavior(selector);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    if (!selected.requirements.contains(std::string(feature)) || selected.declaration.stateSchema ||
        exports.size() != 1 || select == exports.end() || !select->second.arguments.empty() ||
        select->second.result != Nil)
        throw std::runtime_error("Invalid pack policy selector");

    const auto owner = selector.substr(0, selector.find(':'));
    std::optional<std::array<std::string, 3>> targets;
    auto rule = content.activate(selector, {{"bind", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
        if (targets) throw std::runtime_error("Pack policies already selected");
        const auto resolve = [&](const ScriptValue &arg) {
            return requirePackBehavior(std::get<std::string>(arg), owner, selected.provider,
                                       "Pack policy must belong to the owner or selected provider");
        };
        targets = std::array{resolve(args[0]), resolve(args[1]), resolve(args[2])};
        return {};
    }}}, cancellation);
    rule->invoke("select", {}, std::move(cancellation));
    if (!targets) throw std::runtime_error("Pack policies are missing");
    return std::move(*targets);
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
