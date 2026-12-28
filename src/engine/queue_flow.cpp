// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/queue_flow.h"
#include "content/content_set.h"
#include "engine/pack_rule.h"
#include <array>
#include <exception>
#include <stdexcept>
#include <utility>

namespace HackerElite {

void invokeQueueFlow(const ContentSet &content, const PackSchedulerRules &rules,
                     const ScriptCancellation &cancellation,
                     const std::function<std::size_t()> &queuedCount,
                     const std::function<void(unsigned, std::string_view)> &dispatchBatch) {
    using enum ScriptKind;
    const auto selected = content.behavior(rules.flow);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("run");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        !operation->second.arguments.empty() || operation->second.result != Nil)
        throw std::runtime_error("Invalid world scheduler flow contract");

    const auto remaining = queuedCount();
    unsigned batches = 0;
    bool consulted = false;
    const bool selectsRules = selected.requirements.contains("world-scheduler-flow-rules-v1");
    std::exception_ptr failure;
    const auto checked = [&](auto action) {
        return [&, action](std::string_view rule) -> ScriptValue {
            try {
                return action(rule);
            } catch (...) {
                failure = std::current_exception();
                throw;
            }
        };
    };
    const auto dispatch = checked([&](std::string_view rule) -> ScriptValue {
        if (++batches > 2)
            throw std::runtime_error("World scheduler flow exceeds two batches");
        dispatchBatch(batches, rule);
        return {};
    });
    const auto followUp = checked([&](std::string_view rule) {
        if (batches != 1 || std::exchange(consulted, true))
            throw std::runtime_error("World scheduler flow consulted the pass rule out of sequence");
        if (selectsRules) {
            const auto policy = content.behavior(rule);
            const auto &exports = policy.declaration.exports;
            const auto decision = exports.find("second_pass");
            if (policy.declaration.stateSchema || exports.size() != 1 || decision == exports.end() ||
                decision->second.arguments != std::vector{Integer, Integer} || decision->second.result != Boolean)
                throw std::runtime_error("World scheduler flow selected an invalid pass rule");
        }
        const std::array<ScriptValue, 2> counts{std::int64_t(remaining), std::int64_t(queuedCount())};
        return content.activate(rule, {}, cancellation)->invoke("second_pass", counts, cancellation);
    });

    std::vector<ScriptHostFunction> hosts;
    if (selectsRules) {
        const auto owner = rules.flow.substr(0, rules.flow.find(':'));
        hosts.push_back(packRuleOperation("dispatch_ordered_batch", Nil, owner, selected,
                                          "World scheduler flow selected an unavailable order rule", dispatch));
        hosts.push_back(packRuleOperation("should_dispatch_follow_up", Boolean, owner, selected,
                                          "World scheduler flow selected an unavailable pass rule", followUp));
    } else {
        hosts.push_back({"dispatch_batch", {}, Nil, [dispatch, order = rules.legacyOrder](auto) {
            return dispatch(order);
        }});
        hosts.push_back({"follow_up_requested", {}, Boolean, [followUp, pass = rules.legacyPass](auto) {
            return followUp(pass);
        }});
    }
    try {
        auto flow = content.activate(rules.flow, std::move(hosts), cancellation);
        flow->invoke("run", {}, cancellation);
    } catch (const ScriptError &error) {
        if (failure) std::rethrow_exception(failure);
        throw ScriptError(error.reason, "World scheduler flow evaluation failed");
    }
    if (batches == 0) throw std::runtime_error("World scheduler flow omitted the first batch");
}

}
