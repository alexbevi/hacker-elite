// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_box.h"
#include "i18n/text_buffer.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {

std::int64_t floorPixel(std::int64_t value) { return value / 64 - (value % 64 < 0); }
int pixel(std::int64_t value) {
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw std::runtime_error("Text ink exceeds the coordinate limit");
    return static_cast<int>(value);
}

} // namespace

std::vector<TextPart> splitTextLines(std::string_view text) {
    std::vector<TextPart> result;
    std::size_t first = 0;
    for (std::size_t i = 0; i < text.size();) {
        std::size_t length = 0;
        if (text[i] == '\r') length = text.substr(i, 2) == "\r\n" ? 2 : 1;
        else if (text[i] == '\n' || text[i] == '\v' || text[i] == '\f') length = 1;
        else if (text.substr(i, 2) == "\xc2\x85") length = 2;
        else if (text.substr(i, 3) == "\xe2\x80\xa8" || text.substr(i, 3) == "\xe2\x80\xa9") length = 3;
        if (!length) { ++i; continue; }
        if (result.size() == 127) throw std::runtime_error("Caption exceeds 128 hard lines");
        result.push_back({first, i, i + length});
        i += length;
        first = i;
    }
    result.push_back({first, text.size(), text.size()});
    return result;
}

namespace {

TextBox prepare(const IcuData &data, std::string text, std::string locale, std::string id,
                     const FontSet &fonts, SDL_Rect bounds, FontRole role, TextAlignment alignment, bool singleLine) {
    const TextBuffer validated(data, text);
    const auto parts = splitTextLines(text);
    if (singleLine && parts.size() != 1) throw std::invalid_argument("Single-line text contains a line break");
    TextBox box{std::move(id), text, locale, bounds, role, alignment, {}, 0, 0, 1, {}};
    const auto &cascade = fonts.cascade(role);
    std::vector<bool> used(cascade.size(), false);
    std::size_t glyphs = 0;
    for (const auto &part : parts) {
        const TextParagraph paragraph(data, text.substr(part.first, part.last - part.first), ParagraphDirection::AutoLeftToRight);
        std::vector<TextLine> lines;
        if (singleLine) {
            auto runs = paragraph.shape(cascade, locale);
            std::int64_t advance = 0;
            for (const auto &run : runs) advance += run.shaped.advanceX;
            lines.push_back({0, text.size(), text.size(), advance, false, std::move(runs)});
        } else lines = paragraph.wrap(cascade, locale, (bounds.w - 4) * 64);
        if (lines.size() > 4096 - box.lines.size()) throw std::runtime_error("Caption exceeds 4096 wrapped lines");
        for (auto &line : lines) {
            std::int64_t x = 0, y = 0, left = 0, right = (line.advanceX + 63) / 64;
            line.first += part.first;
            line.last += part.first;
            line.contentLast += part.first;
            for (auto &run : line.runs) {
                run.source.first += part.first;
                run.source.last += part.first;
                for (auto &position : run.shaped.glyphs) {
                    if (++glyphs > 262144) throw std::runtime_error("Caption exceeds 262144 glyphs");
                    position.cluster += static_cast<std::uint32_t>(part.first);
                    used[run.font] = true;
                    const auto &glyph = cascade.get(run.font).glyphByIndex(position.index);
                    if (glyph.width && glyph.height) {
                        const auto l = floorPixel(x + position.xOffset) + glyph.left;
                        const auto t = floorPixel(-y - position.yOffset) - glyph.top;
                        left = std::min(left, l);
                        right = std::max(right, l + glyph.width);
                        box.above = std::max(box.above, pixel(-t));
                        box.below = std::max(box.below, pixel(t + glyph.height));
                    }
                    x += position.xAdvance;
                    y += position.yAdvance;
                }
            }
            box.lines.push_back({std::move(line), pixel(left), pixel(right), (paragraph.baseLevel() & 1) != 0});
        }
        box.lines.back().shaped.last = part.end;
    }
    used[0] = true; // Empty lines retain the primary face's baseline/line metrics.
    for (std::size_t i = 0; i < used.size(); ++i) {
        if (!used[i]) continue;
        const auto &metrics = cascade.get(i).metrics();
        box.above = std::max(box.above, pixel(static_cast<std::int64_t>(std::ceil(metrics.ascent))));
        box.below = std::max(box.below, pixel(static_cast<std::int64_t>(std::ceil(-metrics.descent))));
        box.lineHeight = std::max(box.lineHeight, pixel(static_cast<std::int64_t>(std::ceil(metrics.height))));
    }
    box.lineHeight = std::max(box.lineHeight, pixel(std::int64_t{box.above} + box.below));
    return box;
}

} // namespace

TextBox prepareTextBox(const IcuData &data, std::string text, std::string locale, std::string id,
                       const FontSet &fonts, SDL_Rect bounds, FontRole role, TextAlignment alignment) {
    return prepare(data, std::move(text), std::move(locale), std::move(id), fonts, bounds, role, alignment, false);
}
TextBox prepareTextLine(const IcuData &data, std::string text, std::string locale, std::string id,
                        const FontSet &fonts, SDL_Rect bounds, FontRole role) {
    return prepare(data, std::move(text), std::move(locale), std::move(id), fonts, bounds, role, TextAlignment::Start, true);
}

bool textFits(const TextBox &box) {
    if (std::int64_t{box.lineHeight} * static_cast<std::int64_t>(box.lines.size() - 1) + box.above + box.below > box.bounds.h) return false;
    return std::all_of(box.lines.begin(), box.lines.end(), [&](const auto &line) {
        return !line.shaped.overflow && std::int64_t{line.right} - line.left <= box.bounds.w;
    });
}

std::vector<TextCluster> textClusters(const TextBoxLine &line) {
    std::vector<TextCluster> result;
    std::int64_t pen = 0;
    for (const auto &run : line.shaped.runs) {
        std::vector<std::size_t> boundaries{run.source.last};
        for (const auto &glyph : run.shaped.glyphs) boundaries.push_back(glyph.cluster);
        std::sort(boundaries.begin(), boundaries.end());
        boundaries.erase(std::unique(boundaries.begin(), boundaries.end()), boundaries.end());
        for (std::size_t i = 0; i < run.shaped.glyphs.size();) {
            const auto first = run.shaped.glyphs[i].cluster;
            const auto start = pen;
            do { pen += run.shaped.glyphs[i++].xAdvance; }
            while (i < run.shaped.glyphs.size() && run.shaped.glyphs[i].cluster == first);
            const auto end = *std::upper_bound(boundaries.begin(), boundaries.end(), first);
            result.push_back({first, end, static_cast<int>(std::floor(double(std::min(start, pen)) / 64)),
                static_cast<int>(std::ceil(double(std::max(start, pen)) / 64)), (run.source.level & 1) != 0});
        }
    }
    return result;
}

} // namespace HackerElite
