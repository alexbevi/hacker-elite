// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <span>
#include <stdexcept>

namespace HackerElite {
inline constexpr std::size_t maxSessionRecordBytes = 4 * 1024 * 1024;
enum class SessionRecordCode {
    UnsupportedFormat, SizeLimit, Checksum, Version, InvalidFields,
    AgentMismatch, UnsupportedState
};
const char *sessionRecordCode(SessionRecordCode code);
class SessionRecordError : public std::runtime_error {
public:
    explicit SessionRecordError(SessionRecordCode code);
    SessionRecordCode code() const { return _code; }
private:
    SessionRecordCode _code;
};
class MissingMissionDefinition : public std::runtime_error {
public:
    explicit MissingMissionDefinition(std::string_view id);
};

void upgradeLegacyWorldSchedule(WorldSchedule &schedule);

// Records require a nonzero saved generation. Neither operation executes rules,
// mutates caller state nor writes files. Record bytes contain private credentials.
// Encoding also requires a prepared interest deadline. Older decoding retains
// an unknown deadline until explicit selected preparation.
std::vector<std::uint8_t> encodeSessionRecord(const SessionState &state, const ContentSet &content);
SessionState decodeSessionRecord(std::span<const std::uint8_t> bytes,
                                const OnboardingProfile &expected, const ContentSet &content);
}
