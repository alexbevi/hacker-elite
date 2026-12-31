// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_record.h"
#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

namespace HackerElite::SessionRecordCodec {
using Json = nlohmann::json;
inline constexpr unsigned baseRecordVersion = 62;
inline constexpr unsigned packRecordVersion = 147;
inline constexpr unsigned statelessEventRecordVersion = 148;
inline constexpr unsigned attachedEventRecordVersion = 149;
inline constexpr unsigned personLegalEventRecordVersion = 150;
inline constexpr unsigned retainedSceneOrderRecordVersion = 151;

[[noreturn]] inline void fail(SessionRecordCode code = SessionRecordCode::InvalidFields) { throw SessionRecordError(code); }
inline void require(bool condition) { if (!condition) fail(); }
template<class... OptionalKeys>
void fields(const Json &value, std::initializer_list<const char *> keys, OptionalKeys... optionalKeys) {
    const std::array<const char *, sizeof...(OptionalKeys)> extras{optionalKeys...};
    require(value.is_object());
    auto expected = keys.size();
    for (const auto key : extras) if (key) { ++expected; require(value.contains(key)); }
    require(value.size() == expected);
    for (const auto key : keys) require(value.contains(key));
}
inline std::uint32_t unsigned32(const Json &value) {
    require(value.is_number_unsigned() && value <= UINT32_MAX);
    return value.get<std::uint32_t>();
}
inline std::int64_t signed64(const Json &value) {
    require(value.is_number_integer() && (!value.is_number_unsigned() || value.get<std::uint64_t>() <= INT64_MAX));
    return value.get<std::int64_t>();
}
inline std::int32_t signed32(const Json &value) {
    const auto number = signed64(value);
    require(number >= INT32_MIN && number <= INT32_MAX);
    return static_cast<std::int32_t>(number);
}
inline bool boolean(const Json &value) { require(value.is_boolean()); return value.get<bool>(); }
inline std::string boundedString(const Json &value, std::size_t maximum) {
    require(value.is_string());
    const auto &text = value.get_ref<const std::string &>();
    require(text.size() <= maximum && text.find('\0') == text.npos);
    return text;
}
inline std::string string(const Json &value) { return boundedString(value, 32768); }
template<class F> auto array(const Json &value, F decode, std::size_t maximum = 256) {
    require(value.is_array() && value.size() <= maximum);
    std::vector<decltype(decode(value))> result;
    result.reserve(value.size());
    for (const auto &item : value) result.push_back(decode(item));
    return result;
}

Json textJson(const SessionText &value);
SessionText text(const Json &value, unsigned version, bool leaf = false);
Json exchangeJson(const GatewayExchange &order);
GatewayExchange exchangeValue(const Json &value, unsigned version);
Json hardwareJson(const HardwareOrder &order);
HardwareOrder hardwareValue(const Json &value, unsigned version);
Json robberyJson(const BankRobberyEventData &value);
BankRobberyEventData robberyValue(const Json &value);
Json plotSceneJson(PlotScene scene);
PlotScene plotSceneValue(const Json &value);
Json packPayloadValue(std::string_view payload);

Json scheduleJson(const WorldSchedule &schedule);
WorldSchedule scheduleValue(const Json &value, unsigned version);
void validateLegacyWorldEvent(const WorldEvent &event);
unsigned scheduleRecordVersion(const std::optional<WorldSchedule> &value);
} // namespace HackerElite::SessionRecordCodec
