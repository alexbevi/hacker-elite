// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"
#include "resources/detail.h"

#include <cmath>
#include <stdexcept>

namespace HackerElite {

void Image::validate() const {
    if (rgba.size() != Detail::imageByteCount(width, height, "Image"))
        throw std::invalid_argument("Image dimensions do not match RGBA payload");
}

void Image::setAlpha(float opacity) {
    validate();
    if (!std::isfinite(opacity) || opacity < 0 || opacity > 1)
        throw std::invalid_argument("Image opacity must be finite and between 0 and 1");
    // The native x87 product stays wider than float before truncation.
    const auto alpha = static_cast<std::uint8_t>(static_cast<double>(opacity) * 255.0);
    for (std::size_t i = 3; i < rgba.size(); i += 4)
        rgba[i] = alpha;
}

} // namespace HackerElite
