// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font_cascade.h"

#include <array>

namespace HackerElite {

enum class FontRole { Small, Medium, Large };

class FontSet {
public:
    using PointSizes = std::array<unsigned, 3>;
    static constexpr PointSizes bootstrapSizes{7, 8, 12};
    explicit FontSet(const std::vector<std::uint8_t> &bytes,
                     const std::vector<std::vector<std::uint8_t>> &fallbacks = {}, PointSizes sizes = bootstrapSizes);
    FontSet(const FontSet &source, PointSizes sizes);
    FontSet(const FontSet &) = delete;
    FontSet &operator=(const FontSet &) = delete;
    // Immutable set. Screens and their prepared text borrow these faces until destruction.
    PointSizes pointSizes() const { return _sizes; }
    const Font &get(FontRole role) const;
    const FontCascade &cascade(FontRole role) const;

private:
    using Files = std::vector<std::vector<std::uint8_t>>;
    static std::shared_ptr<const Files> prepareFiles(const std::vector<std::uint8_t> &bytes, const Files &fallbacks);
    FontSet(std::shared_ptr<const Files> files, PointSizes sizes);

    std::shared_ptr<const Files> _files;
    PointSizes _sizes;
    std::array<std::unique_ptr<FontCascade>, 3> _fonts;
};

} // namespace HackerElite
