// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/record_edit_access.h"
#include <array>

namespace HackerElite {
RecordEditAccess recordEditAccess(const ContentSet &content, std::string_view target, std::string_view feature,
                                 RecordEditAction action, std::int32_t security, bool proxyRunning,
                                 ScriptCancellation cancellation) {
    if (security < 0 || (action != RecordEditAction::Edit && action != RecordEditAction::Commit))
        throw std::invalid_argument("Invalid record edit permission input");
    const auto selected = content.behavior(target);
    const auto operation = selected.declaration.exports.find("permits");
    if (!selected.requirements.contains(std::string(feature)) || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean} ||
        operation->second.result != ScriptKind::String)
        throw std::runtime_error("Record edit access requires its declared feature and stateless permits(string, integer, boolean)");
    try {
        if (cancellation && cancellation->load()) throw std::runtime_error("Record edit permission cancelled");
        auto instance = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 3> arguments{
            action == RecordEditAction::Edit ? std::string("edit") : std::string("commit"), std::int64_t(security), proxyRunning};
        const auto result = std::get<std::string>(instance->invoke("permits", arguments, cancellation));
        if (cancellation && cancellation->load()) throw std::runtime_error("Record edit permission cancelled");
        if (result == "allowed") return RecordEditAccess::Allowed;
        if (result == "access-denied") return RecordEditAccess::AccessDenied;
        if (result == "proxy-denied") return RecordEditAccess::ProxyDenied;
        throw std::runtime_error("Unknown record edit permission outcome");
    } catch (...) {
        throw std::runtime_error("Record edit permission failed: " + selected.provider);
    }
}
} // namespace HackerElite
