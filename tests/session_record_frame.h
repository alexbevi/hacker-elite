// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <miniz.h>
#include <cstdint>
#include <string_view>
#include <vector>

namespace HackerElite::Test {
inline std::vector<std::uint8_t> wireTextFrame(std::string_view text) {
    std::vector<std::uint8_t> bytes{'H', 'E', 'S', 'E', 'S', 'S', '0', '1'};
    bytes.insert(bytes.end(), text.begin(), text.end());
    const std::uint32_t checksum = mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size());
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(checksum >> shift));
    return bytes;
}
}
