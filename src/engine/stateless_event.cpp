// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/stateless_event.h"
#include "content/content_set.h"
#include <array>
#include <stdexcept>

namespace HackerElite {

std::string statelessEventTarget(std::string_view owner, std::string_view name) {
    return std::string(owner).append(":events.").append(name);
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

void validateStatelessEventPayload(const ContentSet &content, std::string_view target, const std::string &payload,
                                   ScriptCancellation cancellation) {
    validateStatelessEventHandler(content, target);
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{payload};
    if (!std::get<bool>(rule->invoke("accepts", args, cancellation)))
        throw std::runtime_error("Rejected stateless event payload for " + std::string(target));
}

}
