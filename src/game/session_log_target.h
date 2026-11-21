// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <memory>
#include <variant>

namespace HackerElite {
struct LogRecoveryResult;
struct ComputerLogReference {
    std::string address;
    bool operator==(const ComputerLogReference &) const = default;
};
using LogBankReference = std::variant<ComputerLogReference,FinancialAccountReference>;
struct LogTargetPosition { int x, y; };
struct LogSelection {
    std::int32_t slot;
    std::optional<LogTargetPosition> position = {};
};
enum class LogTargetOutcome { NoTarget, ProxyDenied, UnsupportedBank, Ignored, Deleter, Undeleter, Modifier };
// Value-owner lookup only. It grants no read/edit authority. The returned bank
// is borrowed until its owning session/world or account entries change.
const AccessLogBank *findLogBank(const SessionState &state, const LogBankReference &reference);
AccessLogBank *findLogBank(SessionState &state, const LogBankReference &reference);
const SessionAccountLogBank *findAccountLogBank(const SessionState &state, const LogBankReference &reference);
SessionAccountLogBank *findAccountLogBank(SessionState &state, const LogBankReference &reference);
// Owned rule input, including Player-account catalog metadata. Neither helper
// grants authority; callers must retain the captured read scope and world guard.
std::optional<AccessLogBank> captureLogBank(const SessionState &state, const LogBankReference &reference);
void applyLogDeletion(SessionState &state, const LogBankReference &reference,
    const LogDeletionResult &result, const ContentSet &content);
void applyLogRecovery(SessionState &state, const LogBankReference &reference, const LogRecoveryResult &result);
std::string_view logTargetAddress(const LogBankReference &reference);
class GameSession;
// The session and prepared UI services outlive this single-use command.
class SessionLogTarget {
  public:
    SessionLogTarget(SessionLogTarget &&) noexcept;
    SessionLogTarget &operator=(SessionLogTarget &&) noexcept;
    ~SessionLogTarget();
    SessionLogTarget(const SessionLogTarget &) = delete;
    SessionLogTarget &operator=(const SessionLogTarget &) = delete;
    LogTargetOutcome outcome() const;
    const SessionState *stateAfter() const;
  private:
    friend class GameSession;
    struct Data;
    explicit SessionLogTarget(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
