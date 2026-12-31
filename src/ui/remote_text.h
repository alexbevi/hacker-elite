// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"

namespace HackerElite {
enum class RemoteTextStyle {
    Title,
    Subtitle,
    Body,
    Button,
    MenuOption,
    DimmedMenuOption,
    ClippedText,
    Location,
    Text,
    LocalText,
    MiniTitle,
    OverlayTitle,
    MenuLabel,
    ClippedBody,
    ClippedTitle,
    InsetWrapped,
    ClippedButton,
    Column,
    DimmedColumn,
    GridCell,
    PanelText,
    InsetLarge,
    InsetMedium,
    CenteredButton,
    CenteredCaption,
    CenteredClippedButton,
    ClippedStatus
};
struct RemoteText {
    struct LinePlacement {
        SDL_Point origin;
        std::optional<SDL_Rect> clip;
    };

    std::string text;
    RemoteTextStyle style;
    FontRole role;
    SDL_Rect bounds;
    bool legacy;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
    std::optional<Rgb> ink{};
    bool legacyOverflow = false;
    std::optional<int> baseline{};
    std::optional<LinePlacement> linePlacement{};
};
bool referenceText(const CatalogSelection &message);
RemoteText prepareRemoteText(const IcuData &data, const FontSet &fonts, const CatalogSelection &selected,
                             RemoteTextStyle style, SDL_Rect bounds, bool referenceEnglish);

RemoteText prepareMeasuredLine(const IcuData &data, const FontSet &fonts, const CatalogSelection &selected,
                               FontRole role, int minimumHeight, int legacyBaseline, bool referenceEnglish);
RemoteText prepareMeasuredLine(const IcuData &data, const FontSet &fonts, const std::string &text,
                               const std::string &locale, FontRole role, int minimumHeight, int legacyBaseline,
                               bool legacy);
void positionMeasuredLine(RemoteText &line, SDL_Rect bounds, int baseline, Rgb ink);

class RemoteTextPainter {
public:
    // Renderer and fonts outlive these glyph caches.
    RemoteTextPainter(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    // Apply the caption's clip, cropped to a viewport when supplied, then restore the caller's clip.
    void draw(const RemoteText &part, std::uint8_t opacity = 255, const SDL_Rect *viewport = nullptr,
              SDL_Point origin = {});

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _foreground, _menuText, _titleText, _dimmedText;
    TextRenderer _small, _medium, _large;
};
} // namespace HackerElite
