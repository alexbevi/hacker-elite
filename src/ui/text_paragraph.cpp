// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_paragraph.h"
#include "ui/detail/font_resolver.h"
#include "i18n/text_buffer.h"
#include "i18n/detail/locale.h"

#include <unicode/brkiter.h>
#include <unicode/ubidi.h>
#include <unicode/utext.h>
#include <unicode/uscript.h>
#include <unicode/utf8.h>
#include <unicode/utf16.h>

#include <algorithm>
#include <array>
#include <bitset>
#include <map>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {

void checked(UErrorCode status) {
    if (U_FAILURE(status))
        throw std::runtime_error(std::string("Paragraph analysis: ") + u_errorName(status));
}

using Scripts = std::bitset<USCRIPT_CODE_LIMIT>;

Scripts scripts(UChar32 scalar) {
    std::array<UScriptCode, USCRIPT_CODE_LIMIT> values;
    UErrorCode status = U_ZERO_ERROR;
    const auto count = uscript_getScriptExtensions(scalar, values.data(), static_cast<int32_t>(values.size()), &status);
    checked(status);
    Scripts result;
    for (int32_t i = 0; i < count; ++i)
        if (values[i] != USCRIPT_COMMON && values[i] != USCRIPT_INHERITED && values[i] != USCRIPT_UNKNOWN)
            result.set(values[i]);
    return result;
}

UScriptCode choose(const Scripts &values) {
    for (std::size_t i = 0; i < values.size(); ++i)
        if (values[i]) return static_cast<UScriptCode>(i);
    return USCRIPT_COMMON;
}

struct Scalar {
    UChar32 value;
    std::size_t first, last;
    int32_t unit;
};

struct BidiText {
    std::vector<UChar> units;
    std::vector<Scalar> scalars;
    std::unique_ptr<UBiDi, decltype(&ubidi_close)> bidi{nullptr, ubidi_close};

    BidiText(std::string_view text, UBiDiLevel requested) {
        const auto length = static_cast<int32_t>(text.size());
        for (int32_t i = 0; i < length;) {
            const auto first = i;
            UChar32 value;
            U8_NEXT(text.data(), i, length, value);
            if (value == '\r' || value == '\n' || value == '\t' || value == 0xb || value == 0xc
                || value == 0x85 || value == 0x2028 || value == 0x2029 || u_charDirection(value) == U_BLOCK_SEPARATOR)
                throw std::invalid_argument("Paragraph contains a separator or tab; split blocks before analysis");
            scalars.push_back({value, static_cast<std::size_t>(first), static_cast<std::size_t>(i), static_cast<int32_t>(units.size())});
            if (value > 0xffff) units.push_back(U16_LEAD(value));
            units.push_back(value > 0xffff ? U16_TRAIL(value) : static_cast<UChar>(value));
        }
        if (units.empty()) return;
        UErrorCode status = U_ZERO_ERROR;
        bidi.reset(ubidi_openSized(static_cast<int32_t>(units.size()), 0, &status));
        checked(status);
        ubidi_setPara(bidi.get(), units.data(), static_cast<int32_t>(units.size()), requested, nullptr, &status);
        checked(status);
    }

    std::vector<ParagraphRun> line(std::size_t first, std::size_t last, const std::vector<ParagraphRun> &scripts) const {
        const auto at = [&](std::size_t byte) {
            return std::lower_bound(scalars.begin(), scalars.end(), byte,
                [](const auto &scalar, auto value) { return scalar.first < value; });
        };
        const auto start = at(first), end = at(last);
        const auto unit = start->unit;
        const auto limit = end == scalars.end() ? static_cast<int32_t>(units.size()) : end->unit;
        UErrorCode status = U_ZERO_ERROR;
        // A line borrows the paragraph's storage and must die before its parent.
        std::unique_ptr<UBiDi, decltype(&ubidi_close)> child(ubidi_openSized(limit - unit, 0, &status), ubidi_close);
        checked(status);
        ubidi_setLine(bidi.get(), unit, limit, child.get(), &status);
        checked(status);
        const auto levels = ubidi_getLevels(child.get(), &status);
        checked(status);
        auto source = std::lower_bound(scripts.begin(), scripts.end(), first,
            [](const auto &run, auto byte) { return run.last <= byte; });
        std::vector<ParagraphRun> result;
        auto previous = scripts.end();
        for (auto scalar = start; scalar != end; ++scalar) {
            while (scalar->first >= source->last) ++source;
            const auto level = levels[scalar->unit - unit];
            if (previous == source && !result.empty() && result.back().level == level)
                result.back().last = scalar->last;
            else result.push_back({scalar->first, scalar->last, level, source->script});
            previous = source;
        }
        return result;
    }
};

