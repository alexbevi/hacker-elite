// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/remote_text.h"

namespace HackerElite {
struct WrappedTextInput {
    std::string text, locale;
    bool referenceEnglish;
};
WrappedTextInput wrappedTextInput(const CatalogSelection &value, bool referenceEnglish);
struct WrappedText {
    std::string text;
    SDL_Rect bounds;
    const Font *font;
    std::vector<std::string> legacy;
    std::optional<TextBox> shaped;
    int lineHeight = 15;
    std::size_t lineCount() const;
    void draw(TextRenderer &renderer, int firstLine, Rgb color) const;
    SDL_Point caret(std::size_t byteOffset, int firstLine) const;
    void decorate(SDL_Renderer &renderer, std::size_t first, std::size_t cursor, std::size_t last, int firstLine,
                  Rgb color) const;
};
// Fixed native insets/baselines for reference ASCII; measured Unicode otherwise.
// Rendering is clipped by the caller. Fonts outlive the prepared value.
WrappedText prepareWrappedText(const IcuData &data, const FontSet &fonts, const CatalogSelection &value,
                               SDL_Rect bounds, bool referenceEnglish);
WrappedText prepareWrappedText(const IcuData &data, const FontSet &fonts, const WrappedTextInput &value,
                               SDL_Rect bounds);
} // namespace HackerElite
