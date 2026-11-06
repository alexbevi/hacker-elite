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
SDL_Rect textBounds(SDL_Rect bounds) {
    if (bounds.x < 0 || bounds.y < 0 || bounds.x > 16384 || bounds.y > 16384 || bounds.w < 32 || bounds.h < 31 ||
        bounds.w > 16384 || bounds.h > 16384)
        throw std::invalid_argument("Invalid scroll-text bounds");
    return {bounds.x, bounds.y, bounds.w - 16, bounds.h};
}
int itemCount(const WrappedText &value, bool editable) {
    if (editable || value.shaped)
        return static_cast<int>(value.lineCount()) + 2;
    if (value.text.size() > 4) {
        const int count = static_cast<int>(wrapLegacyText(value.text, value.bounds.w + 16, *value.font).size()) + 2;
        if (count > 3)
            return count;
    }
    return 15;
}
void validateLayout(const WrappedText &value) {
    if (value.shaped)
        for (const auto &line : value.shaped->lines)
            if (line.shaped.overflow || line.right - line.left > value.shaped->bounds.w)
                throw std::runtime_error("Scroll text has an unbreakable line outside its region");
}
} // namespace
ScrollText::ScrollText(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
                       ButtonManager &buttons, const Resources &resources, std::string name, SDL_Rect bounds,
                       WrappedTextInput value, ScrollBarText tips, ScrollTextOptions options)
    : _renderer(&renderer), _buttons(&buttons), _bounds(textBounds(bounds)), _data(&data), _fonts(&fonts),
      _reference(value.referenceEnglish), _editable(options.editable),
      _layout(prepareWrappedText(data, fonts, value, _bounds)), _text(renderer, fonts.cascade(FontRole::Small)),
      _backgrounds(renderer, theme), _color(theme.color("DefaultText").rgb()),
      _highlight(theme.color("ButtonHighlightedB").rgb()), _pressed(theme.color("ButtonClickedB").rgb()) {
    validateLayout(_layout);
    const int count = itemCount(_layout, _editable), window = std::max(1, bounds.h / _layout.lineHeight);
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
    _control->caption = std::move(value.text);
    for (auto action : {PointerAction::Down, PointerAction::Up})
        _control->on(action, {});
    if (_editable)
        buttons.makeEditable(_control->id());
    else
        _control->on(PointerAction::Move, {});
    _scroll = std::make_unique<ScrollBar>(buttons, name, SDL_Rect{bounds.x + bounds.w - 15, bounds.y, 15, bounds.h},
                                          window, images, ScrollBar::Callback{}, std::move(tips));
    _count = count;
    _window = window;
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
    _layout.draw(_text, _scroll->index(), _color);
    check(SDL_SetRenderClipRect(_renderer, clipped ? &previous : nullptr));
    _view->draw(*_scroll);
}
void ScrollText::setText(WrappedTextInput value, TextPublication publication) {
    if (!_scroll || !_buttons->contains(_control))
        throw std::runtime_error("Scroll text is not registered");
    value.referenceEnglish = value.referenceEnglish && _reference && publication != TextPublication::Preview;
    auto prepared = prepareWrappedText(*_data, *_fonts, value, _bounds);
    validateLayout(prepared);
    auto caption = prepared.text;
    const int count = itemCount(prepared, _editable), window = std::max(1, _bounds.h / prepared.lineHeight);
    if (publication == TextPublication::Preview && !_committed)
        _committed = Preview{std::move(_layout), _count, _window, _scroll->index()};
    else if (publication == TextPublication::Committed)
        _committed.reset();
    _layout = std::move(prepared);
    _count = count;
    _window = window;
    if (publication == TextPublication::Committed)
        _control->caption.swap(caption);
    _scroll->setWindowSize(window);
    _scroll->setNumItems(count);
}
void ScrollText::restorePreview() {
    if (!_committed)
        return;
    _layout = std::move(_committed->layout);
    _count = _committed->count;
    _window = _committed->window;
    const auto index = _committed->index;
    _committed.reset();
    if (_scroll) {
        _scroll->setWindowSize(_window);
        _scroll->setNumItems(_count);
        _scroll->setIndex(index);
    }
}
SDL_Point ScrollText::caret(std::size_t byteOffset) const {
    return _layout.caret(byteOffset, _scroll ? _scroll->index() : 0);
}
void ScrollText::decorate(std::size_t first, std::size_t cursor, std::size_t last) {
    if (!_scroll || !_buttons->contains(_control))
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect bounds;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &bounds : nullptr); }
    } restore{_renderer, clipped, previous};
    SDL_Rect area = _bounds;
    if (clipped && !SDL_GetRectIntersection(&area, &previous, &area))
        return;
    check(SDL_SetRenderClipRect(_renderer, &area));
    _layout.decorate(*_renderer, first, cursor, last, _scroll->index(), _color);
}
} // namespace HackerElite
