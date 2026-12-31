// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_security.h"
#include <span>

namespace HackerElite {
enum class SecurityDisableKind { Proxy, Firewall };
enum class SecurityDisableStage { Analyze, Disable };
enum class SecurityDisableOutcome { Progress, Ready, Succeeded, Failed };
struct SecurityDisableWork {
    SecurityDisableStage stage;
    std::int32_t required, completed, units;
    float version;
};
struct SecurityDisableProgress {
    std::int32_t completed;
    SecurityDisableOutcome outcome;
    bool trace;
    std::vector<std::size_t> disabled;
    bool operator==(const SecurityDisableProgress &) const = default;
};

// Content outlives the owner. Systems are borrowed only during advance; returned
// indices refer to that captured order. This rule never changes live security.
class SecurityDisableRule {
  public:
    explicit SecurityDisableRule(const ContentSet &content, SecurityDisableKind kind, ScriptCancellation cancellation = {});
    SecurityDisableRule(const SecurityDisableRule &) = delete;
    SecurityDisableRule &operator=(const SecurityDisableRule &) = delete;
    std::int32_t required(SecurityDisableStage stage, std::int32_t systems);
    SecurityDisableProgress advance(const SecurityDisableWork &work, std::span<const SecuritySystemState> systems);
    std::uint64_t retirementSecond(SecurityDisableKind kind, SecurityDisableOutcome outcome,
                                   std::uint32_t completedSecond);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _target, _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
