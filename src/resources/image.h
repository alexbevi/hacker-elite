// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace HackerElite {

struct Image {
    std::uint32_t width;
    std::uint32_t height;
    // Top-left RGBA8 pixels. Associated colour samples remain premultiplied.
    std::vector<std::uint8_t> rgba;
};

Image decodeTiff(std::span<const std::uint8_t> bytes, std::string_view source);

} // namespace HackerElite
