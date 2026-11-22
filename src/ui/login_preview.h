// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/resources.h"
#include "ui/font_set.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"

#include <optional>

namespace HackerElite {

class ButtonManager;
class TooltipView;
inline constexpr std::array<std::string_view, 5> loginImageControls{"newgame", "retireagent", "options", "exitgame", "userid_proceed"};

struct LoginPreviewText {
    std::array<std::string, 4> sidebar;
    std::string rosterTitle;
    std::array<std::string, 3> help;
    std::string version;
};

class LoginAssets {
public:
    explicit LoginAssets(const Resources &resources, const std::vector<std::vector<std::uint8_t>> &fallbacks = {},
                         int fontPointAdjustment = 0);
    LoginAssets(const LoginAssets &source, int fontPointAdjustment);
    Theme theme;
    FontSet fonts;
    std::array<Image, 7> images;
    void loadPointerImages(const Resources &resources);
    std::optional<std::array<std::array<Image, 2>, 5>> pointerImages;
};

class LoginPreview {
public:
    // Main thread; renderer and assets must outlive the preview.
    LoginPreview(SDL_Renderer &renderer, const LoginAssets &assets);
    // Owns the whole 1024x768 frame's draw/clip state. No actions or profile access.
    void draw(const LoginPreviewText &text, const ButtonManager *buttons = nullptr, TooltipView *tooltips = nullptr);

private:
    SDL_Renderer *_renderer;
    const Theme *_theme;
    TextRenderer _smallText, _largeText;
    std::array<std::unique_ptr<ImageTexture>, 7> _images;
    std::array<std::array<std::unique_ptr<ImageTexture>, 2>, 5> _pointerImages;
};

} // namespace HackerElite
