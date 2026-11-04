// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"

#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr std::string_view behavior = "org.hackerelite.base:session.start-date";

std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    if (number < std::numeric_limits<std::int32_t>::min() || number > std::numeric_limits<std::int32_t>::max())
        throw std::runtime_error("session-start-date-v1 argument exceeds signed 32-bit range");
    return static_cast<std::int32_t>(number);
}
}

SessionStartDate chooseSessionStartDate(const ContentSet &content, SessionRandom random,
                                      ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("choose");
    if (!selected.requirements.contains("session-start-date-v1") || selected.declaration.exports.size() != 1
        || operation == selected.declaration.exports.end() || !operation->second.arguments.empty()
        || operation->second.result != ScriptKind::Integer)
        throw std::runtime_error("Session start-date provider '" + selected.provider
            + "' requires session-start-date-v1 and exactly choose() -> integer");
    bool invoking = false;
    const auto requireCall = [&] {
        if (!invoking) throw std::runtime_error("session-start-date-v1 hosts require an active choose call");
    };
    // The instance cannot escape this function and is destroyed before these borrowed locals.
    auto instance = content.activate(behavior, {
        {"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                requireCall();
                return std::int64_t(random.draw(integer(arguments[0]), integer(arguments[1])));
            }},
        {"date", std::vector<ScriptKind>(6, ScriptKind::Integer), ScriptKind::Integer,
            [&](std::span<const ScriptValue> arguments) -> ScriptValue {
                requireCall();
                const auto date = GameDate::fromFields({integer(arguments[0]), integer(arguments[1]),
                    integer(arguments[2]), integer(arguments[3]), integer(arguments[4]), integer(arguments[5])});
                if (!date) throw std::runtime_error("session-start-date-v1 invalid calendar fields");
                return std::int64_t(date->seconds());
            }}
    }, cancellation);
    ScriptValue result;
    {
        struct Invocation {
            bool &active;
            explicit Invocation(bool &value) : active(value) { active = true; }
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { active = false; }
        } call(invoking);
        result = instance->invoke("choose", {}, cancellation);
    }
    if (cancellation && cancellation->load()) throw std::runtime_error("Session start-date choice cancelled");
    const auto seconds = std::get<std::int64_t>(result);
    if (seconds <= 0 || seconds > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Session start-date provider '" + selected.provider + "' returned an invalid session date");
    return {GameDate(static_cast<std::uint32_t>(seconds)), random, selected.provider};
}

} // namespace HackerElite
