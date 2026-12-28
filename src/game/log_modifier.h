// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include <array>

namespace HackerElite {
enum class LogModifierPhase { Target, Editing, Working, Finished };
inline constexpr std::array<std::string_view, 4> logModifierPhaseNames{"target", "editing", "working", "finished"};

struct LogModificationDraft {
    std::int32_t type;
    std::string source, data1;
};
struct LogModificationWork {
    std::size_t slot;
    LogModificationDraft draft;
    std::int32_t remaining;
};
enum class LogModificationOutcome { Idle, Working, Applied, LostSlot, Disconnected, Cancelled };
struct LogModificationResult {
    LogModificationOutcome outcome;
    std::int32_t remaining;
    std::optional<AccessLogBank> bank;
};

// ContentSet outlives the rule. The caller owns the captured bank reference,
// pending work and checked publication of any returned bank.
class LogModifierRule {
  public:
    explicit LogModifierRule(const ContentSet &content, ScriptCancellation cancellation = {});
    bool admitsTarget(LogModifierPhase phase, bool visible);
    std::optional<LogModificationWork> commit(const AccessLogBank &bank, std::size_t slot, float version,
                                              LogModificationDraft draft);
    LogModificationResult advance(const AccessLogBank &bank, const LogModificationWork &work, std::int32_t units,
                                  bool connected);
    bool shouldRetire(std::int32_t units);

  private:
    [[noreturn]] void fail(std::string_view behavior, std::string_view operation);
    ScriptValue invoke(std::string_view behavior, std::string_view operation, std::span<const ScriptValue> args);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string_view _admissionBehavior;
    bool _failed = false;
    bool _hasRetire = false;
};
} // namespace HackerElite
