// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery.h"
#include "i18n/utf8.h"
#include <array>
#include <exception>
#include <map>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid bank robbery query or observation");
}
}
BankRobberyOutcome evaluateBankRobbery(const ContentSet &content, const BankRobberyRequest &request,
        const BankRobberySource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Bank robbery query cancelled");
    };
    stopped();
    for (const auto &reference : {request.source, request.destination})
        require(!reference.bank.empty() && reference.bank.size() <= 23 &&
            reference.bank.find('\0') == reference.bank.npos && validUtf8(reference.bank));
    const auto selected = content.behavior(bankRobberyTarget);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("bank-robbery-v1") && !selected.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("evaluate") &&
        exports.at("evaluate").arguments == std::vector{ScriptKind::String, ScriptKind::String,
            ScriptKind::String, ScriptKind::String, ScriptKind::Integer} &&
        exports.at("evaluate").result == ScriptKind::String);
    bool running = false;
    std::exception_ptr sourceError;
    std::map<std::pair<std::string, std::int32_t>, BankRobberyEvidence> captures;
    const auto evidence = [&](const ScriptValue &side) -> const BankRobberyEvidence & {
        stopped(); require(running);
        const auto index = std::get<std::int64_t>(side); require(index == 0 || index == 1);
        const auto &reference = index == 0 ? request.source : request.destination;
        const auto key = std::pair{reference.bank, reference.number};
        if (const auto found = captures.find(key); found != captures.end()) return found->second;
        try {
            auto value = source ? source(reference) : BankRobberyEvidence{};
            switch (value.state) {
            case BankRobberyEvidence::State::Known:
                require(value.logs.has_value()); value.logs->validate(); break;
            case BankRobberyEvidence::State::Missing:
            case BankRobberyEvidence::State::Unavailable: require(!value.logs); break;
            default: require(false);
            }
            return captures.emplace(key, std::move(value)).first->second;
        } catch (...) { if (!sourceError) sourceError = std::current_exception(); throw; }
    };
    const auto logs = [&](const ScriptValue &side) -> const AccessLogBank & {
        const auto &value = evidence(side); require(value.state == BankRobberyEvidence::State::Known);
        return *value.logs;
    };
    const auto log = [&](const ScriptValue &side, const ScriptValue &slot) -> const std::optional<AccessLog> & {
        const auto &bank = logs(side); const auto index = std::get<std::int64_t>(slot);
        require(index >= 0 && std::uint64_t(index) < bank.entries().size());
        return bank.entries()[std::size_t(index)].original;
    };
    std::vector<ScriptHostFunction> hosts{
        {"account_state", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                switch (evidence(a[0]).state) {
                case BankRobberyEvidence::State::Known: return std::string("known");
                case BankRobberyEvidence::State::Missing: return std::string("missing");
                default: return std::string("unavailable");
                }
            }},
        {"log_count", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(logs(a[0]).entries().size()); }},
        {"log_exists", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return log(a[0], a[1]).has_value(); }},
        {"log_type", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0], a[1]); require(value.has_value()); return std::int64_t(value->type);
            }},
        {"log_data_mask", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0], a[1]); require(value.has_value()); std::int64_t mask = 0;
                for (std::size_t i = 0; i < value->data.size(); ++i) if (value->data[i]) mask |= std::int64_t{1} << i;
                return mask;
            }},
        {"log_data", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0], a[1]); const auto field = std::get<std::int64_t>(a[2]);
                require(value && field >= 0 && field < 3 && value->data[std::size_t(field)]);
                return *value->data[std::size_t(field)];
            }},
        {"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                stopped(); require(running);
                return std::get<std::string>(a[0]).find(std::get<std::string>(a[1])) != std::string::npos;
            }}
    };
    try {
        auto instance = content.activate(bankRobberyTarget, std::move(hosts), cancellation); running = true;
        const std::array<ScriptValue, 5> args{request.source.bank, std::to_string(request.source.number),
            request.destination.bank, std::to_string(request.destination.number), std::int64_t(request.amount)};
        ScriptValue result;
        try { result = instance->invoke("evaluate", args, cancellation); }
        catch (...) { if (sourceError) std::rethrow_exception(sourceError); throw; }
        if (sourceError) std::rethrow_exception(sourceError);
        running = false; stopped();
        const auto &outcome = std::get<std::string>(result);
        if (outcome == "caught") return BankRobberyOutcome::Caught;
        if (outcome == "clear") return BankRobberyOutcome::Clear;
        require(outcome == "unsupported"); return BankRobberyOutcome::Unsupported;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Bank robbery evaluation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Bank robbery evaluation failed: " + selected.provider); }
}
}