std::vector<std::size_t> visualOrder(const std::vector<ParagraphRun> &runs) {
    std::vector<UBiDiLevel> levels;
    for (const auto &run : runs) levels.push_back(run.level);
    std::vector<int32_t> order(runs.size());
    ubidi_reorderVisual(levels.data(), static_cast<int32_t>(levels.size()), order.data());
    return {order.begin(), order.end()};
}

std::vector<ByteRange> levelContexts(const std::vector<ParagraphRun> &runs) {
    std::vector<ByteRange> result(runs.size());
    for (std::size_t i = 0, end; i < runs.size(); i = end) {
        for (end = i + 1; end < runs.size() && runs[end].level == runs[i].level; ++end) {}
        for (auto j = i; j < end; ++j) result[j] = {runs[i].first, runs[end - 1].last};
    }
    return result;
}

std::vector<const Font *> fontView(const FontCascade &fonts) {
    std::vector<const Font *> result;
    for (std::size_t i = 0; i < fonts.size(); ++i) result.push_back(&fonts.get(i));
    return result;
}

struct ScriptSpan {
    std::size_t last;
    UScriptCode script;
};

std::vector<ScriptSpan> itemize(const std::vector<Scalar> &scalars, const std::vector<std::size_t> &graphemes) {
    using BracketKey = std::pair<std::size_t, UChar32>;
    struct Bracket { BracketKey key; std::size_t span; };
    std::vector<Bracket> stack;
    std::map<BracketKey, std::vector<std::size_t>> openings;
    std::vector<std::size_t> scopes{0};
    std::size_t nextScope = 0;
    std::vector<ScriptSpan> spans;
    Scripts active;
    std::size_t scalar = 0;
    for (std::size_t g = 1; g < graphemes.size(); ++g) {
        const auto start = scalar;
        Scripts candidate;
        // UAX #24: marks follow their base, even when their Script differs.
        for (; scalar < scalars.size() && scalars[scalar].first < graphemes[g]; ++scalar) {
            const auto next = scripts(scalars[scalar].value);
            if (candidate.none()) candidate = next;
            else if ((candidate & next).any()) candidate &= next;
        }
        const auto value = scalars[start].value;
        if (value >= 0x2066 && value <= 0x2068) scopes.push_back(++nextScope);
        else if (value == 0x2069 && scopes.size() > 1) scopes.pop_back();
        const auto key = [&](UChar32 closing) {
            // UAX #9 BD16's sole canonical closing-bracket equivalence.
            return BracketKey{scopes.back(), closing == 0x232a ? 0x3009 : closing};
        };
        const auto bracket = u_getIntPropertyValue(value, UCHAR_BIDI_PAIRED_BRACKET_TYPE);
        if (bracket == U_BPT_OPEN || bracket == U_BPT_CLOSE) candidate.reset();
        if (bracket == U_BPT_CLOSE) {
            const auto found = openings.find(key(value));
            if (found != openings.end() && !found->second.empty()) {
                const auto index = found->second.back();
                const auto opening = stack[index].span;
                if (opening < spans.size()) {
                    candidate.reset();
                    if (spans[opening].script != USCRIPT_COMMON) candidate.set(spans[opening].script);
                }
                while (stack.size() > index) {
                    openings[stack.back().key].pop_back();
                    stack.pop_back();
                }
            }
        }
        if (active.any() && candidate.any() && (active & candidate).none()) {
            spans.push_back({graphemes[g - 1], choose(active)});
            active = candidate;
        } else if (candidate.any()) {
            active = active.any() ? active & candidate : candidate;
        }
        if (bracket == U_BPT_OPEN) {
            const auto closing = key(u_getBidiPairedBracket(value));
            openings[closing].push_back(stack.size());
            stack.push_back({closing, spans.size()});
        }
    }
    if (!scalars.empty()) spans.push_back({scalars.back().last, choose(active)});
    return spans;
}

} // namespace

