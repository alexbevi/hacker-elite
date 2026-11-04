// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/startup_policy.h"
#include <array>
#include <limits>

namespace HackerElite {
namespace {
std::unique_ptr<BehaviorInstance> activate(const ContentSet &content, const ScriptCancellation &cancellation) {
    constexpr auto target = "org.hackerelite.base:onboarding.startup";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto choose = exports.find("choose"), after = exports.find("after");
    if (!selected.requirements.contains("onboarding-startup-v1") || selected.declaration.stateSchema ||
        exports.size() != 2 || choose == exports.end() ||
        choose->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::Integer} ||
        choose->second.result != ScriptKind::Boolean || after == exports.end() ||
        after->second.arguments != std::vector{ScriptKind::String} || after->second.result != ScriptKind::Boolean)
        throw std::runtime_error("Startup requires onboarding-startup-v1 and transient choose/after exports");
    return content.activate(target, {}, cancellation);
}
const char *eventName(StartupTransition transition) {
    switch (transition) {
    case StartupTransition::NewUser:
        return "new-user";
    case StartupTransition::ReturnToLogin:
        return "return-to-login";
    case StartupTransition::Resume:
        return "resume";
    case StartupTransition::GatewayConnected:
        return "gateway-connected";
    case StartupTransition::GatewayBooted:
        return "gateway-booted";
    case StartupTransition::Logoff:
        return "logoff";
    }
    throw std::invalid_argument("Unknown startup transition");
}
} // namespace
bool chooseFirstTime(const ContentSet &content, std::optional<bool> saved, std::optional<std::size_t> rosterCount,
                     ScriptCancellation cancellation) {
    if (saved.has_value() == rosterCount.has_value() ||
        (rosterCount && *rosterCount > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())))
        throw std::invalid_argument("Startup needs a saved flag or an observed roster count");
    auto instance = activate(content, cancellation);
    const std::array<ScriptValue, 2> args{std::int64_t{saved ? (*saved ? 1 : 0) : -1},
                                          rosterCount ? static_cast<std::int64_t>(*rosterCount) : std::int64_t{-1}};
    const auto result = std::get<bool>(instance->invoke("choose", args, cancellation));
    if (cancellation && cancellation->load())
        throw std::runtime_error("Startup cancelled");
    return result;
}
bool firstTimeAfter(const ContentSet &content, StartupTransition transition, ScriptCancellation cancellation) {
    auto instance = activate(content, cancellation);
    const std::array<ScriptValue, 1> args{std::string(eventName(transition))};
    const auto result = std::get<bool>(instance->invoke("after", args, cancellation));
    if (cancellation && cancellation->load())
        throw std::runtime_error("Startup transition cancelled");
    return result;
}
} // namespace HackerElite
