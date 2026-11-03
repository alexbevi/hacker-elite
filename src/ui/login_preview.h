// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"
#include "ui/font_set.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"

namespace HackerElite {

struct LoginPreviewText {
    std::array<std::string, 4> sidebar;
    std::string rosterTitle;
    std::array<std::string, 3> help;
    std::string version;
};

class LoginAssets {
public:
    explicit LoginAssets(const Resources &resources, const std::vector<std::vector<std::uint8_t>> &fallbacks = {});
    Theme theme;
    FontSet fonts;
    std::array<Image, 7> images;
};

class LoginPreview {
public:
    // Main thread; renderer and assets must outlive the preview.
    LoginPreview(SDL_Renderer &renderer, const LoginAssets &assets);
    // Owns the whole 1024x768 frame's draw/clip state. No actions or profile access.
    void draw(const LoginPreviewText &text);

private:
    SDL_Renderer *_renderer;
    const Theme *_theme;
    TextRenderer _smallText, _largeText;
    std::array<std::unique_ptr<ImageTexture>, 7> _images;
};

} // namespace HackerElite
