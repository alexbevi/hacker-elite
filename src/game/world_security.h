// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_random.h"
#include "game/recent_hacks.h"
#include "scripts/extended_math.h"

namespace HackerElite {
struct SecuritySystemState {
    std::int32_t type, level;
    bool enabled = true, bypassed = false;
    bool operator==(const SecuritySystemState &) const = default;
};
struct SecurityComputer {
    std::int32_t type, speed, action;
    std::vector<SecuritySystemState> systems;
    bool operator==(const SecurityComputer &) const = default;
};
struct InitializedSecurityFacts {
    bool known = false;
    // Borrowed only for synchronous describe. Empty means no selected role.
    std::string_view role;
};
struct SecurityState {
    bool tracing = false;
    std::int32_t cursor = 0;
    std::uint32_t deadline = 0;
    std::int32_t monitor = 0, index = 0;
    std::uint32_t monitorDeadline = 0;
    std::int32_t flagged = -1;
    std::uint32_t nextUpdate = 0;
    bool operator==(const SecurityState &) const = default;
};
enum class SecurityEvent { Connect, PasswordTarget, Login, Update, EndTrace, Disconnect, TraceRequest, SystemsChanged, LogTarget };
struct SecurityContext {
    SecurityComputer computer;
    // One fact per route entry, including gateway and target. The session must
    // validate codes through the selected account authority; -1 means no account.
    std::vector<std::int32_t> accounts;
    std::uint32_t now = 0;
    std::string loginName;
};
struct SecurityEvaluation {
    SecurityState state;
    SessionRandom random;
    bool caught;
    std::int32_t remaining;
};
enum class SecurityCaughtOutcome { None, Disconnect, Unsupported };
struct SecurityCaughtEvaluation {
    RecentHacks counters;
    SecurityCaughtOutcome outcome;
};
// Candidate evaluation only. The caller owns accepted state, RNG and caught
// consequences; discarding a candidate publishes nothing to a live session.
class WorldSecurity {
  public:
    static constexpr std::size_t maxSystems = 64, maxRoute = 256;
    explicit WorldSecurity(const ContentSet &content, ScriptCancellation cancellation = {});
    WorldSecurity(const WorldSecurity &) = delete;
    WorldSecurity &operator=(const WorldSecurity &) = delete;
    std::optional<SecurityComputer> describe(std::string_view address, std::string_view bank,
                                             const SecurityComputer *facts = nullptr, InitializedSecurityFacts initialized = {});
    bool fileTargetAllowed(const SecurityComputer &computer);
    bool logTargetAllowed(const SecurityComputer &computer);
    SecurityEvaluation evaluate(SecurityEvent event, const SecurityContext &context, const SecurityState &current,
                                SessionRandom random);
    SecurityCaughtEvaluation caught(std::int32_t action, RecentHacks current);
    std::uint32_t idle(std::uint32_t now, std::uint32_t nextUpdate);
    bool checkActive();
    void cancel() noexcept;

  private:
    enum class Phase { Idle, Describe, Evaluate, Caught, TargetPermission };
    bool targetAllowed(const SecurityComputer &computer, std::string_view operation);
    void fail() noexcept;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    const SecurityContext *_context = nullptr;
    std::optional<SecurityComputer> _computer;
    std::optional<SecurityEvaluation> _pending;
    std::optional<SecurityCaughtEvaluation> _caught;
    std::optional<SessionRandom> _random;
    Phase _phase = Phase::Idle;
    bool _described = false, _failed = false;
    InitializedSecurityFacts _initialized;
};
} // namespace HackerElite
