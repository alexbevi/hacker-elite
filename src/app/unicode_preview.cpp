// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/unicode_preview.h"
#include "app/font_options.h"
#include "resources/detail.h"

#include <algorithm>
#include <charconv>
#include <cmath>

namespace HackerElite {
namespace {

std::filesystem::path path(std::string_view value) {
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

std::vector<std::vector<std::uint8_t>> readFonts(int argc, char *const argv[], int first) {
    std::vector<std::filesystem::path> paths{path(argv[first + 2])};
    for (int i = first + 8; i < argc; i += 2) {
        if (std::string_view(argv[i]) != "--fallback" || i + 1 == argc)
            throw std::invalid_argument("Unicode preview expects --fallback FONT_FILE");
        if (paths.size() == 16) throw std::invalid_argument("Font cascade requires 1..16 explicit faces");
        paths.push_back(path(argv[i + 1]));
    }
    std::vector<std::vector<std::uint8_t>> files;
    std::size_t total = 0;
    for (const auto &file : paths) {
        auto bytes = Detail::readFile(file, Detail::maxResourceBytes - total);
        total += bytes.size();
        files.push_back(std::move(bytes));
    }
    return files;
}

ParagraphDirection direction(std::string_view value) {
    if (value == "ltr") return ParagraphDirection::LeftToRight;
    if (value == "rtl") return ParagraphDirection::RightToLeft;
    if (value == "auto-ltr") return ParagraphDirection::AutoLeftToRight;
    if (value == "auto-rtl") return ParagraphDirection::AutoRightToLeft;
    throw std::invalid_argument("Base direction must be ltr, rtl, auto-ltr or auto-rtl");
}

} // namespace

UnicodePreview::UnicodePreview(int argc, char *const argv[], int first)
    : fonts(readFonts(argc, argv, first), parseFontNumber(argv[first + 3], 10)) {
    const std::string_view value(argv[first + 6]);
    unsigned requestedWidth = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), requestedWidth);
    if (error != std::errc{} || end != value.data() + value.size() || !requestedWidth || requestedWidth > 32767)
        throw std::invalid_argument("Unicode preview width requires 1..32767 pixels");
    width = static_cast<int>(requestedWidth);
    const IcuData data(path(argv[first + 1]));
    const auto bytes = Detail::readFile(path(argv[first + 7]), 1024 * 1024);
    lines = TextParagraph(data, {bytes.begin(), bytes.end()}, direction(argv[first + 4]))
        .wrap(fonts, argv[first + 5], width * 64);
    float above = 0, below = 0, height = 1;
    for (std::size_t i = 0; i < fonts.size(); ++i) {
        const auto &metrics = fonts.get(i).metrics();
        above = std::max(above, metrics.ascent);
        below = std::max(below, -metrics.descent);
        height = std::max(height, metrics.height);
    }
    height = std::max(height, std::ceil(above) + std::ceil(below));
    if (height > 32767) throw std::runtime_error("Unicode preview font line height exceeds 32767 pixels");
    ascent = static_cast<int>(std::ceil(above));
    lineHeight = static_cast<int>(std::ceil(height));
}

} // namespace HackerElite
