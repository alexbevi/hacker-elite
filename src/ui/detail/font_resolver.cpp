// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/detail/font_resolver.h"

#include <algorithm>

namespace HackerElite::Detail {

FontResolver::FontResolver(const std::vector<const Font *> &fonts, const ShapingText &text,
                           const std::vector<ParagraphRun> &paragraph, const std::vector<ByteRange> &contexts,
                           const std::vector<std::size_t> &graphemes, std::string_view language)
    : _fonts(fonts), _text(text), _paragraph(paragraph), _contexts(contexts), _graphemes(graphemes), _language(language),
      _selected(graphemes.size() - 1, 0) {
    if (_fonts.size() > 1)
        for (std::size_t g = 0; g < _selected.size(); ++g) _selected[g] = select(g, g + 1, 0);
}

ShapedRun FontResolver::attempt(std::size_t font, ByteRange range, const ParagraphRun &run, ByteRange context) {
    if (++_calls > 262144 || range.last - range.first > 64 * 1024 * 1024 - _bytes)
        throw std::runtime_error("Font resolution exceeds 262144 shaping attempts or 64 MiB of text");
    _bytes += range.last - range.first;
    return _fonts[font]->shapeRange(_text, range,
        {run.level & 1 ? TextDirection::RightToLeft : TextDirection::LeftToRight, run.script, _language}, context);
}

std::size_t FontResolver::select(std::size_t first, std::size_t last, std::size_t minimum) {
    const ByteRange range{_graphemes[first], _graphemes[last]};
    const auto start = std::lower_bound(_paragraph.begin(), _paragraph.end(), range.first,
        [](const auto &run, auto byte) { return run.last <= byte; });
    for (auto font = minimum; font < _fonts.size(); ++font) {
        try {
            // Every part of the grapheme/group must be covered by this one face.
            for (auto source = start; source != _paragraph.end() && source->first < range.last; ++source) {
                const auto index = static_cast<std::size_t>(source - _paragraph.begin());
                attempt(font, {std::max(range.first, source->first), std::min(range.last, source->last)},
                        *source, _contexts[index]);
            }
            return font;
        } catch (const FontCoverageError &) {
        }
    }
    throw FontCoverageError(range);
}

std::vector<ShapedParagraphRun> FontResolver::shape(const ParagraphRun &run, ByteRange context) {
    const auto first = static_cast<std::size_t>(std::upper_bound(_graphemes.begin(), _graphemes.end(), run.first)
        - _graphemes.begin() - 1);
    const auto last = static_cast<std::size_t>(std::lower_bound(_graphemes.begin(), _graphemes.end(), run.last) - _graphemes.begin());
    for (;;) {
        std::vector<ShapedParagraphRun> result;
        bool retry = false;
        std::size_t glyphs = 0;
        for (auto g = first; g < last;) {
            const auto font = _selected[g];
            auto end = g + 1;
            while (end < last && _selected[end] == font) ++end;
            const ByteRange range{std::max(run.first, _graphemes[g]), std::min(run.last, _graphemes[end])};
            try {
                auto shaped = attempt(font, range, run, context);
                glyphs += shaped.glyphs.size();
                if (glyphs > 262144) throw std::runtime_error("Resolved run exceeds 262144 glyphs");
                result.push_back({{range.first, range.last, run.level, run.script}, std::move(shaped), font});
            } catch (const FontCoverageError &error) {
                if (_fonts.size() == 1) throw;
                const auto missing = error.range();
                const auto start = static_cast<std::size_t>(std::upper_bound(_graphemes.begin(), _graphemes.end(), missing.first)
                    - _graphemes.begin() - 1);
                const auto limit = static_cast<std::size_t>(std::lower_bound(_graphemes.begin(), _graphemes.end(), missing.last) - _graphemes.begin());
                // Substitution can expose a missing glyph only after adjacent graphemes coalesce.
                const auto replacement = select(start, limit, font + 1);
                std::fill(_selected.begin() + start, _selected.begin() + limit, replacement);
                ++_generation;
                retry = true;
                break;
            }
            g = end;
        }
        if (retry) continue;
        if (run.level & 1) std::reverse(result.begin(), result.end());
        return result;
    }
}

} // namespace HackerElite::Detail
