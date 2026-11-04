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

#include "ui/phone_dialler.h"
#include <algorithm>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr const char *digits[]{"one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};
constexpr const char *ids[]{"dialler.bg", "dialler.one", "dialler.two", "dialler.three", "dialler.four", "dialler.five",
    "dialler.six", "dialler.seven", "dialler.eight", "dialler.nine", "dialler.number"};
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
void PhoneDialler::preload() {
    if (!_resources) throw std::runtime_error("Dialler requires selected retail resources");
    if (!_images) {
        auto images = std::make_shared<Images>();
        for (std::size_t i = 0; i < 9; ++i) for (std::size_t state = 0; state < 2; ++state) {
            const auto path = std::string("graphics/dialler/") + digits[i] + (state ? "_h.tif" : ".tif");
            (*images)[i][state] = decodeTiff(_resources->read(path), path);
            (*images)[i][state].setAlpha(0.85f);
        }
        _images = std::move(images);
    }
}
void PhoneDialler::show(int x, int y) {
    if (x < 10 || y < 10 || x > 4096 || y > 4096) throw std::invalid_argument("Dialler origin must be 10..4096");
    if (_visible) return; // Native redial retains visible geometry and caption.
    preload();
    _recreate = bool(_controls[0]);
    _x = x; _y = y; _prefix.clear(); _digit = 0; _displayChanged = false; _visible = true;
}
void PhoneDialler::display(std::string prefix, int digit) {
    if (!_visible) throw std::invalid_argument("Dialler display requires a visible widget");
    if (digit < 1 || digit > 9) throw std::invalid_argument("Dialler highlight must be 1..9");
    // Native uses a 64-byte prefix buffer. Protocol text stays separate from catalogs.
    if (prefix.size() > 63 || !std::all_of(prefix.begin(), prefix.end(), [](unsigned char c) { return c >= 32 && c < 127; }))
        throw std::invalid_argument("Dialler prefix requires at most 63 printable ASCII bytes");
    _font->shapeRun(prefix, {TextDirection::LeftToRight, "Latn", "en"});
    _prefix = std::move(prefix); _digit = digit; _displayChanged = true;
}
void PhoneDialler::publish(ButtonManager &buttons) {
    auto caption = _displayChanged ? _prefix : std::string{};
    if (_visible && (!_controls[0] || _recreate)) {
        for (std::size_t i = 0; i < _controls.size(); ++i)
            if (const auto existing = buttons.get(ids[i]); existing && existing != _controls[i])
                throw std::runtime_error("Dialler control is already owned");
    }
    if (!_visible || _recreate) {
        for (auto &control : _controls) { buttons.remove(control); control.reset(); }
        _recreate = false;
        if (!_visible) return;
    }
    if (!_controls[0]) {
        _controls[0] = buttons.add(ids[0], {_x - 10, _y - 10, 120, 140});
        for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move}) _controls[0]->on(action, {});
        for (std::size_t i = 0; i < 9; ++i) {
            _controls[i + 1] = buttons.add(ids[i + 1], {_x + static_cast<int>(i % 3) * 36, _y + static_cast<int>(i / 3) * 36, 29, 29});
            _controls[i + 1]->caption = std::to_string(i + 1);
        }
        _controls[10] = buttons.add(ids[10], {_x, _y + 108, 101, 15});
    }
    if (_displayChanged) {
        _controls[10]->caption = std::move(caption); buttons.highlight(_controls[static_cast<std::size_t>(_digit)]);
        _displayChanged = false;
    }
    for (const auto id : ids) buttons.bringToFront(id);
    buttons.bringToFront("onboarding_return");
}
PhoneDiallerView::PhoneDiallerView(SDL_Renderer &renderer, const Font &font, const Theme &theme)
    : _renderer(&renderer), _font(&font), _foreground(theme.color("DefaultText").rgb()), _border(theme.color("PanelBorder").rgb()),
      _backgrounds(renderer, theme), _text(renderer, font) {}
void PhoneDiallerView::prepare(const PhoneDialler &dialler) {
    if (dialler._images && _images != dialler._images) {
        std::array<std::array<std::unique_ptr<ImageTexture>, 2>, 9> textures;
        for (std::size_t i = 0; i < 9; ++i) for (std::size_t state = 0; state < 2; ++state)
            textures[i][state] = std::make_unique<ImageTexture>(*_renderer, (*dialler._images)[i][state]);
        _textures = std::move(textures); _images = dialler._images;
    }
}
void PhoneDiallerView::draw(const PhoneDialler &dialler, const ButtonManager &buttons) {
    if (!dialler._visible) return;
    prepare(dialler);
    if (const auto &background = dialler._controls[0]; buttons.contains(background)) {
        const auto bounds = background->bounds; check(SDL_SetRenderClipRect(_renderer, &bounds));
        _backgrounds.panel(bounds); check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
        const SDL_FRect border{static_cast<float>(bounds.x),static_cast<float>(bounds.y),static_cast<float>(bounds.w),static_cast<float>(bounds.h)};
        check(SDL_RenderRect(_renderer,&border));
    }
    for (std::size_t i = 0; i < 9; ++i) if (const auto &key = dialler._controls[i + 1]; buttons.contains(key)) {
        check(SDL_SetRenderClipRect(_renderer,&key->bounds));
        _textures[i][buttons.state(key) == ButtonState::Normal ? 0 : 1]->draw(key->bounds.x,key->bounds.y,ImageDrawMode::Opaque);
    }
    if (const auto &number = dialler._controls[10]; buttons.contains(number)) {
        const auto bounds = number->bounds; check(SDL_SetRenderClipRect(_renderer,&bounds));
        _backgrounds.button(bounds, buttons.state(number));
        _text.drawLegacy(number->caption, bounds.x + (bounds.w - _font->layoutLegacy(number->caption).width) / 2,
            bounds.y + bounds.h / 2 + 2, _foreground);
    }
    check(SDL_SetRenderClipRect(_renderer,nullptr));
}
} // namespace HackerElite
