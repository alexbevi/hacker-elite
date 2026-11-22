// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font_set.h"
#include "resources/detail.h"

#include <stdexcept>

namespace HackerElite {

FontSet::FontSet(const std::vector<std::uint8_t> &bytes, const std::vector<std::vector<std::uint8_t>> &fallbacks,
                 int pointAdjustment) {
    if (fallbacks.size() > 15 || bytes.size() > Detail::maxResourceBytes)
        throw std::invalid_argument("Font set requires at most 16 faces and 64 MiB of source bytes");
    auto total = bytes.size();
    for (const auto &file : fallbacks) {
        if (file.size() > Detail::maxResourceBytes - total)
            throw std::invalid_argument("Font set input exceeds 64 MiB");
        total += file.size();
    }
    std::vector<std::vector<std::uint8_t>> files{bytes};
    files.insert(files.end(), fallbacks.begin(), fallbacks.end());
    if (pointAdjustment < -1 || pointAdjustment > 1)
        throw std::invalid_argument("Unsupported font point adjustment");
    constexpr int points[] = {7, 8, 12};
    for (std::size_t i = 0; i < _fonts.size(); ++i)
        _fonts[i] = std::make_unique<FontCascade>(files, points[i] + pointAdjustment);
}

const Font &FontSet::get(FontRole role) const {
    return cascade(role).get(0);
}

const FontCascade &FontSet::cascade(FontRole role) const {
    const auto index = static_cast<std::size_t>(role);
    if (index >= _fonts.size())
        throw std::invalid_argument("Unknown font role");
    return *_fonts[index];
}

} // namespace HackerElite
