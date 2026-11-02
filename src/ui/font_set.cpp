// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font_set.h"

#include <stdexcept>

namespace HackerElite {

FontSet::FontSet(const std::vector<std::uint8_t> &bytes) {
    constexpr unsigned points[] = {7, 8, 12};
    for (std::size_t i = 0; i < _fonts.size(); ++i)
        _fonts[i] = std::make_unique<Font>(bytes, points[i]);
}

const Font &FontSet::get(FontRole role) const {
    const auto index = static_cast<std::size_t>(role);
    if (index >= _fonts.size())
        throw std::invalid_argument("Unknown font role");
    return *_fonts[index];
}

} // namespace HackerElite