TextParagraph::TextParagraph(const IcuData &data, std::string text, ParagraphDirection direction)
    : _data(data), _text(std::move(text)) {
    UBiDiLevel requested;
    switch (direction) {
    case ParagraphDirection::LeftToRight: requested = 0; break;
    case ParagraphDirection::RightToLeft: requested = 1; break;
    case ParagraphDirection::AutoLeftToRight: requested = UBIDI_DEFAULT_LTR; break;
    case ParagraphDirection::AutoRightToLeft: requested = UBIDI_DEFAULT_RTL; break;
    default: throw std::invalid_argument("Paragraph requires an explicit base-direction policy");
    }
    const TextBuffer boundaries(data, std::string(_text.text()));
    const auto input = _text.text();
    const BidiText block(input, requested);
    if (block.units.empty()) {
        _baseLevel = requested & 1;
        return;
    }
    UErrorCode status = U_ZERO_ERROR;
    _baseLevel = ubidi_getParaLevel(block.bidi.get());
    const auto levels = ubidi_getLevels(block.bidi.get(), &status);
    checked(status);
    const auto spans = itemize(block.scalars, boundaries.byteOffsets());
    std::size_t scriptSpan = 0;
    for (const auto &scalar : block.scalars) {
        while (scalar.first >= spans[scriptSpan].last) ++scriptSpan;
        const auto script = std::string(uscript_getShortName(spans[scriptSpan].script));
        const auto level = levels[scalar.unit];
        if (!_runs.empty() && _runs.back().script == script && _runs.back().level == level)
            _runs.back().last = scalar.last;
        else _runs.push_back({scalar.first, scalar.last, level, script});
    }
    _visualOrder = HackerElite::visualOrder(_runs);
}

std::vector<ShapedParagraphRun> TextParagraph::shape(const Font &font, std::string_view language) const {
    return shape(std::vector<const Font *>{&font}, language);
}

std::vector<ShapedParagraphRun> TextParagraph::shape(const FontCascade &fonts, std::string_view language) const {
    return shape(fontView(fonts), language);
}

std::vector<ShapedParagraphRun> TextParagraph::shape(const std::vector<const Font *> &fonts, std::string_view language) const {
    std::vector<ShapedParagraphRun> result;
    if (_runs.empty()) {
        fonts[0]->shapeRange(_text, 0, 0, {TextDirection::LeftToRight, "Zyyy", std::string(language)});
        return result;
    }
    result.reserve(_runs.size());
    const auto contexts = levelContexts(_runs);
    const TextBuffer boundaries(_data, std::string(text()));
    Detail::FontResolver resolver(fonts, _text, _runs, contexts, boundaries.byteOffsets(), language);
    for (;;) {
        const auto generation = resolver.generation();
        result.clear();
        std::size_t glyphs = 0;
        for (const auto index : _visualOrder) {
            const auto &run = _runs[index];
            for (auto &part : resolver.shape(run, contexts[index])) {
                glyphs += part.shaped.glyphs.size();
                if (glyphs > 262144) throw std::runtime_error("Shaped paragraph exceeds 262144 glyphs");
                result.push_back(std::move(part));
            }
        }
        if (generation == resolver.generation()) return result;
    }
}

std::vector<std::size_t> TextParagraph::lineBreaks(std::string_view language) const {
    const TextBuffer boundaries(_data, std::string(text()));
    const auto locale = Detail::textLocale(language, "Line-break locale");
    UErrorCode status = U_ZERO_ERROR;
    std::unique_ptr<icu::BreakIterator> iterator(icu::BreakIterator::createLineInstance(locale, status));
    checked(status);
    if (status == U_USING_DEFAULT_WARNING) {
        status = U_ZERO_ERROR;
        iterator.reset(icu::BreakIterator::createLineInstance(icu::Locale::getRoot(), status));
        checked(status);
    }
    std::unique_ptr<UText, decltype(&utext_close)> view(
        utext_openUTF8(nullptr, text().data(), static_cast<int64_t>(text().size()), &status), utext_close);
    checked(status);
    iterator->setText(view.get(), status);
    checked(status);
    std::vector<std::size_t> result;
    for (auto next = iterator->first(); next != icu::BreakIterator::DONE; next = iterator->next()) {
        const auto offset = static_cast<std::size_t>(next);
        if (!std::binary_search(boundaries.byteOffsets().begin(), boundaries.byteOffsets().end(), offset)) continue;
        // Hyphen insertion is not enabled. A hidden SHY must not imply a painted hyphen.
        if (offset < text().size() && offset >= 2 && text().substr(offset - 2, 2) == "\u00ad") continue;
        result.push_back(offset);
    }
    return result;
}

