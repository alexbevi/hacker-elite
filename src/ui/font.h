// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {

struct Glyph {
    std::uint32_t index;
    float xMin, yMin, xMax, yMax, advance;
    int left, top;
    unsigned width, height;
    // Top-left rows, one byte per pixel (0 or 255), independent of FreeType's slot.
    std::vector<std::uint8_t> mask;
};

struct GlyphPosition {
    char32_t codepoint;
    int x, y;
};

struct LegacyTextLayout {
    float xMin = 0, yMin = 0, xMax = 0, yMax = 0, advance = 0;
    int width = 0;
    // Bitmap positions relative to the requested baseline, including the native offset.
    std::vector<GlyphPosition> glyphs;
};

struct FontMetrics {
    unsigned points, dpi, xPpem, yPpem;
    float ascent, descent, height;
};

enum class TextDirection { Unspecified, LeftToRight, RightToLeft };

struct RunProperties {
    TextDirection direction = TextDirection::Unspecified;
    std::string script; // ISO 15924 tag, for example Latn or Arab.
    std::string language; // Explicit lowercase language tag; never the host default.
};

struct ShapedGlyph {
    std::uint32_t index, cluster; // Glyph ID and UTF-8 byte cluster offset.
    std::int32_t xAdvance, yAdvance, xOffset, yOffset; // Signed 26.6 pixel units, y up.
    bool unsafeToBreak;
};

struct ShapedRun {
    std::vector<ShapedGlyph> glyphs; // Visual order within the requested direction.
    std::int64_t advanceX = 0, advanceY = 0; // 26.6 pixel units.
};

struct ByteRange { std::size_t first, last; };

class FontCoverageError : public std::runtime_error {
public:
    explicit FontCoverageError(ByteRange range);
    ByteRange range() const { return _range; }

private:
    ByteRange _range;
};

class ShapingText {
public:
    // Validate context once, then reuse it across runs. Views require this owner.
    explicit ShapingText(std::string text);
    std::string_view text() const { return _text; }

private:
    std::string _text;
};

class Font {
public:
    static constexpr std::size_t defaultMaskBudget = 64 * 1024 * 1024;
    Font(std::vector<std::uint8_t> bytes, unsigned points, unsigned dpi = 96,
         std::size_t maskBudget = defaultMaskBudget);
    ~Font();
    Font(const Font &) = delete;
    Font &operator=(const Font &) = delete;

    const FontMetrics &metrics() const;
    // Cache references last until destruction. Confine each Font to one thread.
    const Glyph &glyph(char32_t codepoint) const;
    const Glyph &glyphByIndex(std::uint32_t index) const;
    // One horizontal run with a uniform script/direction; paragraph itemization is separate.
    // Strict UTF-8, complete font coverage and explicit properties are required.
    ShapedRun shapeRun(std::string_view text, const RunProperties &properties) const;
    // Scalar-aligned byte range in validated context, after paragraph resolution.
    // Clusters remain offsets in the full text. Bidi controls are not drawn.
    ShapedRun shapeRange(const ShapingText &context, std::size_t first, std::size_t last,
                         const RunProperties &properties) const;
    // Bound surrounding context at a paragraph level-run boundary, preserving byte clusters.
    ShapedRun shapeRange(const ShapingText &text, ByteRange range, const RunProperties &properties,
                         ByteRange context) const;
    float kerning(char32_t left, char32_t right) const;
    // Recovered unsigned-byte/NUL contract; this deliberately does not decode UTF-8.
    LegacyTextLayout layoutLegacy(std::string_view bytes) const;

private:
    ShapedRun shapeRangeImpl(const ShapingText &context, std::size_t first, std::size_t last,
                            const RunProperties &properties, bool resolved, ByteRange bounds) const;
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

} // namespace HackerElite
