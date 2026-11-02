// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite::Detail {

inline constexpr std::uint64_t maxArchiveBytes = 256 * 1024 * 1024;
inline constexpr std::uint64_t maxResourceBytes = 64 * 1024 * 1024;

std::string pathString(const std::filesystem::path &path);
std::string normalizeResourceName(std::string_view name, const std::string &context);
std::vector<std::uint8_t> readFile(const std::filesystem::path &path, std::uint64_t limit);
std::size_t imageByteCount(std::uint32_t width, std::uint32_t height, std::string_view context);

} // namespace HackerElite::Detail
