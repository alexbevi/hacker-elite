// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/button_background.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace HackerElite {
Image makeButtonBackground(int width, int height, ThemeColor a, ThemeColor b) {
    if (width <= 0 || height <= 0 ||
        static_cast<std::uint64_t>(width) * height > std::numeric_limits<std::size_t>::max() / 4)
        throw std::invalid_argument("Invalid button background dimensions");
    Image image{static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height), {}};
    image.rgba.reserve(static_cast<std::size_t>(width) * height * 4);
    const auto clamp = [](ThemeColor c) {
        return ThemeColor{std::clamp(c.red, 0.f, 1.f), std::clamp(c.green, 0.f, 1.f), std::clamp(c.blue, 0.f, 1.f)};
    };
    a = clamp(a);
    b = clamp(b);
    const float stepX = 1.f / width, stepY = 1.f / height;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const float weight = std::abs((x + .125f) * stepX - (y + .125f) * stepY);
            const auto color = ThemeColor{b.red + (a.red - b.red) * weight, b.green + (a.green - b.green) * weight,
                                          b.blue + (a.blue - b.blue) * weight}
                                   .rgb();
            image.rgba.insert(image.rgba.end(), {color.r, color.g, color.b, 255});
        }
    return image;
}
ButtonBackgrounds::ButtonBackgrounds(SDL_Renderer &renderer, const Theme &theme) : _renderer(&renderer) {
    constexpr std::string_view names[]{"PanelBackground", "ButtonNormal", "ButtonHighlighted", "ButtonClicked"};
    for (std::size_t i = 0; i < _palettes.size(); ++i)
        _palettes[i] = {theme.color(std::string(names[i]) + "A"), theme.color(std::string(names[i]) + "B")};
}
void ButtonBackgrounds::panel(SDL_Rect bounds) { background(bounds, 0); }
void ButtonBackgrounds::button(SDL_Rect bounds, ButtonState state) {
    background(bounds, state == ButtonState::Pressed ? 3 : state == ButtonState::Highlighted ? 2 : 1);
}
void ButtonBackgrounds::background(SDL_Rect bounds, int palette) {
    const std::array key{bounds.w, bounds.h, palette};
    auto found = _backgrounds.find(key);
    if (found == _backgrounds.end()) {
        auto image = makeButtonBackground(bounds.w, bounds.h, _palettes[palette][0], _palettes[palette][1]);
        auto texture = std::make_unique<ImageTexture>(*_renderer, image, ImageSampling::Nearest, TexturePurpose::ButtonBackground);
        found = _backgrounds.emplace(key, std::move(texture)).first;
    }
    found->second->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
}

} // namespace HackerElite
