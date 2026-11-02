// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font.h"

namespace HackerElite {

class FontCascade {
public:
    // Ordered, owned faces at one point size/DPI. No system-font discovery or live reload.
    FontCascade(std::vector<std::vector<std::uint8_t>> files, unsigned points, unsigned dpi = 96);
    FontCascade(const FontCascade &) = delete;
    FontCascade &operator=(const FontCascade &) = delete;
    std::size_t size() const { return _fonts.size(); }
    // Font slots in shaping results refer to this exact cascade. Borrowed until destruction.
    const Font &get(std::size_t slot) const;

private:
    std::vector<std::unique_ptr<Font>> _fonts;
};

} // namespace HackerElite
