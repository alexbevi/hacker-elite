// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_account.h"
#include "i18n/utf8.h"
#include <stdexcept>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid current-account log bank");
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
}
SessionAccountLogBank SessionAccountLogBank::restore(std::vector<SessionAccountLogPair> logs) {
    SessionAccountLogBank bank; bank._logs = std::move(logs); bank.validate(); return bank;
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
        std::optional<AccessLog> original;
        if (pair.original) {
            if (const auto *raw = std::get_if<AccessLog>(&*pair.original)) original = *raw;
            else {
                const auto &value = std::get<SessionAccountLog>(*pair.original);
                original = AccessLog{value.date, value.source, value.owner, value.type, value.suspicious, {}};
            }
        }
        result.push_back({{}, std::move(original)});
    }
    return AccessLogBank::restore(std::move(result));
}
}
