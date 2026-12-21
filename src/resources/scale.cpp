// SPDX-License-Identifier: SGI-B-2.0

/*
 * SGI FREE SOFTWARE LICENSE B (Version 2.0, Sept. 18, 2008)
 * Copyright (C) 1991-2000 Silicon Graphics, Inc. All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice including the dates of first publication and
 * either this permission notice or a reference to
 * http://oss.sgi.com/projects/FreeB/
 * shall be included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
 * SILICON GRAPHICS, INC. BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
 * OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * Except as contained in this notice, the name of Silicon Graphics, Inc.
 * shall not be used in advertising or otherwise to promote the sale, use or
 * other dealings in this Software without prior written authorization from
 * Silicon Graphics, Inc.
 */

// RGBA8 adaptation of scale_internal/halveImage from Mesa GLU 9.0.3.
// See docs/evidence/image-transforms.md for provenance and native comparisons.

#include "resources/image.h"
#include "resources/detail.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace HackerElite {

Image Image::scaled(int newWidth, int newHeight) const {
    validate();
    if (newWidth <= 0 || newHeight <= 0)
        throw std::invalid_argument("Scaled image dimensions must be positive");
    const auto count = Detail::imageByteCount(static_cast<unsigned>(newWidth), static_cast<unsigned>(newHeight), "Scaled image");
    if (width == static_cast<unsigned>(newWidth) && height == static_cast<unsigned>(newHeight))
        return *this;
    Image result{static_cast<unsigned>(newWidth), static_cast<unsigned>(newHeight), {}};
    result.rgba.resize(count);
    const int oldWidth = static_cast<int>(width);
    const int oldHeight = static_cast<int>(height);

    // GLU normalizes byte channels to 16 bits before filtering, then keeps the high byte.
    if (oldWidth == newWidth * 2 && oldHeight == newHeight * 2) {
        for (int y = 0; y < newHeight; ++y) {
            for (int x = 0; x < newWidth; ++x) {
                const auto source = (static_cast<std::size_t>(y * 2) * width + x * 2) * 4;
                const auto target = (static_cast<std::size_t>(y) * newWidth + x) * 4;
                for (int c = 0; c < 4; ++c) {
                    const unsigned sum = rgba[source + c] + rgba[source + 4 + c]
                        + rgba[source + width * 4 + c] + rgba[source + width * 4 + 4 + c];
                    result.rgba[target + c] = static_cast<std::uint8_t>(((sum * 257 + 2) / 4) >> 8);
                }
            }
        }
        return result;
    }

    // GLU wraps edge samples. A filter footprint crosses each edge at most once.
    const auto wrap = [](int index, int extent) {
        if (index < 0)
            return index + extent;
        return index >= extent ? index - extent : index;
    };
    const float ratioX = static_cast<float>(oldWidth) / static_cast<float>(newWidth);
    // The shipped x87 scaler retains the vertical ratio beyond float precision.
    const double ratioY = static_cast<double>(oldHeight) / newHeight;
    for (int y = 0; y < newHeight; ++y) {
        const float centerY = static_cast<float>(ratioY * (y + 0.5));
        const float halfY = oldHeight > newHeight ? static_cast<float>(ratioY / 2) : 0.5f;
        const float lowY = centerY - halfY;
        const float highY = centerY + halfY;
        for (int x = 0; x < newWidth; ++x) {
            const float centerX = static_cast<float>(ratioX * (x + 0.5));
            const float halfX = oldWidth > newWidth ? ratioX / 2 : 0.5f;
            const float lowX = centerX - halfX;
            const float highX = centerX + halfX;
            std::array<float, 4> totals{};
            double area = 0;
            float positionY = lowY;
            for (int sy = static_cast<int>(std::floor(lowY)); positionY < highY; ++sy, positionY = static_cast<float>(sy)) {
                const float fractionY = std::min(highY, static_cast<float>(sy + 1)) - positionY;
                const auto row = static_cast<std::size_t>(wrap(sy, oldHeight)) * width;
                float positionX = lowX;
                for (int sx = static_cast<int>(std::floor(lowX)); positionX < highX; ++sx, positionX = static_cast<float>(sx)) {
                    const float fractionX = std::min(highX, static_cast<float>(sx + 1)) - positionX;
                    const double fraction = static_cast<double>(fractionX) * fractionY;
                    area += fraction;
                    const auto source = (row + wrap(sx, oldWidth)) * 4;
                    // Match the native wide product followed by a float accumulator store.
                    for (int c = 0; c < 4; ++c)
                        totals[c] = static_cast<float>(totals[c] + static_cast<double>(rgba[source + c] * 257) * fraction);
                }
            }
            const auto target = (static_cast<std::size_t>(y) * newWidth + x) * 4;
            for (int c = 0; c < 4; ++c) {
                // Bound accumulated roundoff before converting to an unsigned integer.
                const auto value = static_cast<unsigned>(std::clamp((totals[c] + 0.5) / area, 0.0, 65535.0));
                result.rgba[target + c] = static_cast<std::uint8_t>(value >> 8);
            }
        }
    }
    return result;
}

} // namespace HackerElite
