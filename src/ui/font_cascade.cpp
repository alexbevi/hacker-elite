// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font_cascade.h"
#include "resources/detail.h"

#include <utility>

namespace HackerElite {

FontCascade::FontCascade(std::vector<std::vector<std::uint8_t>> files, unsigned points, unsigned dpi) {
    if (files.empty() || files.size() > 16)
        throw std::invalid_argument("Font cascade requires 1..16 explicit faces");
    std::size_t total = 0;
    for (const auto &file : files) {
        if (file.size() > Detail::maxResourceBytes - total)
            throw std::invalid_argument("Font cascade input exceeds 64 MiB");
        total += file.size();
    }
    for (auto &file : files) {
        auto font = std::make_unique<Font>(std::move(file), points, dpi);
        font->shapeRun("", {TextDirection::LeftToRight, "Latn", "und"});
        _fonts.push_back(std::move(font));
    }
}

const Font &FontCascade::get(std::size_t slot) const {
    if (slot >= _fonts.size()) throw std::out_of_range("Font cascade slot exceeds face count");
    return *_fonts[slot];
}

} // namespace HackerElite
