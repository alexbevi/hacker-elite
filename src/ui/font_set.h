// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font.h"

#include <array>

namespace HackerElite {

enum class FontRole { Small, Medium, Large };

class FontSet {
public:
    explicit FontSet(const std::vector<std::uint8_t> &bytes);
    FontSet(const FontSet &) = delete;
    FontSet &operator=(const FontSet &) = delete;
    // Immutable startup set; references last until destruction. No live reload.
    const Font &get(FontRole role) const;

private:
    std::array<std::unique_ptr<Font>, 3> _fonts;
};

} // namespace HackerElite
