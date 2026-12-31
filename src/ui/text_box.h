// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font_set.h"
#include "ui/text_paragraph.h"

#include <SDL3/SDL_rect.h>
#include <optional>

namespace HackerElite {

enum class TextAlignment { Start, Center, Right, PenOrigin };

struct TextBoxLine {
    TextLine shaped;
    int left, right; // Logical pen/ink extent in pixels, including overhanging bearings.
    bool rightToLeft;
};
struct TextCluster {
    std::size_t first, last;
    int left, right;
    bool rtl;
};
// Visual pen intervals with original UTF-8 ranges; shared by caret/IME views.
std::vector<TextCluster> textClusters(const TextBoxLine &line);

struct TextBox {
    std::string id, text, locale;
    SDL_Rect bounds;
    FontRole role;
    TextAlignment alignment;
    std::vector<TextBoxLine> lines;
    int above, below, lineHeight;
    std::optional<int> baseline;
};

struct TextPart { std::size_t first, last, end; };

std::vector<TextPart> splitTextLines(std::string_view text);
// Strict UTF-8, retained source offsets and measured ink. Fonts outlive the result.
TextBox prepareTextBox(const IcuData &data, std::string text, std::string locale, std::string id,
                       const FontSet &fonts, SDL_Rect bounds, FontRole role, TextAlignment alignment);
// One unwrapped line; the owner clips horizontal overflow without shortening the value.
TextBox prepareTextLine(const IcuData &data, std::string text, std::string locale, std::string id,
                       const FontSet &fonts, SDL_Rect bounds, FontRole role);
bool textFits(const TextBox &box);

} // namespace HackerElite
