// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace HackerElite {

struct Image {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // Top-left RGBA8 pixels. Associated colour samples remain premultiplied.
    std::vector<std::uint8_t> rgba;

    void validate() const;
    void setAlpha(float opacity);
    Image scaled(int newWidth, int newHeight) const;
};

Image decodeTiff(std::span<const std::uint8_t> bytes, std::string_view source);

} // namespace HackerElite
