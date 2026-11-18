// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace HackerElite {
struct GatewaySeizureFacts {
    // Resolve requires the caller to resolve the named person first. Warning
    // observes the captured name without a person lookup or ID guard.
    bool player;
    std::int32_t capturedId;
    std::optional<std::int32_t> currentId;
};
enum class GatewaySeizureEvent { Seizure, Warning };
struct GatewaySeizureDeadline {
    GatewaySeizureEvent kind;
    std::uint32_t date;
    bool operator==(const GatewaySeizureDeadline &) const = default;
};
enum class GatewaySeizureKind { None, Escaped, Disavowed };
struct GatewaySeizureOutcome {
    GatewaySeizureKind kind;
    std::int32_t uplinkDelta, neuromancerDelta;
    bool operator==(const GatewaySeizureOutcome &) const = default;
};
// ContentSet outlives this owner. Each query uses a fresh selected VM and returns
// private semantic candidates; it grants no event, score, mail or UI authority.
class GatewaySeizureRule {
public:
    explicit GatewaySeizureRule(const ContentSet &content, ScriptCancellation cancellation = {});
    GatewaySeizureRule(const GatewaySeizureRule &) = delete;
    GatewaySeizureRule &operator=(const GatewaySeizureRule &) = delete;
    std::vector<GatewaySeizureDeadline> schedule(std::uint32_t now);
    std::int32_t warning(const GatewaySeizureFacts &facts, std::int32_t proximity);
    GatewaySeizureOutcome resolve(const GatewaySeizureFacts &facts);
    bool checkActive();
private:
    void active();
    void result(bool valid);
    std::vector<ScriptHostFunction> observations(const GatewaySeizureFacts &facts);
    ScriptValue invoke(std::string_view operation, std::span<const ScriptValue> arguments,
                       std::vector<ScriptHostFunction> hosts);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false, _running = false;
};
} // namespace HackerElite
