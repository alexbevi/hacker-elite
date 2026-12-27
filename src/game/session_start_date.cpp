// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"
#include "game/mission_generation.h"

#include <array>
#include <algorithm>
#include <exception>
#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "hacker-elite:session.start-date";
constexpr char warmupFeature[] = "session-world-warm-up-v1";

std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    if (number < std::numeric_limits<std::int32_t>::min() || number > std::numeric_limits<std::int32_t>::max())
        throw std::runtime_error("session-start-date argument exceeds signed 32-bit range");
    return static_cast<std::int32_t>(number);
}

std::uint32_t dateSeconds(const ScriptValue &value) {
    const auto seconds = std::get<std::int64_t>(value);
    if (seconds <= 0 || seconds > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Session start-date provider returned an invalid session date");
    return static_cast<std::uint32_t>(seconds);
}

struct WarmupCommands {
    SessionState &state;
    const std::function<void()> &update;
    const std::function<void(bool)> &starter;

    void at(const ScriptValue &date) const {
        const auto next = dateSeconds(date);
        if (next < state.date) throw std::runtime_error("Opening calendar moved backwards");
        state.date = next;
    }
};

SessionStartDate invokeDateRule(const ContentSet &content, SessionRandom random, std::string_view command,
                                ScriptCancellation cancellation, const WarmupCommands *warmup = nullptr,
                                std::optional<std::int32_t> *openingRank = nullptr) {
    const auto selected = content.behavior(behavior);
    const bool supportsWarmup = selected.requirements.contains(warmupFeature);
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments) {
        const auto found = selected.declaration.exports.find(name);
        return found != selected.declaration.exports.end() && found->second.arguments == arguments &&
            found->second.result == ScriptKind::Integer;
    };
    if (!selected.requirements.contains("session-start-date-v1"))
        throw std::runtime_error("Session start-date provider '" + selected.provider + "' requires session-start-date-v1");
    if (!matches("choose", {}) ||
        selected.declaration.exports.size() != (supportsWarmup ? 3 : 1) ||
        (supportsWarmup && (!matches("opening", {}) || !matches("warm_up", {ScriptKind::Integer}))) ||
        (command != "choose" && !supportsWarmup))
        throw std::runtime_error("Invalid session start-date contract from '" + selected.provider + "'");

    bool invoking = false;
    std::exception_ptr childFailure;
    const auto requireCall = [&] {
        if (!invoking) throw std::runtime_error("Session start-date hosts require an active call");
        if (cancellation && cancellation->load()) throw std::runtime_error("Session start-date choice cancelled");
    };
    const auto apply = [&](const ScriptValue &date, auto action) -> ScriptValue {
        requireCall();
        if (!warmup) throw std::runtime_error("World operations require an opening candidate");
        if (childFailure) std::rethrow_exception(childFailure);
        try {
            warmup->at(date);
            return action();
        } catch (...) {
            childFailure = std::current_exception();
            throw;
        }
    };
    std::vector<ScriptHostFunction> hosts{
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                requireCall();
                if (command == "opening") throw std::runtime_error("Opening date must not draw randomness");
                if (warmup) random = SessionRandom(warmup->state.randomSeed);
                const auto value = random.draw(integer(arguments[0]), integer(arguments[1]));
                if (warmup) warmup->state.randomSeed = random.state();
                return std::int64_t(value);
            }},
        {"date", std::vector<ScriptKind>(6, ScriptKind::Integer), ScriptKind::Integer,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                requireCall();
                const auto date = GameDate::fromFields({integer(arguments[0]), integer(arguments[1]),
                    integer(arguments[2]), integer(arguments[3]), integer(arguments[4]), integer(arguments[5])});
                if (!date) throw std::runtime_error("Session start-date invalid calendar fields");
                return std::int64_t(date->seconds());
            }}
    };
    if (supportsWarmup) {
        hosts.push_back({"opening_rank", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                requireCall();
                const auto rank = integer(arguments[0]);
                if (!openingRank || *openingRank || rank < 0 || rank > 16)
                    throw std::runtime_error("Invalid opening Player rank");
                *openingRank = rank;
                return {};
            }});
        hosts.push_back({"world_update", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                return apply(arguments[0], [&] {
                    warmup->update();
                    return std::int64_t(warmup->state.date);
                });
            }});
        hosts.push_back({"starter", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                return apply(arguments[0], [&]() -> ScriptValue {
                    warmup->starter(std::get<bool>(arguments[1]));
                    return {};
                });
            }});
    }
    auto instance = content.activate(behavior, std::move(hosts), cancellation);
    const std::array<ScriptValue, 1> arguments{std::int64_t(warmup ? warmup->state.date : 0)};
    invoking = true;
    ScriptValue result;
    try {
        result = instance->invoke(command, warmup ? std::span<const ScriptValue>(arguments) :
            std::span<const ScriptValue>{}, cancellation);
    } catch (...) {
        if (childFailure) std::rethrow_exception(childFailure);
        throw;
    }
    if (childFailure) std::rethrow_exception(childFailure);
    invoking = false;
    if (cancellation && cancellation->load()) throw std::runtime_error("Session start-date choice cancelled");
    return {GameDate(dateSeconds(result)), random, selected.provider};
}
}

SessionStartDate chooseSessionStartDate(const ContentSet &content, SessionRandom random,
                                       ScriptCancellation cancellation) {
    return invokeDateRule(content, random, "choose", std::move(cancellation));
}

bool usesWorldWarmup(const ContentSet &content, ScriptCancellation cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.opening-mode";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto mode = exports.find("mode");
    if (!selected.requirements.contains("session-opening-mode-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || mode == exports.end() || mode->second.result != String ||
        !std::ranges::equal(mode->second.arguments, std::array{Boolean, Boolean}))
        throw std::runtime_error("Invalid session opening mode contract");

    const bool calendar = content.behavior(behavior).requirements.contains(warmupFeature);
    const bool starter = content.behavior(missionGenerationTarget).requirements.contains("starter-missions-v1");
    const std::array<ScriptValue, 2> args{calendar, starter};
    const auto rule = content.activate(target, {}, cancellation);
    const auto choice = std::get<std::string>(rule->invoke("mode", args, cancellation));
    if (choice == "date-only") return false;
    if (choice == "warm-up" && calendar && starter) return true;
    throw std::runtime_error("Session opening policy selected an unavailable mode");
}

OpeningWorldFacts openingWorldFacts(const ContentSet &content, ScriptCancellation cancellation) {
    std::optional<std::int32_t> rank;
    const auto date = invokeDateRule(content, SessionRandom(0), "opening", std::move(cancellation), nullptr, &rank).date;
    if (!rank) throw std::runtime_error("Opening calendar omitted the Player rank");
    return {date, *rank};
}

void runWorldWarmup(const ContentSet &content, SessionState &state,
                    const std::function<void()> &update, const std::function<void(bool)> &starter,
                    ScriptCancellation cancellation) {
    const WarmupCommands commands{state, update, starter};
    const auto result = invokeDateRule(content, SessionRandom(state.randomSeed), "warm_up",
                                       std::move(cancellation), &commands);
    commands.at(std::int64_t(result.date.seconds()));
}
} // namespace HackerElite
