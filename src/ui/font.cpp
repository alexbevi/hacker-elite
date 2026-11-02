// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace HackerElite {
namespace {

void check(FT_Error error, const char *operation) {
    if (error) {
        const auto message = FT_Error_String(error);
        throw std::runtime_error(std::string(operation) + ": " + (message ? message : "FreeType error")
                                 + " (" + std::to_string(error) + ")");
    }
}

void validateCodepoint(char32_t codepoint) {
    if (codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff))
        throw std::invalid_argument("Font lookup requires a Unicode scalar value");
}

float pixels(FT_Pos value) {
    const double result = static_cast<double>(value) / 64;
    if (std::abs(result) > 32767)
        throw std::runtime_error("Font glyph metric exceeds the coordinate limit");
    return static_cast<float>(result);
}

int coordinate(double value) {
    if (!std::isfinite(value) || value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw std::runtime_error("Text layout exceeds the coordinate limit");
    return static_cast<int>(value);
}

} // namespace

struct Font::Impl {
    std::vector<std::uint8_t> bytes;
    std::unique_ptr<std::remove_pointer_t<FT_Library>, decltype(&FT_Done_FreeType)> library{nullptr, FT_Done_FreeType};
    std::unique_ptr<std::remove_pointer_t<FT_Face>, decltype(&FT_Done_Face)> face{nullptr, FT_Done_Face};
    FontMetrics metrics{};
    std::unordered_map<FT_UInt, Glyph> glyphs;
    std::size_t maskBytes = 0;

    Impl(std::vector<std::uint8_t> input, unsigned points, unsigned dpi) : bytes(std::move(input)) {
        if (bytes.empty() || bytes.size() > Detail::maxResourceBytes)
            throw std::invalid_argument("Font input must be nonempty and at most 64 MiB");
        if (!points || points > 256 || !dpi || dpi > 600)
            throw std::invalid_argument("Font size requires 1..256 points and 1..600 DPI");
        FT_Library rawLibrary = nullptr;
        check(FT_Init_FreeType(&rawLibrary), "Initialize fonts");
        library.reset(rawLibrary);
        FT_Face rawFace = nullptr;
        check(FT_New_Memory_Face(library.get(), bytes.data(), static_cast<FT_Long>(bytes.size()), 0, &rawFace), "Open font");
        face.reset(rawFace);
        if (!FT_IS_SCALABLE(face) || !FT_HAS_HORIZONTAL(face))
            throw std::runtime_error("Font requires scalable horizontal outlines");
        check(FT_Select_Charmap(face.get(), FT_ENCODING_UNICODE), "Select font character map");
        check(FT_Set_Char_Size(face.get(), 0, points * 64, dpi, dpi), "Set font size");
        const auto &size = face->size->metrics;
        metrics = {points, dpi, size.x_ppem, size.y_ppem, pixels(size.ascender), pixels(size.descender), pixels(size.height)};
        loadGlyph(0);
    }

