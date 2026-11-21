// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include <span>

namespace HackerElite {
enum class LogDeletionPhase { Target, Removing, Shifting, Finished };
struct LogDeletionWork {
    LogDeletionPhase phase = LogDeletionPhase::Target;
    std::int32_t slot = -1, cursor = 0, required = 0, completed = 0, shiftWork = 0;
    bool operator==(const LogDeletionWork &) const = default;
};
enum class LogDeletionOutcome {
    Unchanged, Admitted, Busy, Empty, Unsupported, Removing, Shifting,
    Modified, Compacted, Finished, Disconnected, LostSlot
};
std::string_view logDeletionOutcomeName(LogDeletionOutcome outcome) noexcept;
struct LogDeletionAdmission {
    LogDeletionWork work;
    LogDeletionOutcome outcome;
};
struct LogDeletionEdit {
    enum class Kind { ReplaceVisible, ClearVisible, ShiftPair, Resize, SetData };
    Kind kind;
    std::int32_t slot, source = -1;
    bool operator==(const LogDeletionEdit &) const = default;
};
struct LogDeletionSample {
    LogDeletionWork work;
    std::size_t extent;
    LogDeletionOutcome outcome;
};
struct LogDeletionResult {
    AccessLogBank bank;
    LogDeletionWork work;
    std::uint32_t randomSeed = 0;
    LogDeletionOutcome outcome = LogDeletionOutcome::Unchanged;
    std::vector<LogDeletionEdit> edits;
    std::vector<LogDeletionSample> samples{};
};
// Only engine-owned diagnostic text may cross the task boundary through this error.
class LogDeletionError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};
// ContentSet outlives this rule. Each invocation owns a private bank/RNG candidate. Session/task publication,
// current target authority and presentation remain the caller's responsibility.
class LogDeleterRule {
  public:
    explicit LogDeleterRule(const ContentSet &content, ScriptCancellation cancellation = {});
    LogDeletionAdmission target(const AccessLogBank &bank, const LogDeletionWork &work, float version, std::int32_t slot);
    LogDeletionResult advance(const AccessLogBank &bank, const LogDeletionWork &work, float version,
                              std::int32_t units, bool connected, std::uint32_t randomSeed,
                              std::span<const std::string> locations);
    bool checkActive();
    const std::string &provider() const { return _provider; }
  private:
    enum class Operation { Target, Advance };
    LogDeletionResult evaluate(const AccessLogBank &bank, const LogDeletionWork &work, float version,
                               std::int32_t value, Operation operation, bool connected, std::uint32_t randomSeed,
                               std::span<const std::string> locations);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
} // namespace HackerElite
