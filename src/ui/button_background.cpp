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

#include "ui/button_background.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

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
        found = _backgrounds.emplace(key, std::make_unique<ImageTexture>(*_renderer, image)).first;
    }
    found->second->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
}

} // namespace HackerElite
