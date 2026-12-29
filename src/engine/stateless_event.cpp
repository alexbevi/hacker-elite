// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/stateless_event.h"
#include "content/content_set.h"
#include "engine/event_queue.h"
#include <array>
#include <exception>
#include <stdexcept>
#include <utility>

namespace HackerElite {

std::string statelessEventTarget(std::string_view owner, std::string_view name) {
    std::string target(owner);
    target.append(":events.");
    target.append(name);
    return target;
}

void validateStatelessEventHandler(const ContentSet &content, std::string_view target) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto accepts = exports.find("accepts");
    const auto dispatch = exports.find("dispatch");
    if (selected.declaration.stateSchema || exports.size() != 2 || accepts == exports.end() ||
        dispatch == exports.end() || accepts->second.arguments != std::vector{String} ||
        accepts->second.result != Boolean || dispatch->second.arguments != std::vector{String, Integer, Integer} ||
        dispatch->second.result != Nil)
        throw std::runtime_error("Invalid stateless event handler for " + std::string(target));
}

void validateStatelessEventPayload(const ContentSet &content, std::string_view target, std::string_view payload,
                                   ScriptCancellation cancellation) {
    validateStatelessEventHandler(content, target);
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{std::string(payload)};
    if (!std::get<bool>(rule->invoke("accepts", args, cancellation)))
        throw std::runtime_error("Rejected stateless event payload for " + std::string(target));
}

std::optional<std::uint32_t> invokeStatelessEvent(const ContentSet &content, StatelessEventInvocation event,
                                                 ScriptCancellation cancellation,
                                                 std::vector<ScriptHostFunction> actions) {
    std::exception_ptr nestedFailure;
    for (auto &action : actions) {
        action.call = [call = std::move(action.call), &nestedFailure](auto args) -> ScriptValue {
            if (nestedFailure) std::rethrow_exception(nestedFailure);
            try {
                return call(args);
            } catch (const ScriptError &) {
                nestedFailure = std::current_exception();
                throw;
            }
        };
    }

    std::optional<std::uint32_t> successor;
    using enum ScriptKind;
    try {
        validateStatelessEventPayload(content, event.target, event.payload, cancellation);
        if (!content.oneShotEvent(event.target)) {
            actions.push_back({"reschedule", {Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto date = std::get<std::int64_t>(args[0]);
                if (successor || !validEventDeadline(date, std::int64_t(event.deadline) + 1))
                    throw std::runtime_error("Invalid stateless event successor");
                successor = static_cast<std::uint32_t>(date);
                return {};
            }});
        }
        auto rule = content.activate(event.target, std::move(actions), cancellation);
        const std::array<ScriptValue, 3> args{
            std::string(event.payload), std::int64_t(event.deadline), std::int64_t(event.now)};
        rule->invoke("dispatch", args, cancellation);
    } catch (const ScriptError &error) {
        if (!nestedFailure)
            throw ScriptError(error.reason, "Scheduled pack event evaluation failed");
    } catch (...) {
        if (!nestedFailure)
            throw std::runtime_error("Scheduled pack event evaluation failed");
    }
    if (nestedFailure) std::rethrow_exception(nestedFailure);
    return successor;
}

}
