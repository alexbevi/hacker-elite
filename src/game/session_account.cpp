// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_account.h"
#include "game/log_deleter.h"
#include "game/log_undeleter.h"
#include "i18n/utf8.h"
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid Player-account log bank");
}
void validateValue(const SessionAccountLogValue &log) {
    if (const auto *raw = std::get_if<AccessLog>(&log)) raw->validate();
    else {
        const auto &value = std::get<SessionAccountLog>(log);
        require(value.date && value.source == "unknown" && !value.owner.empty() &&
            value.owner.size() <= 127 && value.owner.find('\0') == value.owner.npos &&
            validUtf8(value.owner) && value.type == 1 && value.suspicious == 0);
    }
}
std::optional<AccessLog> evidence(const std::optional<SessionAccountLogValue> &entry) {
    if (!entry) return {};
    if (const auto *raw = std::get_if<AccessLog>(&*entry)) return *raw;
    const auto &value = std::get<SessionAccountLog>(*entry);
    return AccessLog{value.date, value.source, value.owner, value.type, value.suspicious, {}};
}
}
SessionAccountLogBank SessionAccountLogBank::restore(std::vector<SessionAccountLogPair> logs) {
    SessionAccountLogBank bank; bank._logs = std::move(logs); bank.validate(); return bank;
}
SessionAccountLogBank SessionAccountLogBank::fromRaw(const AccessLogBank &bank) {
    std::vector<SessionAccountLogPair> logs;
    logs.reserve(bank.entries().size());
    for (const auto &pair : bank.entries())
        logs.push_back({pair.visible ? std::optional<SessionAccountLogValue>(*pair.visible) : std::nullopt,
                        pair.original ? std::optional<SessionAccountLogValue>(*pair.original) : std::nullopt});
    return restore(std::move(logs));
}
void SessionAccountLogBank::appendValue(SessionAccountLogValue log) {
    validateValue(log); require(_logs.size() < maxSlots);
    SessionAccountLogPair pair{log, std::move(log)}; _logs.push_back(std::move(pair));
}
void SessionAccountLogBank::append(SessionAccountLog log) { appendValue(std::move(log)); }
void SessionAccountLogBank::appendRaw(AccessLog log) { appendValue(std::move(log)); }
void SessionAccountLogBank::validate() const {
    require(_logs.size() <= maxSlots);
    for (const auto &pair : _logs) {
        require(!pair.visible || pair.original);
        if (pair.visible) validateValue(*pair.visible);
        if (pair.original) validateValue(*pair.original);
    }
}
AccessLogBank SessionAccountLogBank::originalEvidence() const {
    std::vector<AccessLogPair> result; result.reserve(_logs.size());
    for (const auto &pair : _logs) {
        result.push_back({{}, evidence(pair.original)});
    }
    return AccessLogBank::restore(std::move(result));
}
AccessLogBank SessionAccountLogBank::editingEvidence() const {
    std::vector<AccessLogPair> result; result.reserve(_logs.size());
    for (const auto &pair : _logs) result.push_back({evidence(pair.visible), evidence(pair.original)});
    return AccessLogBank::restore(std::move(result));
}
SessionAccountLogBank SessionAccountLogBank::applyRecovery(const LogRecoveryResult &result) const {
    auto candidate=*this;
    if (result.restoredSlot) {
        const auto slot=*result.restoredSlot;
        require(slot>=0 && std::size_t(slot)<candidate._logs.size());
        auto &pair=candidate._logs[slot];
        require(pair.visible.has_value() && pair.original.has_value());
        pair.visible=pair.original;
    }
    require(candidate.editingEvidence()==result.bank);
    candidate.validate();
    return candidate;
}
SessionAccountLogBank SessionAccountLogBank::applyModification(std::size_t slot, const AccessLogBank &bank) const {
    auto candidate = *this;
    require(slot < _logs.size() && bank.entries().size() == _logs.size() && _logs[slot].visible);
    const auto &edited = bank.entries()[slot];
    require(edited.visible && edited.visible == edited.original);
    candidate._logs[slot] = {*edited.visible, *edited.original};
    require(candidate.editingEvidence() == bank);
    return candidate;
}
SessionAccountLogBank SessionAccountLogBank::applyDeletion(const LogDeletionResult &result,
    const std::function<std::string(const SessionText &)> &format) const {
    struct Value {
        std::optional<SessionAccountLogValue> origin;
        bool edited = false;
    };
    struct Pair { Value visible, original; };
    std::vector<Pair> origins; origins.reserve(_logs.size());
    for (const auto &pair : _logs) origins.push_back({{pair.visible}, {pair.original}});
    const auto index = [&](std::int32_t slot) {
        require(slot >= 0 && std::size_t(slot) < origins.size());
        return std::size_t(slot);
    };
    for (const auto &edit : result.edits) {
        using Kind = LogDeletionEdit::Kind;
        if (edit.kind == Kind::Resize) {
            require(edit.slot >= 0 && std::size_t(edit.slot) <= origins.size());
            origins.resize(std::size_t(edit.slot));
        } else {
            const auto slot = index(edit.slot);
            if (edit.kind == Kind::ReplaceVisible) {
                auto source = edit.source == -1 ? Value{} : origins[index(edit.source)].visible;
                source.edited = true; origins[slot].visible = std::move(source);
            } else if (edit.kind == Kind::SetData) origins[slot].visible.edited = true;
            else if (edit.kind == Kind::ClearVisible) origins[slot].visible = {};
            else if (edit.kind == Kind::ShiftPair) {
                const auto source = index(edit.source);
                require(source == slot + 1);
                origins[slot] = std::move(origins[source]); origins[source] = {};
            } else require(false);
        }
    }
    require(origins.size() == result.bank.entries().size());
    const auto restore = [&](const Value &value, const std::optional<AccessLog> &raw)
        -> std::optional<SessionAccountLogValue> {
        if (!value.edited) {
            require(raw == evidence(value.origin));
            return value.origin;
        }
        require(raw.has_value());
        auto replacement = *raw;
        if (value.origin && std::holds_alternative<SessionAccountLog>(*value.origin) && !replacement.data[0])
            replacement.data[0] = format(std::get<SessionAccountLog>(*value.origin).description);
        return replacement;
    };
    std::vector<SessionAccountLogPair> logs; logs.reserve(origins.size());
    for (std::size_t i = 0; i < origins.size(); ++i) {
        const auto &pair = result.bank.entries()[i];
        logs.push_back({restore(origins[i].visible, pair.visible), restore(origins[i].original, pair.original)});
    }
    return SessionAccountLogBank::restore(std::move(logs));
}
}
