// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"

namespace HackerElite {
enum class LogRecoveryPhase { Target, Recovering, Finished };
struct LogRecoveryWork {
    LogRecoveryPhase phase = LogRecoveryPhase::Target;
    std::int32_t slot = -1, required = 0, completed = 0;
    bool operator==(const LogRecoveryWork &) const = default;
};
enum class LogRecoveryOutcome {
    Unchanged,
    Admitted,
    Busy,
    Empty,
    Unsupported,
    Recovering,
    Restored,
    Finished,
    Disconnected,
    LostSlot
};
std::string_view logRecoveryOutcomeName(LogRecoveryOutcome outcome) noexcept;
struct LogRecoveryAdmission {
    LogRecoveryWork work;
    LogRecoveryOutcome outcome;
};
struct LogRecoverySample {
    LogRecoveryWork work;
    LogRecoveryOutcome outcome;
};
struct LogRecoveryResult {
    AccessLogBank bank;
    LogRecoveryWork work;
    LogRecoveryOutcome outcome;
    std::optional<std::int32_t> restoredSlot{};
    std::vector<LogRecoverySample> samples{};
};
// ContentSet outlives the rule. Results own private evidence; the caller retains
// live bank authority, checked publication and task/view lifetime.
class LogUndeleterRule {
  public:
    explicit LogUndeleterRule(const ContentSet &content, ScriptCancellation cancellation = {});
    LogRecoveryAdmission target(const AccessLogBank &bank, const LogRecoveryWork &work, float version,
                                std::int32_t slot);
    LogRecoveryResult advance(const AccessLogBank &bank, const LogRecoveryWork &work, float version,
                              std::int32_t units, bool connected);
    bool checkActive();
    const std::string &provider() const { return _provider; }

  private:
    enum class Operation { Target, Advance };
    LogRecoveryResult evaluate(const AccessLogBank &bank, const LogRecoveryWork &work, float version,
                               std::int32_t value, Operation operation, bool connected = false);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
} // namespace HackerElite
