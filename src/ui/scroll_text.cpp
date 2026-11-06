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

#include "ui/scroll_text.h"
#include "ui/legacy_text.h"
#include "resources/image.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
ScrollText::ScrollText(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
                       ButtonManager &buttons, const Resources &resources, std::string name, SDL_Rect bounds,
                       CatalogSelection value, bool reference, ScrollBarText tips)
    : _renderer(&renderer), _buttons(&buttons), _bounds{bounds.x, bounds.y, bounds.w - 16, bounds.h},
      _text(renderer, fonts.cascade(FontRole::Small)), _backgrounds(renderer, theme),
      _color(theme.color("DefaultText").rgb()), _highlight(theme.color("ButtonHighlightedB").rgb()),
      _pressed(theme.color("ButtonClickedB").rgb()) {
    if (bounds.x < 0 || bounds.y < 0 || bounds.x > 16384 || bounds.y > 16384 || bounds.w < 32 || bounds.h < 31 ||
        bounds.w > 16384 || bounds.h > 16384 || value.message.text.size() > 65536)
        throw std::invalid_argument("Invalid scroll-text bounds or length");
    const bool legacy = reference && value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
                        std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
    int count = 15, window = bounds.h / 15;
    if (legacy) {
        _lines = wrapLegacyText(value.message.text, _bounds.w, fonts.get(FontRole::Small));
        for (const auto &line : _lines)
            fonts.get(FontRole::Small).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
        if (value.message.text.size() > 4) {
            const int wrapped =
                static_cast<int>(wrapLegacyText(value.message.text, bounds.w, fonts.get(FontRole::Small)).size()) + 2;
            if (wrapped > 3)
                count = wrapped;
        }
    } else {
        _shaped =
            prepareTextBox(data, value.message.text, value.message.locale, name, fonts,
                           {bounds.x + 10, bounds.y, _bounds.w - 10, bounds.h}, FontRole::Small, TextAlignment::Start);
        for (const auto &line : _shaped->lines)
            if (line.shaped.overflow || line.right - line.left > _shaped->bounds.w)
                throw std::runtime_error("Scroll text has an unbreakable line outside its region");
        _shaped->lineHeight = std::max(15, _shaped->lineHeight);
        window = std::max(1, bounds.h / _shaped->lineHeight);
        count = static_cast<int>(_shaped->lines.size()) + 2;
    }
    auto images = std::make_shared<ScrollBarImages>();
    constexpr std::array suffixes{"", "_h", "_c"};
    for (unsigned i = 0; i < 3; ++i)
        for (unsigned direction = 0; direction < 2; ++direction) {
            const auto path = std::string("graphics/") + (direction ? "down" : "up") + suffixes[i] + ".tif";
            (direction ? images->down : images->up)[i] =
                std::make_shared<const Image>(decodeTiff(resources.read(path), path));
        }
    ButtonManager::Replacement transaction(buttons, {});
    if (buttons.get(name + " box"))
        throw std::runtime_error("Scroll text is already owned");
    _control = buttons.add(name + " box", _bounds);
    _control->caption = std::move(value.message.text);
    for (auto action : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
        _control->on(action, {});
    _scroll = std::make_unique<ScrollBar>(buttons, name, SDL_Rect{bounds.x + bounds.w - 15, bounds.y, 15, bounds.h},
                                          window, images, ScrollBar::Callback{}, std::move(tips));
    _scroll->setNumItems(count);
    _view = std::make_unique<ScrollBarView>(renderer, theme, *_scroll);
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
ScrollText::~ScrollText() { cancel(); }
void ScrollText::cancel() {
    _view.reset();
    _scroll.reset();
    _buttons->remove(_control);
    _control.reset();
}
std::vector<std::shared_ptr<Button>> ScrollText::registrations() const {
    std::vector<std::shared_ptr<Button>> result;
    if (_control)
        result.push_back(_control);
    if (_scroll)
        result.insert(result.end(), _scroll->registrations().begin(), _scroll->registrations().end());
    return result;
}
void ScrollText::event(const SDL_Event &event) {
    if (_scroll)
        _scroll->event(*_renderer, event);
}
void ScrollText::draw() {
    if (!_scroll || !_buttons->contains(_control))
        return;
    for (const auto &control : _scroll->registrations())
        if (!_buttons->contains(control))
            return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
    SDL_Rect region = _bounds;
    if (clipped && !SDL_GetRectIntersection(&region, &previous, &region))
        return;
    check(SDL_SetRenderClipRect(_renderer, &region));
    const auto state = _buttons->state(_control);
    _backgrounds.button(_bounds, state);
    if (state != ButtonState::Normal) {
        const auto color = state == ButtonState::Pressed ? _pressed : _highlight;
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, 255));
        const SDL_FRect frame{float(_bounds.x), float(_bounds.y), float(_bounds.w), float(_bounds.h)};
        check(SDL_RenderRect(_renderer, &frame));
    }
    const int first = _scroll->index();
    if (_shaped) {
        int baseline = _bounds.y + std::max(10, _shaped->above);
        for (std::size_t i = static_cast<std::size_t>(first);
             i < _shaped->lines.size() && baseline - _shaped->above < _bounds.y + _bounds.h; ++i) {
            const auto &line = _shaped->lines[i];
            const int x =
                line.rightToLeft ? _shaped->bounds.x + _shaped->bounds.w - line.right : _shaped->bounds.x - line.left;
            _text.drawShaped(line.shaped.runs, x, baseline, _color);
            baseline += _shaped->lineHeight;
        }
    } else {
        const int last = first + (_bounds.h - 10) / 15;
        for (int i = first; i < static_cast<int>(_lines.size()) && i <= last; ++i)
            _text.drawLegacy(_lines[static_cast<std::size_t>(i)], _bounds.x + 10, _bounds.y + 10 + (i - first) * 15,
                             _color);
    }
    check(SDL_SetRenderClipRect(_renderer, clipped ? &previous : nullptr));
    _view->draw(*_scroll);
}
} // namespace HackerElite
