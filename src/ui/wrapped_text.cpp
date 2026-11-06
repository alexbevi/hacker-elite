/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/wrapped_text.h"
#include "ui/legacy_text.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
int origin(const TextBox &box, const TextBoxLine &line) {
    return line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
}
int caretX(const TextBox &box, const TextBoxLine &line, std::size_t offset) {
    const auto spans = textClusters(line);
    const int left = origin(box, line);
    for (const auto &span : spans)
        if (span.first == offset)
            return left + (span.rtl ? span.right : span.left);
    for (const auto &span : spans)
        if (span.first < offset && offset <= span.last)
            return left + (span.rtl ? span.left : span.right);
    const TextCluster *previous = nullptr;
    for (const auto &span : spans)
        if (span.last <= offset && (!previous || span.last > previous->last))
            previous = &span;
    return left + (previous ? (previous->rtl ? previous->left : previous->right) : 0);
}
} // namespace
WrappedTextInput wrappedTextInput(const CatalogSelection &value, bool reference) {
    return {value.message.text, value.message.locale,
            reference && value.provider == "org.hackerelite.base" && value.message.locale == "en"};
}
WrappedText prepareWrappedText(const IcuData &data, const FontSet &fonts, const CatalogSelection &value,
                               SDL_Rect bounds, bool reference) {
    return prepareWrappedText(data, fonts, wrappedTextInput(value, reference), bounds);
}
WrappedText prepareWrappedText(const IcuData &data, const FontSet &fonts, const WrappedTextInput &value,
                               SDL_Rect bounds) {
    if (bounds.x < 0 || bounds.y < 0 || bounds.x > 16384 || bounds.y > 16384 || bounds.w < 16 || bounds.w > 16384 ||
        bounds.h < 1 || bounds.h > 16384 || value.text.size() > 65536)
        throw std::invalid_argument("Invalid wrapped-text region or length");
    WrappedText result{value.text, bounds, &fonts.get(FontRole::Small), {}, {}, 15};
    const bool legacy =
        value.referenceEnglish && std::ranges::all_of(value.text, [](unsigned char c) { return c < 128; });
    if (legacy) {
        result.legacy = wrapLegacyText(result.text, bounds.w, *result.font);
        for (const auto &line : result.legacy)
            result.font->shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
    } else {
        result.shaped =
            prepareTextBox(data, result.text, value.locale, "wrapped.text", fonts,
                           {bounds.x + 10, bounds.y, bounds.w - 10, bounds.h}, FontRole::Small, TextAlignment::Start);
        result.lineHeight = std::max(15, result.shaped->lineHeight);
    }
    return result;
}
std::size_t WrappedText::lineCount() const { return shaped ? shaped->lines.size() : legacy.size(); }
void WrappedText::draw(TextRenderer &renderer, int firstLine, Rgb color) const {
    if (firstLine < 0)
        throw std::invalid_argument("Wrapped text requires a nonnegative scroll index");
    if (shaped) {
        int baseline = bounds.y + std::max(10, shaped->above);
        for (std::size_t i = static_cast<std::size_t>(firstLine);
             i < shaped->lines.size() && baseline - shaped->above < bounds.y + bounds.h; ++i) {
            const auto &line = shaped->lines[i];
            renderer.drawShaped(line.shaped.runs, origin(*shaped, line), baseline, color);
            baseline += lineHeight;
        }
    } else {
        const int last = firstLine + (bounds.h - 10) / 15;
        for (int i = firstLine; i < static_cast<int>(legacy.size()) && i <= last; ++i)
            renderer.drawLegacy(legacy[static_cast<std::size_t>(i)], bounds.x + 10,
                                bounds.y + 10 + (i - firstLine) * 15, color);
    }
}
SDL_Point WrappedText::caret(std::size_t byteOffset, int firstLine) const {
    if (shaped) {
        for (std::size_t i = 0; i < shaped->lines.size(); ++i) {
            const auto &line = shaped->lines[i];
            if (byteOffset < line.shaped.last || i + 1 == shaped->lines.size())
                return {caretX(*shaped, line, byteOffset),
                        bounds.y + std::max(10, shaped->above) + (static_cast<int>(i) - firstLine) * lineHeight};
        }
    }
    const auto row = legacy.size() > 1 ? legacy.size() - 2 : 0;
    return {bounds.x + 10 + static_cast<int>(std::ceil(font->layoutLegacy(legacy.at(row)).advance)),
            bounds.y + 10 + (static_cast<int>(row) - firstLine) * 15};
}
void WrappedText::decorate(SDL_Renderer &renderer, std::size_t first, std::size_t cursor, std::size_t last,
                           int firstLine, Rgb color) const {
    if (!shaped)
        throw std::logic_error("Composition requires shaped text");
    check(SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255));
    for (std::size_t i = 0; i < shaped->lines.size(); ++i) {
        const auto &line = shaped->lines[i];
        const int y =
            bounds.y + std::max(10, shaped->above) + (static_cast<int>(i) - firstLine) * lineHeight + shaped->below;
        if (y < bounds.y || y >= bounds.y + bounds.h)
            continue;
        const int x = origin(*shaped, line);
        for (const auto &span : textClusters(line)) {
            if (span.last <= first)
                continue;
            check(SDL_RenderLine(&renderer, float(x + span.left), float(y), float(x + span.right), float(y)));
            if (last > cursor && span.first < last && span.last > cursor)
                check(
                    SDL_RenderLine(&renderer, float(x + span.left), float(y - 1), float(x + span.right), float(y - 1)));
        }
    }
    const auto point = caret(cursor, firstLine);
    const auto x = float(std::clamp(point.x, bounds.x, bounds.x + bounds.w - 1));
    const auto top = std::max(bounds.y, point.y - shaped->above),
               bottom = std::min(bounds.y + bounds.h - 1, point.y + shaped->below);
    if (top <= bottom)
        check(SDL_RenderLine(&renderer, x, float(top), x, float(bottom)));
}
} // namespace HackerElite
