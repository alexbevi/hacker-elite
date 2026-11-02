// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_paragraph.h"
#include "i18n/text_buffer.h"

#include <unicode/ubidi.h>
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
    std::vector<Scalar> scalars;
    std::vector<UChar> units;
    const auto length = static_cast<int32_t>(input.size());
    for (int32_t i = 0; i < length;) {
        const auto first = i;
        UChar32 value;
        U8_NEXT(input.data(), i, length, value);
        if (value == '\r' || value == '\n' || value == '\t' || value == 0xb || value == 0xc
            || value == 0x85 || value == 0x2028 || value == 0x2029 || u_charDirection(value) == U_BLOCK_SEPARATOR)
            throw std::invalid_argument("Paragraph contains a separator or tab; split blocks before analysis");
        scalars.push_back({value, static_cast<std::size_t>(first), static_cast<std::size_t>(i), static_cast<int32_t>(units.size())});
        if (value > 0xffff) units.push_back(U16_LEAD(value));
        units.push_back(value > 0xffff ? U16_TRAIL(value) : static_cast<UChar>(value));
    }
    if (units.empty()) {
        _baseLevel = requested & 1;
        return;
    }
    UErrorCode status = U_ZERO_ERROR;
    std::unique_ptr<UBiDi, decltype(&ubidi_close)> bidi(ubidi_openSized(static_cast<int32_t>(units.size()), 0, &status), ubidi_close);
    checked(status);
    // ICU retains this UTF-16 view until the local bidi owner is destroyed.
    ubidi_setPara(bidi.get(), units.data(), static_cast<int32_t>(units.size()), requested, nullptr, &status);
    checked(status);
    _baseLevel = ubidi_getParaLevel(bidi.get());
    const auto levels = ubidi_getLevels(bidi.get(), &status);
    checked(status);
    const auto spans = itemize(scalars, boundaries.byteOffsets());
    std::size_t scriptSpan = 0;
    for (const auto &scalar : scalars) {
        while (scalar.first >= spans[scriptSpan].last) ++scriptSpan;
        const auto script = std::string(uscript_getShortName(spans[scriptSpan].script));
        const auto level = levels[scalar.unit];
        if (!_runs.empty() && _runs.back().script == script && _runs.back().level == level)
            _runs.back().last = scalar.last;
        else _runs.push_back({scalar.first, scalar.last, level, script});
    }
    std::vector<UBiDiLevel> runLevels;
    for (const auto &run : _runs) runLevels.push_back(run.level);
    std::vector<int32_t> order(_runs.size());
    ubidi_reorderVisual(runLevels.data(), static_cast<int32_t>(runLevels.size()), order.data());
    for (const auto index : order) _visualOrder.push_back(static_cast<std::size_t>(index));
}

std::vector<ShapedParagraphRun> TextParagraph::shape(const Font &font, std::string_view language) const {
    std::vector<ShapedParagraphRun> result;
    if (_runs.empty()) {
        font.shapeRange(_text, 0, 0, {TextDirection::LeftToRight, "Zyyy", std::string(language)});
        return result;
    }
    result.reserve(_runs.size());
    std::size_t glyphs = 0;
    for (const auto index : _visualOrder) {
        const auto &run = _runs[index];
        const RunProperties properties{run.level & 1 ? TextDirection::RightToLeft : TextDirection::LeftToRight,
                                       run.script, std::string(language)};
        auto shaped = font.shapeRange(_text, run.first, run.last, properties);
        glyphs += shaped.glyphs.size();
        if (glyphs > 262144)
            throw std::runtime_error("Shaped paragraph exceeds 262144 glyphs");
        result.push_back({run, std::move(shaped)});
    }
    return result;
}

} // namespace HackerElite
