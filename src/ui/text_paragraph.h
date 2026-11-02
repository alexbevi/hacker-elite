// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "i18n/icu_data.h"
#include "ui/font.h"
#include "ui/font_cascade.h"

namespace HackerElite {

enum class ParagraphDirection { LeftToRight, RightToLeft, AutoLeftToRight, AutoRightToLeft };

struct ParagraphRun {
    std::size_t first, last; // Half-open UTF-8 byte range in the original text.
    std::uint8_t level;
    std::string script;
};

struct ShapedParagraphRun {
    ParagraphRun source;
    ShapedRun shaped;
    std::size_t font = 0; // Slot in the exact FontCascade used; single-font calls use zero.
};

struct TextLine {
    std::size_t first, last, contentLast; // Original bytes, including unpainted trailing spaces/controls.
    std::int64_t advanceX;
    bool overflow; // A single grapheme can exceed the requested width.
    std::vector<ShapedParagraphRun> runs; // Visual order; source spans include hanging whitespace.
};

class TextParagraph {
public:
    TextParagraph(const IcuData &data, std::string text, ParagraphDirection direction);
    std::string_view text() const { return _text.text(); }
    std::uint8_t baseLevel() const { return _baseLevel; }
    const std::vector<ParagraphRun> &runs() const { return _runs; }
    // Indices into logical runs, ordered left to right for this unwrapped paragraph.
    const std::vector<std::size_t> &visualOrder() const { return _visualOrder; }
    std::vector<ShapedParagraphRun> shape(const Font &font, std::string_view language) const;
    std::vector<ShapedParagraphRun> shape(const FontCascade &fonts, std::string_view language) const;
    // Usable line ends, including 0/end, filtered to whole graphemes. No hyphen insertion.
    std::vector<std::size_t> lineBreaks(std::string_view language) const;
    // Positive 26.6-pixel width. Prefer ICU opportunities, then whole-grapheme emergency breaks.
    std::vector<TextLine> wrap(const Font &font, std::string_view language, std::int64_t width) const;
    std::vector<TextLine> wrap(const FontCascade &fonts, std::string_view language, std::int64_t width) const;

private:
    std::vector<ShapedParagraphRun> shape(const std::vector<const Font *> &fonts, std::string_view language) const;
    std::vector<TextLine> wrap(const std::vector<const Font *> &fonts, std::string_view language, std::int64_t width) const;
    IcuData _data;
    ShapingText _text;
    std::uint8_t _baseLevel = 0;
    std::vector<ParagraphRun> _runs;
    std::vector<std::size_t> _visualOrder;
};

} // namespace HackerElite
