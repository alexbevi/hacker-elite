// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/pack_rule.h"
#include "content/content_set.h"
#include <algorithm>
#include <array>
#include <exception>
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

void invokeCheckedPackFlow(const ContentSet &content, std::string_view target, std::string_view entry,
                           std::vector<ScriptHostFunction> hosts, const ScriptCancellation &cancellation,
                           std::span<const ScriptValue> arguments, std::string_view scriptError) {
    bool running = false;
    std::exception_ptr failure;
    for (auto &host : hosts) {
        host.call = [&running, &failure, apply = std::move(host.call)](auto args) {
            if (failure) std::rethrow_exception(failure);
            try {
                if (!running) throw std::runtime_error("Pack effect host requires an active flow");
                return apply(args);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
        };
    }
    try {
        auto flow = content.activate(target, std::move(hosts), cancellation);
        running = true;
        flow->invoke(entry, arguments, cancellation);
    } catch (const ScriptError &error) {
        if (failure) std::rethrow_exception(failure);
        if (!scriptError.empty()) throw ScriptError(error.reason, std::string(scriptError));
        throw;
    }
    if (failure) std::rethrow_exception(failure);
}

void invokeCheckedPackEffect(const ContentSet &content, std::string_view target, std::string_view feature,
                             std::vector<ScriptHostFunction> effects, const ScriptCancellation &cancellation,
                             std::span<const ScriptValue> arguments, std::string_view scriptError) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto run = exports.find("run");
    if (!selected.requirements.contains(std::string(feature)) || selected.declaration.stateSchema ||
        exports.size() != 1 || run == exports.end() || run->second.arguments.size() != arguments.size() || run->second.result != ScriptKind::Nil)
        throw std::runtime_error("Invalid event effect flow contract");

    invokeCheckedPackFlow(content, target, "run", std::move(effects), cancellation, arguments, scriptError);
}

void visitPackNameOrder(const ContentSet &content, PackNameOrder policy, std::span<const std::string_view> names,
                       const ScriptCancellation &cancellation, const std::function<void(std::size_t)> &visit) {
    using enum ScriptKind;
    std::vector<bool> seen(names.size());
    std::size_t visits = 0;
    const auto index = [&](const ScriptValue &value) {
        const auto ordinal = std::get<std::int64_t>(value);
        if (ordinal < 1 || std::uint64_t(ordinal) > names.size())
            throw std::runtime_error("Pack traversal index out of range");
        return static_cast<std::size_t>(ordinal - 1);
    };
    const std::array<ScriptValue, 1> args{std::int64_t(names.size())};
    invokeCheckedPackEffect(content, policy.target, policy.feature, {
        {std::string(policy.compare), {Integer, Integer}, Integer, [&](auto values) -> ScriptValue {
            return std::int64_t(names[index(values[0])].compare(names[index(values[1])]));
        }},
        {"visit", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto at = index(values[0]);
            if (seen[at]) throw std::runtime_error("Duplicate pack traversal index");
            seen[at] = true;
            visit(at);
            ++visits;
            return {};
        }},
    }, cancellation, args);
    if (visits != names.size()) throw std::runtime_error("Incomplete pack traversal");
}

std::vector<std::size_t> selectPackNameOrder(const ContentSet &content, PackNameOrder policy,
                                          std::span<const std::string_view> names, const ScriptCancellation &cancellation) {
    std::vector<std::size_t> order;
    order.reserve(names.size());
    visitPackNameOrder(content, policy, names, cancellation, [&](std::size_t index) { order.push_back(index); });
    return order;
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
