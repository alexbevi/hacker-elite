// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/session_random.h"
#include "scripts/extended_math.h"

namespace HackerElite {
struct PasswordBreakerProgress {
    std::int32_t nominal = 0, threshold = 0, counter = 0, locked = 0;
    // Native work is byte-based. This transient buffer can contain partial UTF-8;
    // a view must project complete graphemes before treating it as display text.
    std::string guess;
    bool operator==(const PasswordBreakerProgress &) const = default;
};
struct PasswordBreakerWork {
    std::int32_t units;
    bool visible, targetAlive;
};
enum class PasswordBreakerStatus { Active, Idle, Complete, Retired };
struct PasswordBreakerEvaluation {
    PasswordBreakerProgress progress;
    SessionRandom random;
    PasswordBreakerStatus status;
    unsigned lockedEvents;
};
// Selected candidate evaluation. The caller owns accepted progress and RNG;
// neither input changes if preparation fails or its result is discarded.
class PasswordBreakerRule {
  public:
    static constexpr std::size_t maxSecretBytes = 63;
    static constexpr std::int32_t maxWorkUnits = INT32_MAX, workQuantum = 128;
    explicit PasswordBreakerRule(const ContentSet &content, ScriptCancellation cancellation = {});
    PasswordBreakerRule(const PasswordBreakerRule &) = delete;
    PasswordBreakerRule &operator=(const PasswordBreakerRule &) = delete;
    PasswordBreakerEvaluation target(std::string_view secret, std::int32_t difficulty, std::int32_t security,
                                     std::int32_t locked, SessionRandom random);
    PasswordBreakerEvaluation password(std::string_view secret, std::int32_t difficulty,
                                       std::int32_t locked, SessionRandom random);
    PasswordBreakerEvaluation advance(std::string_view secret, const PasswordBreakerProgress &current,
                                      PasswordBreakerWork work, SessionRandom random);
    bool checkActive();

  private:
    PasswordBreakerEvaluation invoke(std::string_view operation, std::span<const ScriptValue> arguments,
                                     std::size_t length, SessionRandom random);
    void fail() noexcept;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    std::optional<PasswordBreakerProgress> _pending;
    std::optional<SessionRandom> _random;
    PasswordBreakerStatus _status = PasswordBreakerStatus::Active;
    std::size_t _length = 0;
    unsigned _events = 0;
    bool _invoking = false, _failed = false;
};
} // namespace HackerElite