    const Glyph &loadGlyph(FT_UInt index) {
        if (const auto found = glyphs.find(index); found != glyphs.end())
            return found->second;
        if (glyphs.size() >= 65536)
            throw std::runtime_error("Font glyph cache exceeds 65536 entries");
        check(FT_Load_Glyph(face.get(), index, FT_LOAD_TARGET_MONO), "Load font glyph");
        const auto slot = face->glyph;
        if (slot->format != FT_GLYPH_FORMAT_OUTLINE)
            throw std::runtime_error("Font glyph requires an outline");
        FT_BBox bounds{};
        FT_Outline_Get_CBox(&slot->outline, &bounds);
        Glyph result{index, pixels(bounds.xMin), pixels(bounds.yMin), pixels(bounds.xMax), pixels(bounds.yMax),
                     pixels(slot->advance.x), 0, 0, 0, 0, {}};
        check(FT_Render_Glyph(slot, FT_RENDER_MODE_MONO), "Rasterize font glyph");
        const auto &bitmap = slot->bitmap;
        if (bitmap.pixel_mode != FT_PIXEL_MODE_MONO || bitmap.width > 32767 || bitmap.rows > 32767
            || std::uint64_t{bitmap.width} * bitmap.rows > Detail::maxResourceBytes - maskBytes)
            throw std::runtime_error("Font glyph mask exceeds the 64 MiB cache limit or is not monochrome");
        result.left = slot->bitmap_left;
        result.top = slot->bitmap_top;
        result.width = bitmap.width;
        result.height = bitmap.rows;
        result.mask.resize(static_cast<std::size_t>(bitmap.width) * bitmap.rows);
        for (unsigned y = 0; bitmap.width && y < bitmap.rows; ++y) {
            // FreeType pitch is the signed offset for moving down one bitmap row.
            const auto row = bitmap.buffer + static_cast<std::ptrdiff_t>(y) * bitmap.pitch;
            for (unsigned x = 0; x < bitmap.width; ++x)
                result.mask[static_cast<std::size_t>(y) * bitmap.width + x] = (row[x / 8] & (0x80 >> (x % 8))) ? 255 : 0;
        }
        const auto entry = glyphs.emplace(index, std::move(result)).first;
        maskBytes += entry->second.mask.size();
        return entry->second;
    }
};

Font::Font(std::vector<std::uint8_t> bytes, unsigned points, unsigned dpi)
    : _impl(std::make_unique<Impl>(std::move(bytes), points, dpi)) {}

Font::~Font() = default;

const FontMetrics &Font::metrics() const {
    return _impl->metrics;
}

const Glyph &Font::glyph(char32_t codepoint) const {
    validateCodepoint(codepoint);
    return _impl->loadGlyph(FT_Get_Char_Index(_impl->face.get(), codepoint));
}

float Font::kerning(char32_t left, char32_t right) const {
    validateCodepoint(left);
    validateCodepoint(right);
    const auto leftIndex = FT_Get_Char_Index(_impl->face.get(), left);
    const auto rightIndex = FT_Get_Char_Index(_impl->face.get(), right);
    FT_Vector offset{};
    if (leftIndex && rightIndex && FT_HAS_KERNING(_impl->face))
        check(FT_Get_Kerning(_impl->face.get(), leftIndex, rightIndex, FT_KERNING_UNFITTED, &offset), "Read font kerning");
    return pixels(offset.x);
}

LegacyTextLayout Font::layoutLegacy(std::string_view bytes) const {
    bytes = bytes.substr(0, bytes.find('\0'));
    if (bytes.size() > 65536)
        throw std::invalid_argument("Legacy text exceeds 65536 bytes");
    LegacyTextLayout result;
    result.glyphs.reserve(bytes.size());
    float pen = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const auto codepoint = static_cast<unsigned char>(bytes[i]);
        const auto &current = glyph(codepoint);
        if (!i) {
            result.xMin = current.xMin;
            result.yMin = current.yMin;
            result.xMax = current.xMax;
            result.yMax = current.yMax;
        }
        result.xMin = std::min(result.xMin, pen + current.xMin);
        result.xMax = std::max(result.xMax, pen + current.xMax);
        result.yMin = std::min(result.yMin, current.yMin);
        result.yMax = std::max(result.yMax, current.yMax);
        result.glyphs.push_back({codepoint, coordinate(std::floor(static_cast<double>(pen) + 0.375) + current.left),
                                coordinate(1.0 - current.top)});
        const auto next = i + 1 < bytes.size() ? static_cast<unsigned char>(bytes[i + 1]) : 0;
        pen += current.advance + kerning(codepoint, next);
    }
    result.advance = pen;
    result.width = coordinate(std::abs(static_cast<double>(result.xMax) - result.xMin) + 0.5);
    return result;
}

} // namespace HackerElite
