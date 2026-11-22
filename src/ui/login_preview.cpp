// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_preview.h"
#include "ui/tooltip.h"
#include "ui/button_manager.h"

#include <stdexcept>

namespace HackerElite {
namespace {

void check(bool result) {
    if (!result)
        throw std::runtime_error(std::string("Login preview: ") + SDL_GetError());
}

// The native stores a float scale before its extended-precision multiply.
int scaled(int value, int extent, int nominal) {
    const float scale = static_cast<float>(extent) / nominal;
    return static_cast<int>(value * static_cast<double>(scale));
}

Theme loadTheme(const Resources &resources) {
    const auto bytes = resources.read("graphics/theme.txt");
    Theme theme;
    theme.load(std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
    return theme;
}

} // namespace

LoginAssets::LoginAssets(const Resources &resources, const std::vector<std::vector<std::uint8_t>> &fallbacks,
                         int fontPointAdjustment)
    : theme(loadTheme(resources)), fonts(resources.read("fonts/dungeon.ttf"), fallbacks, fontPointAdjustment) {
    constexpr const char *names[] = {
        "graphics/mainmenu/uplinklogo.tif", "graphics/mainmenu/newgame.tif",
        "graphics/mainmenu/loadgame.tif", "graphics/mainmenu/options.tif",
        "graphics/mainmenu/exitgame.tif", "graphics/userid.tif", "graphics/proceed.tif"
    };
    for (std::size_t i = 0; i < images.size(); ++i) {
        images[i] = decodeTiff(resources.read(names[i]), names[i]);
        images[i].setAlpha(0.85f);
    }
}

LoginAssets::LoginAssets(const LoginAssets &source, int fontPointAdjustment)
    : theme(source.theme), fonts(source.fonts, fontPointAdjustment), images(source.images),
      pointerImages(source.pointerImages) {}

LoginPreview::LoginPreview(SDL_Renderer &renderer, const LoginAssets &assets)
    : _renderer(&renderer), _theme(&assets.theme),
      _smallText(renderer, assets.fonts.get(FontRole::Small)),
      _largeText(renderer, assets.fonts.get(FontRole::Large)) {
    for (std::size_t i = 0; i < _images.size(); ++i)
        _images[i] = std::make_unique<ImageTexture>(renderer, assets.images[i]);
    if (assets.pointerImages) for (std::size_t i = 0; i < 5; ++i) for (std::size_t j = 0; j < 2; ++j)
        _pointerImages[i][j] = std::make_unique<ImageTexture>(renderer, (*assets.pointerImages)[i][j]);
}

void LoginAssets::loadPointerImages(const Resources &resources) {
    std::array<std::array<Image, 2>, 5> staged;
    constexpr std::string_view paths[]{"mainmenu/newgame", "mainmenu/loadgame", "mainmenu/options", "mainmenu/exitgame", "proceed"};
    constexpr std::string_view suffix[]{"_h.tif", "_c.tif"};
    for (std::size_t i = 0; i < 5; ++i) for (std::size_t j = 0; j < 2; ++j) {
        const auto path = "graphics/" + std::string(paths[i]) + std::string(suffix[j]);
        staged[i][j] = decodeTiff(resources.read(path), path);
        staged[i][j].setAlpha(0.85f);
    }
    pointerImages = std::move(staged);
}

void LoginPreview::draw(const LoginPreviewText &text, const ButtonManager *buttons, TooltipView *tooltips) {
    const auto background = _theme->color("Background").rgb();
    const auto title = _theme->color("TitleText").rgb();
    const auto foreground = _theme->color("DefaultText").rgb();
    const auto field = _theme->color("PasswordBoxBackground").rgb();
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(_renderer));
    if (buttons && tooltips) tooltips->draw(*buttons);
    const auto image = [&](std::size_t index, SDL_Rect bounds) {
        check(SDL_SetRenderClipRect(_renderer, &bounds));
        const ImageTexture *texture = _images[index].get();
        const auto stateIndex = index >= 1 && index <= 4 ? index - 1 : 4;
        if (buttons && index != 0 && index != 5) {
            const auto state = buttons->state(buttons->get(loginImageControls[stateIndex]));
            if (state != ButtonState::Normal && _pointerImages[stateIndex][state == ButtonState::Pressed ? 1 : 0])
                texture = _pointerImages[stateIndex][state == ButtonState::Pressed ? 1 : 0].get();
        }
        texture->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        check(SDL_SetRenderClipRect(_renderer, nullptr));
    };
    const int center = scaled(320, 1024, 640);
    image(0, {center - 170, 75, 425, 60});
    const int sidebarX = scaled(600, 1024, 640), sidebarY = scaled(270, 768, 480);
    constexpr int offsets[] = {95, 68, 81, 45};
    for (std::size_t i = 0; i < text.sidebar.size(); ++i) {
        const int y = sidebarY + static_cast<int>(i) * 40;
        image(i + 1, {sidebarX, y, 32, 32});
        _largeText.drawLegacy(text.sidebar[i], sidebarX - offsets[i], y + 20, title);
    }
    const int panelY = scaled(265, 768, 480);
    image(5, {center - 110, panelY, 220, 120});
    check(SDL_SetRenderDrawColor(_renderer, field.r, field.g, field.b, 255));
    for (const int offset : {55, 81}) {
        const SDL_FRect bounds{static_cast<float>(center - 51), static_cast<float>(panelY + offset), 146, 15};
        check(SDL_RenderFillRect(_renderer, &bounds));
        if (buttons) {
            const auto id = offset == 55 ? "userid_name" : "userid_code";
            if (buttons->state(buttons->get(id)) != ButtonState::Normal) {
                check(SDL_SetRenderDrawColor(_renderer, foreground.r, foreground.g, foreground.b, 255));
                const SDL_FRect outline{bounds.x, bounds.y, 147, 15}; check(SDL_RenderRect(_renderer, &outline));
                check(SDL_SetRenderDrawColor(_renderer, field.r, field.g, field.b, 255));
            }
        }
    }
    image(6, {center + 30, panelY + 125, 80, 15});
    const SDL_Rect helpClip{center - 110, scaled(200, 768, 480), 240, scaled(50, 768, 480)};
    check(SDL_SetRenderClipRect(_renderer, &helpClip));
    for (std::size_t i = 0; i < text.help.size(); ++i)
        _smallText.drawLegacy(text.help[i], helpClip.x + 10, helpClip.y + 10 + static_cast<int>(i) * 15, foreground);
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    _largeText.drawLegacy(text.rosterTitle, scaled(35, 1024, 640), sidebarY + 5 + scaled(20, 768, 480) / 2, title);
    const SDL_Rect versionClip{984, 753, 40, 15};
    check(SDL_SetRenderClipRect(_renderer, &versionClip));
    _smallText.drawLegacy(text.version, 994, 763, foreground);
    check(SDL_SetRenderClipRect(_renderer, nullptr));
}

} // namespace HackerElite
