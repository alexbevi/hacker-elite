// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_link_policy.h"
#include <array>
#include <stdexcept>

namespace HackerElite {
WorldLinkPolicy::WorldLinkPolicy(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior("org.hackerelite.base:world.link-policy");
    const auto operation = selected.declaration.exports.find("can_remove");
    if (!selected.requirements.contains("world-link-policy-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::String} || operation->second.result != ScriptKind::Boolean)
        throw std::runtime_error("World link policy requires world-link-policy-v1 and can_remove(string) -> boolean");
    _instance = content.activate("org.hackerelite.base:world.link-policy", {}, _cancellation);
}
bool WorldLinkPolicy::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) {
        _failed = true;
        _instance->cancel();
    }
    return !_failed;
}
bool WorldLinkPolicy::canRemove(std::string_view address) {
    if (address.empty() || address.size() > 23 || address.find_first_of(std::string_view("\0\r\n\v\f", 5)) != address.npos)
        throw std::invalid_argument("Link address must be a bounded single line");
    if (!checkActive())
        throw std::runtime_error("World link policy is inactive");
    try {
        const std::array<ScriptValue, 1> arguments{std::string(address)};
        const auto allowed = std::get<bool>(_instance->invoke("can_remove", arguments, _cancellation));
        if (!checkActive())
            throw std::runtime_error("World link policy cancelled");
        return allowed;
    } catch (...) {
        _failed = true;
        _instance->cancel();
        throw std::runtime_error("World link policy evaluation failed");
    }
}
} // namespace HackerElite
