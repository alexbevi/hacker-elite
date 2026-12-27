// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_modifier.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {
constexpr std::string_view targetId = "hacker-elite:tasks.log-modifier";
constexpr std::array outcomes{"idle", "working", "apply", "lost-slot", "disconnected", "cancelled"};

void require(bool condition) {
    if (!condition)
        throw std::runtime_error("Invalid Log Modifier contract, facts or candidate");
}

bool hasRow(const AccessLogBank &bank, std::size_t slot) {
    return slot < bank.entries().size() && bank.entries()[slot].visible.has_value();
}

void normalizeLine(std::string &value, std::size_t limit) {
    const auto newline = value.find('\n');
    if (newline != std::string::npos)
        value.resize(newline);
    require(value.find('\0') == std::string::npos && validUtf8(value));
    if (value.size() > limit) {
        // Native fields are bounded in bytes. Keep the last complete character.
        while ((static_cast<unsigned char>(value[limit]) & 0xc0) == 0x80)
            --limit;
        value.resize(limit);
    }
}
} // namespace

LogModifierRule::LogModifierRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(targetId);
    _provider = selected.provider;
    const auto matches = [&](std::string_view name, const std::vector<ScriptKind> &arguments, ScriptKind result) {
        const auto entry = selected.declaration.exports.find(name);
        return entry != selected.declaration.exports.end() && entry->second.arguments == arguments &&
               entry->second.result == result;
    };
    _hasRetire = selected.declaration.exports.contains("retire");
    _hasTarget = selected.declaration.exports.contains("target");
    require(selected.requirements.contains("log-modifier-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2u + _hasRetire + _hasTarget &&
            (!_hasTarget || matches("target", {ScriptKind::String, ScriptKind::Boolean}, ScriptKind::Boolean)) &&
            (!_hasRetire || matches("retire", {ScriptKind::Integer}, ScriptKind::Boolean)) &&
            matches("commit", {ScriptKind::Number, ScriptKind::Integer}, ScriptKind::Integer) &&
            matches("advance", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean},
                    ScriptKind::String));
}

ScriptValue LogModifierRule::invoke(std::string_view operation, std::span<const ScriptValue> args) {
    require(!_failed);
    auto instance = _content->activate(targetId, {}, _cancellation);
    auto result = instance->invoke(operation, args, _cancellation);
    require(!_cancellation || !_cancellation->load());
    return result;
}

bool LogModifierRule::admitsTarget(LogModifierPhase phase, bool visible) {
    const auto name = logModifierPhaseNames.at(static_cast<std::size_t>(phase));
    require(!_failed && (!_cancellation || !_cancellation->load()));
    const bool canCapture = visible && (phase == LogModifierPhase::Target || phase == LogModifierPhase::Editing);
    if (!_hasTarget)
        return canCapture;
    try {
        const std::array<ScriptValue, 2> args{std::string(name), visible};
        const auto admitted = std::get<bool>(invoke("target", args));
        require(!admitted || canCapture);
        return admitted;
    } catch (...) {
        fail("target");
    }
}

std::optional<LogModificationWork> LogModifierRule::commit(const AccessLogBank &bank, std::size_t slot, float version,
                                                           LogModificationDraft draft) {
    require(std::isfinite(version) && draft.type >= -1 && draft.type <= 7);
    if (!hasRow(bank, slot))
        return {};
    normalizeLine(draft.source, 23);
    normalizeLine(draft.data1, AccessLogBank::maxDataBytes);
    try {
        const std::array<ScriptValue, 2> args{double(version), std::int64_t(draft.type)};
        const auto cost = std::get<std::int64_t>(invoke("commit", args));
        require(cost >= 0 && cost <= std::numeric_limits<std::int32_t>::max());
        if (cost == 0)
            return {};
        return LogModificationWork{slot, std::move(draft), static_cast<std::int32_t>(cost)};
    } catch (...) {
        fail("commit");
    }
}

LogModificationResult LogModifierRule::advance(const AccessLogBank &bank, const LogModificationWork &work,
                                                std::int32_t units, bool connected) {
    require(work.slot < AccessLogBank::maxSlots && work.remaining > 0 && units >= 0);
    const bool present = hasRow(bank, work.slot);
    try {
        const std::array<ScriptValue, 4> args{std::int64_t(work.remaining), std::int64_t(units), present, connected};
        const auto decision = std::get<std::string>(invoke("advance", args));
        const auto found = std::ranges::find(outcomes, decision);
        require(found != outcomes.end());
        const auto outcome = static_cast<LogModificationOutcome>(found - outcomes.begin());
        switch (outcome) {
        case LogModificationOutcome::Idle:
            return {outcome, work.remaining, {}};
        case LogModificationOutcome::Working:
            require(present && connected && units > 0 && units < work.remaining);
            return {outcome, work.remaining - units, {}};
        case LogModificationOutcome::Applied: {
            require(present && connected && units > 0 && work.draft.type >= -1 && work.draft.type <= 7);
            auto entries = bank.entries();
            auto &pair = entries[work.slot];
            pair.visible->type = work.draft.type;
            pair.visible->source = work.draft.source;
            pair.visible->data[0] = work.draft.data1;
            pair.original = pair.visible;
            return {outcome, 0, AccessLogBank::restore(std::move(entries))};
        }
        case LogModificationOutcome::LostSlot:
            require(units > 0 && !present);
            break;
        case LogModificationOutcome::Disconnected:
            require(units > 0 && !connected);
            break;
        case LogModificationOutcome::Cancelled:
            break;
        }
        return {outcome, 0, {}};
    } catch (...) {
        fail("advance");
    }
}

bool LogModifierRule::shouldRetire(std::int32_t units) {
    require(units >= 0 && !_failed && (!_cancellation || !_cancellation->load()));
    if (!_hasRetire)
        return true;
    try {
        const std::array<ScriptValue, 1> args{std::int64_t(units)};
        return std::get<bool>(invoke("retire", args));
    } catch (...) {
        fail("retire");
    }
}

void LogModifierRule::fail(std::string_view operation) {
    _failed = true;
    const auto message = "Log Modifier " + std::string(operation) + " failed: " + _provider;
    try {
        throw;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, message);
    } catch (...) {
        throw std::runtime_error(message);
    }
}
} // namespace HackerElite
