// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/world_security.h"
#include <span>

namespace HackerElite {
enum class ProxyDisableStage { Analyze, Disable };
enum class ProxyDisableOutcome { Progress, Ready, Succeeded, Failed };
struct ProxyDisableWork {
    ProxyDisableStage stage;
    std::int32_t required, completed, units;
    float version;
};
struct ProxyDisableProgress {
    std::int32_t completed;
    ProxyDisableOutcome outcome;
    bool trace;
    std::vector<std::size_t> disabled;
    bool operator==(const ProxyDisableProgress &) const = default;
};

// Content outlives the owner. Systems are borrowed only during advance; returned
// indices refer to that captured order. This rule never changes live security.
class ProxyDisableRule {
  public:
    explicit ProxyDisableRule(const ContentSet &content, ScriptCancellation cancellation = {});
    ProxyDisableRule(const ProxyDisableRule &) = delete;
    ProxyDisableRule &operator=(const ProxyDisableRule &) = delete;
    std::int32_t required(ProxyDisableStage stage, std::int32_t systems);
    ProxyDisableProgress advance(const ProxyDisableWork &work, std::span<const SecuritySystemState> systems);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
} // namespace HackerElite
