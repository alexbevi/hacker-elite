// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/text_paragraph.h"

namespace HackerElite::Detail {

class FontResolver {
public:
    FontResolver(const std::vector<const Font *> &fonts, const ShapingText &text,
                 const std::vector<ParagraphRun> &paragraph, const std::vector<ByteRange> &contexts,
                 const std::vector<std::size_t> &graphemes, std::string_view language);
    std::vector<ShapedParagraphRun> shape(const ParagraphRun &run, ByteRange context);
    std::size_t generation() const { return _generation; }

private:
    ShapedRun attempt(std::size_t font, ByteRange range, const ParagraphRun &run, ByteRange context);
    std::size_t select(std::size_t first, std::size_t last, std::size_t minimum);
    const std::vector<const Font *> &_fonts;
    const ShapingText &_text;
    const std::vector<ParagraphRun> &_paragraph;
    const std::vector<ByteRange> &_contexts;
    const std::vector<std::size_t> &_graphemes;
    std::string _language;
    std::vector<std::size_t> _selected;
    std::size_t _generation = 0;
    std::size_t _calls = 0, _bytes = 0;
};

} // namespace HackerElite::Detail
