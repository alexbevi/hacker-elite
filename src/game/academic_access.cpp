// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/academic_access.h"
#include <array>

namespace HackerElite {
AcademicAccess academicAccess(const ContentSet &content, AcademicAction action, std::int32_t security,
                              bool proxyRunning, ScriptCancellation cancellation) {
    if (security < 0 || (action != AcademicAction::Edit && action != AcademicAction::Commit))
        throw std::invalid_argument("Invalid academic permission input");
    constexpr std::string_view target = "org.hackerelite.base:records.academic-access";
    const auto selected = content.behavior(target);
    const auto operation = selected.declaration.exports.find("permits");
    if (!selected.requirements.contains("academic-access-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean} ||
        operation->second.result != ScriptKind::String)
        throw std::runtime_error("Academic access requires academic-access-v1 and stateless permits(string, integer, boolean)");
    try {
        if (cancellation && cancellation->load()) throw std::runtime_error("Academic permission cancelled");
        auto instance = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 3> arguments{
            action == AcademicAction::Edit ? std::string("edit") : std::string("commit"), std::int64_t(security), proxyRunning};
        const auto result = std::get<std::string>(instance->invoke("permits", arguments, cancellation));
        if (cancellation && cancellation->load()) throw std::runtime_error("Academic permission cancelled");
        if (result == "allowed") return AcademicAccess::Allowed;
        if (result == "access-denied") return AcademicAccess::AccessDenied;
        if (result == "proxy-denied") return AcademicAccess::ProxyDenied;
        throw std::runtime_error("Unknown academic permission outcome");
    } catch (...) {
        throw std::runtime_error("Academic permission failed: " + selected.provider);
    }
}
} // namespace HackerElite
