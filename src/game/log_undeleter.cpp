// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_undeleter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <span>

namespace HackerElite {
namespace {
constexpr std::string_view targetId = "org.hackerelite.base:tasks.log-undeleter";
constexpr std::array outcomes{"unchanged",  "admitted", "busy",     "empty",        "unsupported",
                              "recovering", "restored", "finished", "disconnected", "lost-slot"};
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid Log Undeleter contract, facts or candidate");
}
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX);
    return std::int32_t(number);
}
void validate(const LogRecoveryWork &work) {
    require(work.phase >= LogRecoveryPhase::Target && work.phase <= LogRecoveryPhase::Finished &&
            work.slot >= -1 && work.slot < std::int32_t(AccessLogBank::maxSlots) && work.required >= 0 &&
            work.completed >= 0);
    require(work.slot != -1 || (work.phase == LogRecoveryPhase::Target && !work.required && !work.completed));
}
} // namespace
std::string_view logRecoveryOutcomeName(LogRecoveryOutcome outcome) noexcept {
    const auto index = static_cast<std::size_t>(outcome);
    return index < outcomes.size() ? outcomes[index] : "unknown";
}
LogUndeleterRule::LogUndeleterRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(targetId);
    _provider = selected.provider;
    const auto matches = [&](std::string_view name, const std::vector<ScriptKind> &arguments) {
        const auto entry = selected.declaration.exports.find(name);
        return entry != selected.declaration.exports.end() && entry->second.arguments == arguments &&
               entry->second.result == ScriptKind::Nil;
    };
    require(selected.requirements.contains("log-undeleter-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2 &&
            matches("target", {ScriptKind::Number, ScriptKind::Integer}) &&
            matches("advance", {ScriptKind::Number, ScriptKind::Integer, ScriptKind::Boolean}));
}
bool LogUndeleterRule::checkActive() {
    if (_cancellation && _cancellation->load())
        _failed = true;
    return !_failed;
}
LogRecoveryAdmission LogUndeleterRule::target(const AccessLogBank &bank, const LogRecoveryWork &work,
                                              float version, std::int32_t slot) {
    const auto result = evaluate(bank, work, version, slot, Operation::Target);
    return {result.work, result.outcome};
}
LogRecoveryResult LogUndeleterRule::advance(const AccessLogBank &bank, const LogRecoveryWork &work,
                                            float version, std::int32_t units, bool connected) {
    require(units >= 0);
    return evaluate(bank, work, version, units, Operation::Advance, connected);
}
LogRecoveryResult LogUndeleterRule::evaluate(const AccessLogBank &bank, const LogRecoveryWork &work,
                                             float version, std::int32_t value, Operation operation,
                                             bool connected) {
    bank.validate();
    validate(work);
    require(std::isfinite(version));
    if (!checkActive())
        throw std::runtime_error("Log Undeleter rule is inactive");
    try {
        auto entries = bank.entries();
        LogRecoveryResult result{bank, work, LogRecoveryOutcome::Unchanged};
        bool running = false, published = false;
        const auto active = [&] { require(running && !published && checkActive()); };
        const auto pair = [&](std::int64_t slot) {
            return slot >= 0 && std::uint64_t(slot) < entries.size() && entries[slot].visible &&
                   entries[slot].original;
        };
        const auto readWork = [&](std::span<const ScriptValue> args) {
            const auto phase = integer(args[0]);
            require(phase >= 0 && phase <= 2);
            LogRecoveryWork next{LogRecoveryPhase(phase), integer(args[1]), integer(args[2]),
                                 integer(args[3])};
            validate(next);
            return next;
        };
        const auto readOutcome = [&](const ScriptValue &value) {
            const auto found = std::ranges::find(outcomes, std::get<std::string>(value));
            require(found != outcomes.end());
            const auto outcome = LogRecoveryOutcome(found - outcomes.begin());
            require(outcome != LogRecoveryOutcome::Restored || result.restoredSlot.has_value());
            return outcome;
        };
        std::vector<ScriptHostFunction> hosts{
            {"work",
             {ScriptKind::String},
             ScriptKind::Integer,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 active();
                 const auto &field = std::get<std::string>(args[0]);
                 if (field == "phase")
                     return std::int64_t(work.phase);
                 if (field == "slot")
                     return std::int64_t(work.slot);
                 if (field == "required")
                     return std::int64_t(work.required);
                 require(field == "completed");
                 return std::int64_t(work.completed);
             }},
            {"pair",
             {ScriptKind::Integer},
             ScriptKind::Boolean,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 active();
                 return pair(std::get<std::int64_t>(args[0]));
             }},
            {"restore",
             {},
             ScriptKind::Nil,
             [&](auto) -> ScriptValue {
                 active();
                 require(operation == Operation::Advance && !result.restoredSlot && pair(work.slot));
                 entries[work.slot].visible = entries[work.slot].original;
                 result.restoredSlot = work.slot;
                 return {};
             }},
            {"sample",
             {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
              ScriptKind::String},
             ScriptKind::Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 active();
                 require(operation == Operation::Advance && result.samples.size() < 16);
                 result.samples.push_back({readWork(args), readOutcome(args[4])});
                 return {};
             }},
            {"publish",
             {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
              ScriptKind::String},
             ScriptKind::Nil,
             [&](std::span<const ScriptValue> args) -> ScriptValue {
                 active();
                 result.work = readWork(args);
                 result.outcome = readOutcome(args[4]);
                 if (operation == Operation::Target) {
                     if (result.outcome == LogRecoveryOutcome::Admitted)
                         require(result.work.slot == value && pair(value));
                     else
                         require(result.work == work);
                 } else
                     require(result.work.slot == work.slot || result.work.slot == -1);
                 published = true;
                 return {};
             }}};
        auto instance = _content->activate(targetId, std::move(hosts), _cancellation);
        running = true;
        if (operation == Operation::Advance) {
            const std::array<ScriptValue, 3> args{double(version), std::int64_t(value), connected};
            (void)instance->invoke("advance", args, _cancellation);
        } else {
            const std::array<ScriptValue, 2> args{double(version), std::int64_t(value)};
            (void)instance->invoke("target", args, _cancellation);
        }
        running = false;
        require(published && checkActive());
        result.bank = AccessLogBank::restore(std::move(entries));
        return result;
    } catch (const ScriptError &error) {
        _failed = true;
        throw ScriptError(error.reason, "Log Undeleter operation failed: " + _provider);
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Log Undeleter operation failed: " + _provider);
    }
}
} // namespace HackerElite
