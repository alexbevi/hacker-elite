// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/onboarding_profile.h"
#include <array>
#include <vector>

namespace HackerElite::ProfileDetail {
inline constexpr std::array<std::uint8_t, 8> standaloneMagic{'H','E','O','N','B','D','0','1'};
inline constexpr std::size_t maxStandaloneSize = 256 * 1024;
bool standaloneRecord(std::span<const std::uint8_t> bytes);
// Validated in-memory transport, reused by the session record's nested profile.
std::vector<std::uint8_t> encodeStandalone(const OnboardingProfile &profile);
OnboardingReadResult decodeStandalone(std::span<const std::uint8_t> bytes, std::string_view name, OnboardingProfile &output);
}
