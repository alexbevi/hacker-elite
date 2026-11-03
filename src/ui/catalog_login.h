// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "ui/login_preview.h"
#include "ui/text_paragraph.h"

namespace HackerElite {

enum class TextAlignment { Start, Center, Right };

struct LoginTextLine {
    TextLine shaped;
    int left, right; // Logical pen/ink extent in pixels, including overhanging bearings.
    bool rightToLeft;
};

struct LoginTextBox {
    std::string id, text, locale;
    SDL_Rect bounds;
    FontRole role;
    TextAlignment alignment;
    std::vector<LoginTextLine> lines;
    int above, below, lineHeight;
};

class CatalogLogin {
public:
    // Prepares a static, fully revealed scene before SDL starts. Fonts must outlive it.
    CatalogLogin(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
                 const FontSet &fonts, bool forceLocalized = false);
    bool referenceEnglish() const { return _referenceEnglish; }
    const LoginPreviewText &referenceText() const { return _reference; }
    const std::vector<LoginTextBox> &boxes() const { return _boxes; }

private:
    bool _referenceEnglish;
    LoginPreviewText _reference;
    std::vector<LoginTextBox> _boxes;
};

class CatalogLoginPreview {
public:
    // Main thread. Renderer, assets and prepared scene outlive this texture cache.
    CatalogLoginPreview(SDL_Renderer &renderer, const LoginAssets &assets, const CatalogLogin &scene);
    void draw();

private:
    SDL_Renderer *_renderer;
    const LoginAssets *_assets;
    const CatalogLogin *_scene;
    std::unique_ptr<LoginPreview> _reference;
    std::array<std::unique_ptr<TextRenderer>, 3> _text;
    std::array<std::unique_ptr<ImageTexture>, 5> _images;
};

} // namespace HackerElite
