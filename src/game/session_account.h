// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/access_log.h"
#include "game/session_text.h"
#include <functional>
#include <variant>

namespace HackerElite {
struct LogDeletionResult;
struct LogRecoveryResult;
// Catalog-backed data1 for existing ChangeBalance entries. Raw receipts use
// AccessLog so null/empty data and signed metadata remain independent of text.
struct SessionAccountLog {
    std::uint32_t date;
    std::string source, owner;
    std::int32_t type, suspicious;
    SessionText description;
    bool operator==(const SessionAccountLog &) const = default;
};
using SessionAccountLogValue = std::variant<SessionAccountLog, AccessLog>;
struct SessionAccountLogPair {
    std::optional<SessionAccountLogValue> visible, original;
    bool operator==(const SessionAccountLogPair &) const = default;
};
class SessionAccountLogBank {
  public:
    static constexpr std::size_t maxSlots = AccessLogBank::maxSlots;
    static SessionAccountLogBank restore(std::vector<SessionAccountLogPair> logs);
    static SessionAccountLogBank fromRaw(const AccessLogBank &logs);
    const auto &entries() const { return _logs; }
    auto size() const { return _logs.size(); }
    bool empty() const { return _logs.empty(); }
    void append(SessionAccountLog log);
    void appendRaw(AccessLog log);
    void validate() const;
    // Evidence queries never need translated purchase descriptions. Catalog
    // entries expose type-1 metadata with null raw data, while receipts stay exact.
    AccessLogBank originalEvidence() const;
    // Rules inspect metadata only. Replaying their edits retains untouched
    // catalog values and freezes descriptions copied into replacement entries.
    AccessLogBank editingEvidence() const;
    SessionAccountLogBank applyDeletion(const LogDeletionResult &result,
        const std::function<std::string(const SessionText &)> &format) const;
    SessionAccountLogBank applyRecovery(const LogRecoveryResult &result) const;
    SessionAccountLogBank applyModification(std::size_t slot, const AccessLogBank &bank) const;
    bool operator==(const SessionAccountLogBank &) const = default;

  private:
    void appendValue(SessionAccountLogValue log);
    std::vector<SessionAccountLogPair> _logs;
};
struct SessionAccount {
    std::string bank;
    std::int32_t number = 0;
    std::int32_t balance = 0, loan = 0;
    SessionAccountLogBank logs;
    bool operator==(const SessionAccount &) const = default;
};
}
