// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace HackerElite {
class SessionMail;
struct SessionState;
struct WorldEvent;
inline constexpr std::string_view gatewaySeizureTarget = "hacker-elite:world.gateway-seizure";
struct GatewaySeizureFacts {
    // Resolve requires the caller to resolve the named person first. Warning
    // observes the captured name without a person lookup or ID guard.
    bool player;
    std::int32_t capturedId;
    std::optional<std::int32_t> currentId;
};
enum class GatewaySeizureKind { None, Escaped, Disavowed };
struct GatewaySeizureOutcome {
    GatewaySeizureKind kind;
    std::int32_t uplinkDelta, neuromancerDelta;
    bool operator==(const GatewaySeizureOutcome &) const = default;
};
std::int32_t applyGatewayWarningProximity(const ContentSet &content, std::string_view target, std::int32_t proximity,
                                         std::int32_t increment,
                                         ScriptCancellation cancellation = {});
// ContentSet outlives this owner. Each query uses a fresh selected VM and returns
// private semantic candidates; it grants no event, score, mail or UI authority.
class GatewaySeizureRule {
public:
    GatewaySeizureRule(const ContentSet &content, std::string_view target, ScriptCancellation cancellation = {});
    GatewaySeizureRule(const GatewaySeizureRule &) = delete;
    GatewaySeizureRule &operator=(const GatewaySeizureRule &) = delete;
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
    std::string _target;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false, _running = false;
};

std::function<bool()> bindGatewaySeizureEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, SessionMail &mail, const WorldEvent &event,
    const ResolvedBehavior &handler, std::string_view target, ScriptCancellation cancellation);
} // namespace HackerElite
