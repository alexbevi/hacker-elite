// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/obituary.h"
#include "game/player_financial.h"
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:world.obituary";
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid obituary facts or result");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX);
    return std::int32_t(n);
}
}
SessionObituary prepareObituary(const ContentSet &content, const ObituaryFacts &facts,
                               ScriptCancellation cancellation) {
    require(facts.date && !facts.handle.empty() && facts.handle.size() <= 127 &&
            facts.handle.find('\0') == std::string::npos);
    (void)nlohmann::json(facts.handle).dump();
    (void)formatSessionText(content, "en", facts.reason);
    const auto selected = content.behavior(behavior);
    require(selected.requirements.contains("obituary-v1") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 1);
    const auto entry = selected.declaration.exports.find("evaluate");
    require(entry != selected.declaration.exports.end() && entry->second.arguments.empty() &&
            entry->second.result == ScriptKind::Nil);
    bool running = false;
    const auto active = [&] { require(running && (!cancellation || !cancellation->load())); };
    std::optional<SessionObituary> result;
    std::vector<ScriptHostFunction> hosts{
        {"fact", {ScriptKind::String}, ScriptKind::Integer, [&](std::span<const ScriptValue> args) -> ScriptValue {
            active();
            const auto &name = std::get<std::string>(args[0]);
            for (const auto &[key, value] : std::array{
                    std::pair{"balance", facts.balance}, std::pair{"uplink", facts.uplink},
                    std::pair{"neuromancer", facts.neuromancer}, std::pair{"special_missions", facts.specialMissions},
                    std::pair{"lives_ruined", facts.livesRuined}, std::pair{"systems_destroyed", facts.systemsDestroyed},
                    std::pair{"high_security_hacks", facts.highSecurityHacks}, std::pair{"uplink_score", facts.uplinkScore},
                    std::pair{"gateway_value", facts.gatewayValue}})
                if (name == key) return std::int64_t(value);
            throw std::runtime_error("Unknown obituary fact");
        }},
        {"warez", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts.warez;
        }},
        {"capture", std::vector(8, ScriptKind::Integer), ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!result);
                result = SessionObituary{facts.handle, facts.date, facts.reason,
                    integer(args[0]), integer(args[1]), integer(args[2]), integer(args[3]),
                    integer(args[4]), integer(args[5]), integer(args[6]), integer(args[7]), facts.demo, facts.warez};
                return {};
            }}
    };
    try {
        auto instance = content.activate(behavior, std::move(hosts), cancellation);
        running = true;
        (void)instance->invoke("evaluate", {}, cancellation);
        active(); require(result.has_value());
        return std::move(*result);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Obituary policy failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Obituary policy failed: " + selected.provider);
    }
}
SessionObituary captureObituary(const ContentSet &content, const SessionState &state,
                               SessionText reason, ScriptCancellation cancellation) {
    state.validate(content);
    require(state.progress && state.highSecurityHacks && state.mail && state.gateway.definitionValue);
    const auto balance = playerBalance(content, state, cancellation);
    const ObituaryFacts facts{
        state.profile.registration.name, state.date, std::move(reason), balance,
        std::int32_t(state.uplinkRating), std::int32_t(state.neuromancerRating),
        state.progress->legacySpecialMask(), state.progress->livesRuined, state.progress->systemsDestroyed,
        *state.highSecurityHacks, state.mail->uplinkScore, *state.gateway.definitionValue,
        state.obituary && state.obituary->demo, state.obituary && state.obituary->warez};
    auto result = prepareObituary(content, facts, cancellation);
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Obituary capture cancelled");
    return result;
}
} // namespace HackerElite
