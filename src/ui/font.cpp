// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"
#ifndef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
#include "debug/log.h"
#endif

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <hb-ft.h>

#include <algorithm>
#include <array>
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
#ifndef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
        HE_DEBUG(1, Debug::Component::Graphics, "Font operation failed stage=%s code=%d", operation, error);
#endif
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
    std::unique_ptr<hb_font_t, decltype(&hb_font_destroy)> shaper{nullptr, hb_font_destroy};
    FontMetrics metrics{};
    std::array<FT_UInt, 256> byteIndices;
    std::unordered_map<FT_UInt, Glyph> glyphs;
    const std::size_t maskBudget;
    std::size_t maskBytes = 0;

    Impl(std::vector<std::uint8_t> input, unsigned points, unsigned dpi, std::size_t maskLimit)
        : bytes(std::move(input)), maskBudget(maskLimit) {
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
        for (std::size_t i = 0; i < byteIndices.size(); ++i)
            byteIndices[i] = FT_Get_Char_Index(face.get(), i);
        loadGlyph(0);
#ifndef PACK_ENGINE_NO_GRAPHICS_DIAGNOSTICS
        HE_DEBUG(2, Debug::Component::Graphics, "Font prepared family=%s points=%u dpi=%u ppem=%ux%u",
                 face->family_name ? face->family_name : "unknown", points, dpi, size.x_ppem, size.y_ppem);
#endif
    }

    FT_UInt glyphIndex(char32_t codepoint) const {
        if (codepoint < byteIndices.size())
            return byteIndices[codepoint];
        return FT_Get_Char_Index(face.get(), codepoint);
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
        if (maskBudget < Font::defaultMaskBudget) {
            const auto width = std::ceil(result.xMax) - std::floor(result.xMin);
            const auto height = std::ceil(result.yMax) - std::floor(result.yMin);
            if (double(width) * height > double(maskBudget))
                throw std::runtime_error("Font glyph exceeds the mask budget");
        }
        check(FT_Render_Glyph(slot, FT_RENDER_MODE_MONO), "Rasterize font glyph");
        const auto &bitmap = slot->bitmap;
        if (bitmap.pixel_mode != FT_PIXEL_MODE_MONO || bitmap.width > 32767 || bitmap.rows > 32767
            || std::uint64_t{bitmap.width} * bitmap.rows > maskBudget - maskBytes)
            throw std::runtime_error("Font glyph mask exceeds the cache limit or is not monochrome");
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

Font::Font(std::vector<std::uint8_t> bytes, unsigned points, unsigned dpi, std::size_t maskBudget)
    : _impl(std::make_unique<Impl>(std::move(bytes), points, dpi, maskBudget)) {}

Font::~Font() = default;

const FontMetrics &Font::metrics() const {
    return _impl->metrics;
}

FontCoverageError::FontCoverageError(ByteRange range)
    : std::runtime_error("Shaped run has a missing glyph in cluster at UTF-8 byte " + std::to_string(range.first)),
      _range(range) {}

const Glyph &Font::glyph(char32_t codepoint) const {
    validateCodepoint(codepoint);
    return _impl->loadGlyph(_impl->glyphIndex(codepoint));
}

const Glyph &Font::glyphByIndex(std::uint32_t index) const {
    if (index >= static_cast<std::uint64_t>(_impl->face->num_glyphs))
        throw std::invalid_argument("Font glyph index exceeds face glyph count");
    return _impl->loadGlyph(index);
}

ShapedRun Font::shapeRun(std::string_view text, const RunProperties &properties) const {
    if (text.size() > 65536 || text.find('\0') != text.npos)
        throw std::invalid_argument("Shaped run requires at most 65536 UTF-8 bytes without NUL");
    return shapeRangeImpl(ShapingText(std::string(text)), 0, text.size(), properties, false, {0, text.size()});
}

ShapingText::ShapingText(std::string text) : _text(std::move(text)) {
    if (_text.size() > 1024 * 1024 || _text.find('\0') != _text.npos)
        throw std::invalid_argument("Shaping context requires at most 1 MiB UTF-8 without NUL");
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    hb_buffer_set_replacement_codepoint(buffer.get(), HB_CODEPOINT_INVALID);
    hb_buffer_add_utf8(buffer.get(), _text.data(), static_cast<int>(_text.size()), 0, static_cast<int>(_text.size()));
    if (!hb_buffer_allocation_successful(buffer.get()))
        throw std::runtime_error("Allocate shaping context");
    unsigned count = 0;
    const auto input = hb_buffer_get_glyph_infos(buffer.get(), &count);
    for (unsigned i = 0; i < count; ++i)
        if (input[i].codepoint == HB_CODEPOINT_INVALID)
            throw std::invalid_argument("Shaped run contains invalid UTF-8");
}

ShapedRun Font::shapeRange(const ShapingText &context, std::size_t first, std::size_t last,
                          const RunProperties &properties) const {
    return shapeRangeImpl(context, first, last, properties, true, {0, context.text().size()});
}

ShapedRun Font::shapeRange(const ShapingText &text, ByteRange range, const RunProperties &properties,
                          ByteRange context) const {
    return shapeRangeImpl(text, range.first, range.last, properties, true, context);
}

ShapedRun Font::shapeRangeImpl(const ShapingText &context, std::size_t first, std::size_t last,
                              const RunProperties &properties, bool resolved, ByteRange bounds) const {
    const auto text = context.text();
    const auto boundary = [&](std::size_t offset) {
        return offset == text.size() || (static_cast<unsigned char>(text[offset]) & 0xc0) != 0x80;
    };
    if (bounds.first > first || first > last || last > bounds.last || bounds.last > text.size()
        || !boundary(bounds.first) || !boundary(bounds.last) || !boundary(first) || !boundary(last))
        throw std::invalid_argument("Shaping range requires scalar-aligned UTF-8 byte boundaries");
    if (last - first > 65536)
        throw std::invalid_argument("Shaping range exceeds 65536 UTF-8 bytes; split during layout");
    if (properties.direction != TextDirection::LeftToRight && properties.direction != TextDirection::RightToLeft)
        throw std::invalid_argument("Shaped run requires a horizontal direction");
    if (properties.script.size() != 4 || properties.script[0] < 'A' || properties.script[0] > 'Z'
        || !std::all_of(properties.script.begin() + 1, properties.script.end(), [](char c) { return c >= 'a' && c <= 'z'; }))
        throw std::invalid_argument("Shaped run requires a canonical four-letter script tag");
    const auto &language = properties.language;
    const auto languagePart = language.substr(0, language.find('-'));
    if (language.empty() || language.size() > 32 || language.front() == '-' || language.back() == '-'
        || languagePart.size() < 2 || languagePart.size() > 3
        || !std::all_of(languagePart.begin(), languagePart.end(), [](char c) { return c >= 'a' && c <= 'z'; })
        || language.find("--") != language.npos
        || !std::all_of(language.begin(), language.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        }))
        throw std::invalid_argument("Shaped run requires an explicit lowercase language tag");
    if (!FT_IS_SFNT(_impl->face))
        throw std::runtime_error("Shaped run requires an SFNT font");
    const auto script = hb_script_from_string(properties.script.data(), 4);
    std::unique_ptr<hb_buffer_t, decltype(&hb_buffer_destroy)> buffer(hb_buffer_create(), hb_buffer_destroy);
    hb_buffer_set_replacement_codepoint(buffer.get(), HB_CODEPOINT_INVALID);
    hb_buffer_add_utf8(buffer.get(), text.data() + bounds.first, static_cast<int>(bounds.last - bounds.first),
                       static_cast<unsigned>(first - bounds.first),
                       static_cast<int>(last - first));
    if (!hb_buffer_allocation_successful(buffer.get()))
        throw std::runtime_error("Allocate shaping input");
    unsigned count = 0;
    const auto input = hb_buffer_get_glyph_infos(buffer.get(), &count);
    for (unsigned i = 0; i < count; ++i) {
        if (input[i].codepoint == HB_CODEPOINT_INVALID)
            throw std::invalid_argument("Shaped run contains invalid UTF-8");
        const auto actual = hb_unicode_script(hb_unicode_funcs_get_default(), input[i].codepoint);
        if (!resolved && actual != HB_SCRIPT_COMMON && actual != HB_SCRIPT_INHERITED && actual != HB_SCRIPT_UNKNOWN && actual != script)
            throw std::invalid_argument("Shaped run contains another script; itemize the paragraph first");
        if (input[i].codepoint == '\r' || input[i].codepoint == '\n' || input[i].codepoint == '\t'
            || input[i].codepoint == 0xb || input[i].codepoint == 0xc || input[i].codepoint == 0x85
            || input[i].codepoint == 0x2028 || input[i].codepoint == 0x2029)
            throw std::invalid_argument("Shaped run contains a line separator or tab; layout must split it first");
        if (!resolved && (input[i].codepoint == 0x61c || input[i].codepoint == 0x200e || input[i].codepoint == 0x200f
            || (input[i].codepoint >= 0x202a && input[i].codepoint <= 0x202e)
            || (input[i].codepoint >= 0x2066 && input[i].codepoint <= 0x2069)))
            throw std::invalid_argument("Shaped run contains bidi controls; resolve the paragraph first");
    }
    if (!_impl->shaper) {
        _impl->shaper.reset(hb_ft_font_create_referenced(_impl->face.get()));
        if (!_impl->shaper || hb_font_get_face(_impl->shaper.get()) == hb_face_get_empty())
            throw std::runtime_error("Create font shaper");
        // Keep advance loading consistent with the existing monochrome glyph cache.
        hb_ft_font_set_load_flags(_impl->shaper.get(), FT_LOAD_TARGET_MONO);
    }
    hb_buffer_set_direction(buffer.get(), properties.direction == TextDirection::RightToLeft ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
    hb_buffer_set_script(buffer.get(), script);
    const auto selectedLanguage = hb_language_from_string(language.data(), static_cast<int>(language.size()));
    if (!selectedLanguage)
        throw std::runtime_error("Create shaping language");
    hb_buffer_set_language(buffer.get(), selectedLanguage);
    hb_buffer_set_cluster_level(buffer.get(), HB_BUFFER_CLUSTER_LEVEL_MONOTONE_GRAPHEMES);
    hb_buffer_set_flags(buffer.get(), HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
    const char *shapers[] = {"ot", nullptr};
    if (!hb_shape_full(_impl->shaper.get(), buffer.get(), nullptr, 0, shapers)
        || !hb_buffer_allocation_successful(buffer.get()))
        throw std::runtime_error("OpenType shaping failed");
    const auto infos = hb_buffer_get_glyph_infos(buffer.get(), &count);
    const auto positions = hb_buffer_get_glyph_positions(buffer.get(), nullptr);
    if (count > 262144)
        throw std::runtime_error("Shaped run exceeds 262144 glyphs");
    ShapedRun result;
    result.glyphs.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        if (!infos[i].codepoint) {
            auto end = last - bounds.first;
            for (unsigned j = 0; j < count; ++j)
                if (infos[j].cluster > infos[i].cluster) end = std::min(end, static_cast<std::size_t>(infos[j].cluster));
            throw FontCoverageError({infos[i].cluster + bounds.first, end + bounds.first});
        }
        if (infos[i].codepoint >= static_cast<std::uint64_t>(_impl->face->num_glyphs))
            throw std::runtime_error("Shaped run refers to a glyph outside the font face");
        const auto &position = positions[i];
        result.glyphs.push_back({infos[i].codepoint, static_cast<std::uint32_t>(infos[i].cluster + bounds.first),
            position.x_advance, position.y_advance, position.x_offset, position.y_offset,
            static_cast<bool>(hb_glyph_info_get_glyph_flags(&infos[i]) & HB_GLYPH_FLAG_UNSAFE_TO_BREAK)});
        result.advanceX += position.x_advance;
        result.advanceY += position.y_advance;
    }
    return result;
}

float Font::kerning(char32_t left, char32_t right) const {
    validateCodepoint(left);
    validateCodepoint(right);
    const auto leftIndex = _impl->glyphIndex(left);
    const auto rightIndex = _impl->glyphIndex(right);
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
