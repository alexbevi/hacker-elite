// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <string_view>

namespace HackerElite::Test::MainframeNative {
// GenerateCentralMainframe, Linux uplink.bin.x86 at 0x081587f0.
struct Option { std::string_view label; int page, security; };
inline constexpr std::string_view subtitle = "Central Mainframe Main Menu";
inline constexpr std::string_view password = "UserID / password verification", voice = "Voice Print Identification";
inline constexpr std::array options{
    Option{" File Server",4,3}, Option{"View logs",5,1}, Option{"Console",6,1}};
} // namespace HackerElite::Test::MainframeNative
