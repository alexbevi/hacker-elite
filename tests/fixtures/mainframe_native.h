// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <string_view>

namespace HackerElite::Test::MainframeNative {
// GenerateCentralMainframe, Linux uplink.bin.x86 at 0x081587f0.
inline constexpr std::string_view password = "UserID / password verification", voice = "Voice Print Identification";
inline constexpr std::array pages{4, 5, 6};
} // namespace HackerElite::Test::MainframeNative