std::vector<TextLine> TextParagraph::wrap(const Font &font, std::string_view language, std::int64_t width) const {
    return wrap(std::vector<const Font *>{&font}, language, width);
}

std::vector<TextLine> TextParagraph::wrap(const FontCascade &fonts, std::string_view language, std::int64_t width) const {
    return wrap(fontView(fonts), language, width);
}

std::vector<TextLine> TextParagraph::wrap(const std::vector<const Font *> &fonts, std::string_view language, std::int64_t width) const {
    if (width <= 0 || width > 32767 * 64)
        throw std::invalid_argument("Wrap width requires 1..2097088 units of 1/64 pixel");
    const auto breaks = lineBreaks(language);
    if (text().empty()) {
        shape(fonts, language);
        return {{0, 0, 0, 0, false, {}}};
    }
    const TextBuffer boundaries(_data, std::string(text()));
    const auto &graphemes = boundaries.byteOffsets();
    const BidiText block(text(), _baseLevel);
    const auto contexts = levelContexts(_runs);
    Detail::FontResolver resolver(fonts, _text, _runs, contexts, graphemes, language);
    std::size_t work = 0, measurements = 0;
    const auto budget = [&](std::size_t bytes) {
        if (bytes > 64 * 1024 * 1024 - work)
            throw std::runtime_error("Wrap measurement exceeds 64 MiB of processed text");
        work += bytes;
    };
    for (;;) {
        const auto generation = resolver.generation();
        std::vector<std::int64_t> advance(graphemes.size(), 0);
        std::size_t measuredGlyphs = 0;
        // Paragraph metrics predict a line end; selected lines are always reshaped.
        for (std::size_t i = 0; i < _runs.size(); ++i) {
            const auto &run = _runs[i];
            for (auto first = run.first; first < run.last;) {
                auto last = run.last;
                if (last - first > 65536)
                    last = *std::prev(std::upper_bound(graphemes.begin(), graphemes.end(), first + 65536));
                if (last <= first) throw std::runtime_error("Paragraph grapheme exceeds the 65536-byte shaping limit");
                budget(last - first);
                for (const auto &part : resolver.shape({first, last, run.level, run.script}, contexts[i])) {
                    measuredGlyphs += part.shaped.glyphs.size();
                    if (measuredGlyphs > 262144) throw std::runtime_error("Wrap metrics exceed 262144 glyphs");
                    for (const auto &glyph : part.shaped.glyphs) {
                        const auto g = std::upper_bound(graphemes.begin(), graphemes.end(), glyph.cluster) - graphemes.begin() - 1;
                        advance[g] += glyph.xAdvance;
                    }
                }
                first = last;
            }
        }
        std::vector<std::int64_t> prefix(graphemes.size(), 0);
        std::vector<std::size_t> nonIgnorableCount(graphemes.size(), 0);
        std::vector<bool> hanging(graphemes.size() - 1, true);
        std::size_t scalar = 0;
        for (std::size_t g = 0; g + 1 < graphemes.size(); ++g) {
            bool ignorable = true;
            for (; scalar < block.scalars.size() && block.scalars[scalar].first < graphemes[g + 1]; ++scalar) {
                const auto value = block.scalars[scalar].value;
                hanging[g] = hanging[g] && (value == ' ' || u_hasBinaryProperty(value, UCHAR_BIDI_CONTROL));
                ignorable = ignorable && u_hasBinaryProperty(value, UCHAR_DEFAULT_IGNORABLE_CODE_POINT);
            }
            prefix[g + 1] = prefix[g] + std::max<std::int64_t>(0, advance[g]);
            nonIgnorableCount[g + 1] = nonIgnorableCount[g] + !ignorable;
        }
        const auto measure = [&](std::size_t start, std::size_t end) {
            if (++measurements > 65536) throw std::runtime_error("Wrap exceeds 65536 line measurements");
            budget(graphemes[end] - graphemes[start]);
            auto content = end;
            while (content > start && hanging[content - 1]) --content;
            TextLine line{graphemes[start], graphemes[end], graphemes[content], 0, false, {}};
            const auto logical = block.line(line.first, line.last, _runs);
            for (const auto index : HackerElite::visualOrder(logical)) {
                const auto &run = logical[index];
                if (run.first < line.contentLast) {
                    const auto source = std::lower_bound(_runs.begin(), _runs.end(), run.first,
                        [](const auto &value, auto byte) { return value.last <= byte; }) - _runs.begin();
                    const auto last = std::min(run.last, line.contentLast);
                    auto parts = resolver.shape({run.first, last, run.level, run.script}, contexts[source]);
                    if (last < run.last) {
                        auto &adjacent = run.level & 1 ? parts.front() : parts.back();
                        if (adjacent.font == 0) adjacent.source.last = run.last;
                        else {
                            ShapedParagraphRun empty{{last, run.last, run.level, run.script}, {}, 0};
                            if (run.level & 1) parts.insert(parts.begin(), std::move(empty));
                            else parts.push_back(std::move(empty));
                        }
                    }
                    for (auto &part : parts) {
                        line.advanceX += part.shaped.advanceX;
                        line.runs.push_back(std::move(part));
                    }
                } else {
                    line.runs.push_back({run, {}, 0});
                }
            }
            if (line.advanceX < 0) throw std::runtime_error("Wrap requires nonnegative horizontal line advances");
            line.overflow = line.advanceX > width;
            return line;
        };
        std::vector<TextLine> result;
        std::size_t glyphCount = 0;
        for (std::size_t start = 0; start + 1 < graphemes.size();) {
            const auto cap = static_cast<std::size_t>(std::upper_bound(graphemes.begin(), graphemes.end(), graphemes[start] + 65536)
                - graphemes.begin() - 1);
            if (cap == start) throw std::runtime_error("Paragraph grapheme exceeds the 65536-byte shaping limit");
            auto end = static_cast<std::size_t>(std::upper_bound(prefix.begin() + start + 1, prefix.begin() + cap + 1,
                prefix[start] + width) - prefix.begin() - 1);
            end = std::max(end, start + 1);
            while (end < cap && nonIgnorableCount[end] == nonIgnorableCount[start]) ++end;
            while (end < cap && hanging[end]) ++end;
            auto legal = std::upper_bound(breaks.begin(), breaks.end(), graphemes[end]);
            bool preferred = legal != breaks.begin() && *std::prev(legal) > graphemes[start];
            if (preferred)
                end = static_cast<std::size_t>(std::lower_bound(graphemes.begin(), graphemes.end(), *std::prev(legal)) - graphemes.begin());
            auto line = measure(start, end);
            while (line.overflow && end > start + 1) {
                const auto content = std::lower_bound(graphemes.begin(), graphemes.end(), line.contentLast) - graphemes.begin();
                if (nonIgnorableCount[content] - nonIgnorableCount[start] <= 1) break;
                legal = std::lower_bound(breaks.begin(), breaks.end(), graphemes[end]);
                preferred = legal != breaks.begin() && *std::prev(legal) > graphemes[start];
                if (preferred)
                    end = static_cast<std::size_t>(std::lower_bound(graphemes.begin(), graphemes.end(), *std::prev(legal)) - graphemes.begin());
                else --end;
                line = measure(start, end);
            }
            // A paragraph ligature can overestimate the width of its first component.
            while (!preferred && !line.overflow && end < cap) {
                auto next = end + 1;
                while (next < cap && hanging[next]) ++next;
                auto candidate = measure(start, next);
                if (candidate.overflow) break;
                end = next;
                line = std::move(candidate);
                preferred = std::binary_search(breaks.begin(), breaks.end(), graphemes[end]);
            }
            for (const auto &run : line.runs) glyphCount += run.shaped.glyphs.size();
            if (glyphCount > 262144) throw std::runtime_error("Wrapped paragraph exceeds 262144 glyphs");
            result.push_back(std::move(line));
            start = end;
        }
        if (generation == resolver.generation()) return result;
    }
}

} // namespace HackerElite
