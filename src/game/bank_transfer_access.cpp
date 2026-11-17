// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_transfer_access.h"
#include "scripts/program.h"
#include <array>

namespace HackerElite {
BankTransferAccess bankTransferAccess(const ContentSet &content, BankTransferAccessFacts facts,
                                     ScriptCancellation cancellation) {
    if (facts.security < 0) throw std::invalid_argument("Invalid bank transfer security level");
    constexpr std::string_view target = "org.hackerelite.base:bank.transfer-access";
    const auto selected = content.behavior(target);
    try {
        const auto stopped = [&] {
            if (cancellation && cancellation->load()) throw std::runtime_error("Bank transfer permission cancelled");
        };
        stopped();
        const auto operation = selected.declaration.exports.find("permits");
        if (!selected.requirements.contains("bank-transfer-access-v1") || selected.declaration.stateSchema ||
            selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
            operation->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean} ||
            operation->second.result != ScriptKind::String)
            throw std::runtime_error("Invalid bank transfer permission contract");
        auto instance = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 3> arguments{std::int64_t(facts.security), facts.sourcePlayer, facts.proxyRunning};
        const auto result = std::get<std::string>(instance->invoke("permits", arguments, cancellation));
        stopped();
        if (result == "allowed") return BankTransferAccess::Allowed;
        if (result == "access-denied") return BankTransferAccess::AccessDenied;
        if (result == "proxy-denied") return BankTransferAccess::ProxyDenied;
        throw std::runtime_error("Unknown bank transfer permission outcome");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank transfer permission failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Bank transfer permission failed: " + selected.provider);
    }
}
} // namespace HackerElite
