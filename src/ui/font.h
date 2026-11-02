// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <memory>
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

class Font {
public:
    Font(std::vector<std::uint8_t> bytes, unsigned points, unsigned dpi = 96);
    ~Font();
    Font(const Font &) = delete;
    Font &operator=(const Font &) = delete;

    const FontMetrics &metrics() const;
    // Cache references last until destruction. Confine each Font to one thread.
    const Glyph &glyph(char32_t codepoint) const;
    float kerning(char32_t left, char32_t right) const;
    // Recovered unsigned-byte/NUL contract; this deliberately does not decode UTF-8.
    LegacyTextLayout layoutLegacy(std::string_view bytes) const;

private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};

} // namespace HackerElite
