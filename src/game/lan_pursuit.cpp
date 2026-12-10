// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/lan_pursuit.h"
#include "game/session_random.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.lan-pursuit";
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid LAN pursuit rule");
}
class Invocation {
  public:
    Invocation(const ContentSet &content, SessionRandomState seed, ScriptCancellation cancellation,
               std::vector<ScriptHostFunction> bindings = {})
        : random(seed), _cancellation(std::move(cancellation)) {
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto advance = exports.find("advance"), date = exports.find("investigation_date");
        require(selected.requirements.contains("lan-pursuit-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && advance != exports.end() && date != exports.end() &&
                advance->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer,
                    ScriptKind::Boolean, ScriptKind::Boolean, ScriptKind::Boolean} &&
                advance->second.result == ScriptKind::String &&
                date->second.arguments == std::vector{ScriptKind::Integer} &&
                date->second.result == ScriptKind::Integer);
        auto hosts = _math.bindings();
        hosts.push_back(_math.binary32StoreBinding());
        hosts.push_back({"random31", {}, ScriptKind::Integer, [this](auto) -> ScriptValue {
            require(_running); return std::int64_t(random.draw(0, INT32_MAX));
        }});
        hosts.insert(hosts.end(), std::make_move_iterator(bindings.begin()), std::make_move_iterator(bindings.end()));
        _script = content.activate(target, std::move(hosts), _cancellation);
    }
    ScriptValue invoke(std::string_view command, std::span<const ScriptValue> inputs) {
        _math.begin();
        _running = true;
        return _script->invoke(command, inputs, _cancellation);
    }
    SessionRandom random;
  private:
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _script;
    bool _running = false;
};
} // namespace

LanPursuitStep advanceLanPursuit(const ContentSet &content, const LanPursuit &before, std::uint32_t now,
        std::optional<std::uint32_t> current, bool sensitive, std::span<const std::uint32_t> path, SessionRandomState random,
        ScriptCancellation cancellation) {
    require(current ? !path.empty() : path.empty() && before.phase == LanPursuitPhase::Dormant);
    const auto elapsed = static_cast<std::uint32_t>(now - before.armedAt);
    const bool meeting = current && before.administrator == current;
    // The selected rule arms the timer. Until it expires, only a meeting can advance the pursuit.
    if ((before.phase == LanPursuitPhase::Dormant && !sensitive) ||
        (before.phase == LanPursuitPhase::Alert && elapsed < before.delay) ||
        (before.phase == LanPursuitPhase::Following && !meeting && elapsed < before.delay))
        return {before, random};
    const auto at = before.administrator ? std::ranges::find(path, *before.administrator) : path.end();
    const bool canAdvance = at != path.end() && at + 1 != path.end();
    constexpr std::array phases{"dormant", "alert", "following", "caught"};
    const std::array<ScriptValue, 6> args{std::string(phases.at(static_cast<unsigned>(before.phase))),
        std::int64_t(elapsed), std::int64_t(before.delay), sensitive, meeting, canAdvance};
    std::optional<std::uint32_t> wait;
    bool advancing = false;
    Invocation rule(content, random, std::move(cancellation), {
        {"wait_for", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
            const auto duration = std::get<std::int64_t>(values[0]);
            require(advancing && !wait && duration >= 0 && duration <= INT32_MAX);
            wait = static_cast<std::uint32_t>(duration);
            return {};
        }}
    });
    advancing = true;
    const auto action = std::get<std::string>(rule.invoke("advance", args));
    LanPursuitStep next{before, rule.random.state()};
    if (action == "none") {
        require(!wait);
    } else if (action == "alert") {
        require(before.phase == LanPursuitPhase::Dormant && wait);
        next.state = {LanPursuitPhase::Alert, {}, now, *wait};
    } else if (action == "follow") {
        require(before.phase == LanPursuitPhase::Alert && wait);
        next.state = {LanPursuitPhase::Following, path.front(), now, *wait};
        next.beginTrace = true;
    } else if (action == "restart") {
        require(before.phase == LanPursuitPhase::Following && wait);
        next.state = {LanPursuitPhase::Alert, before.administrator, now, *wait};
    } else if (action == "advance") {
        require(before.phase == LanPursuitPhase::Following && canAdvance && wait);
        next.state = {LanPursuitPhase::Following, *(at + 1), now, *wait};
    } else if (action == "meet") {
        require(before.phase == LanPursuitPhase::Following && before.administrator == current && !wait);
        next.state.phase = LanPursuitPhase::Caught;
    } else {
        require(action == "catch" && before.phase == LanPursuitPhase::Caught && !wait);
        next.caught = true;
    }
    return next;
}

LanInvestigationDate lanInvestigationDate(const ContentSet &content, std::uint32_t date, SessionRandomState random,
        ScriptCancellation cancellation) {
    Invocation rule(content, random, std::move(cancellation));
    const std::array<ScriptValue, 1> args{std::int64_t(date)};
    const auto result = std::get<std::int64_t>(rule.invoke("investigation_date", args));
    require(result > date && result <= UINT32_MAX);
    return {static_cast<std::uint32_t>(result), rule.random.state()};
}
} // namespace HackerElite
