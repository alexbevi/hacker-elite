// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font_set.h"
#include "resources/detail.h"

#include <stdexcept>
#include <utility>

namespace HackerElite {

std::shared_ptr<const FontSet::Files> FontSet::prepareFiles(const std::vector<std::uint8_t> &bytes,
                                                           const Files &fallbacks) {
    if (fallbacks.size() > 15 || bytes.size() > Detail::maxResourceBytes)
        throw std::invalid_argument("Font set requires at most 16 faces and 64 MiB of source bytes");
    auto total = bytes.size();
    for (const auto &file : fallbacks) {
        if (file.size() > Detail::maxResourceBytes - total)
            throw std::invalid_argument("Font set input exceeds 64 MiB");
        total += file.size();
    }
    auto files = std::make_shared<Files>();
    files->reserve(1 + fallbacks.size());
    files->push_back(bytes);
    files->insert(files->end(), fallbacks.begin(), fallbacks.end());
    return files;
}

FontSet::FontSet(const std::vector<std::uint8_t> &bytes, const Files &fallbacks, PointSizes sizes)
    : FontSet(prepareFiles(bytes, fallbacks), sizes) {}

FontSet::FontSet(const FontSet &source, PointSizes sizes)
    : FontSet(source._files, sizes) {}

FontSet::FontSet(std::shared_ptr<const Files> files, PointSizes sizes)
    : _files(std::move(files)), _sizes(sizes) {
    for (std::size_t i = 0; i < _fonts.size(); ++i)
        _fonts[i] = std::make_unique<FontCascade>(*_files, _sizes[i]);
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
