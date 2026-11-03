// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/tooltip.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <iterator>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}

Tooltip::Tooltip(ButtonManager &buttons, const IcuData &data, const FontSet &fonts,
                 std::string locale, int height, bool referenceEnglish)
    : _buttons(&buttons), _data(data), _fonts(&fonts), _locale(std::move(locale)),
      _height(height), _reference(referenceEnglish), _caption(data) {
    if (height < 15) throw std::invalid_argument("Tooltip requires a screen at least 15 pixels high");
    _full = _shown = prepare("");
}

Tooltip::Presentation Tooltip::prepare(std::string text) const {
    if (text.size() > 65536) throw std::runtime_error("Tooltip exceeds the 65536-byte rendering limit");
    const TextBuffer validated(_data, text);
    Presentation result{{0, _height - 15, 500, 15}, {}, {}};
    if (text.empty() || text == " ") return result;
    if (_reference && std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; })) {
        const auto &font = _fonts->get(FontRole::Small);
        result.legacy = wrapLegacyText(text, 500, font);
        for (const auto &line : result.legacy) {
            font.shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
            font.layoutLegacy(line);
        }
    } else {
        auto box = prepareTextBox(_data, std::move(text), _locale, "tooltip", *_fonts,
                                  {10, 0, 480, _height}, FontRole::Small, TextAlignment::Start);
        const auto needed = std::int64_t{box.above} + box.below
            + static_cast<std::int64_t>(box.lines.size() - 1) * box.lineHeight + 4;
        if (needed > _height || !textFits(box)) throw std::runtime_error("Tooltip text/ink does not fit the screen");
        const int height = std::max(15, static_cast<int>(needed));
        result.bounds = {0, _height - height, 500, height};
        box.bounds = {10, result.bounds.y + 2, 480, height - 4};
        box.baseline = box.bounds.y + box.above;
        result.shaped = std::move(box);
    }
    return result;
}

Tooltip::Presentation Tooltip::prefix(const Presentation &full, std::string text) const {
    if (!full.shaped) return {full.bounds, wrapLegacyText(text, 500, _fonts->get(FontRole::Small)), {}};
    auto box = prepareTextBox(_data, std::move(text), _locale, "tooltip", *_fonts,
                              full.shaped->bounds, FontRole::Small, TextAlignment::Start);
    box.baseline = full.shaped->baseline;
    box.lineHeight = full.shaped->lineHeight;
    return {full.bounds, {}, std::move(box)};
}

void Tooltip::request(std::string text, std::uint32_t now) {
    if (!_buttons->contains(_button)) {
        reset();
        _button = _buttons->get("tooltip");
        if (!_button) {
            _button = _buttons->add("tooltip", {0, _height - 15, 500, 15});
            for (auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move}) _button->on(action, {});
            std::rotate(_buttons->_buttons.begin(), std::prev(_buttons->_buttons.end()), _buttons->_buttons.end());
        }
        _caption = CaptionReveal(_data, _button->caption);
        _full = _shown = prepare(_button->caption);
    }
    if (_button->tooltip == text) return;
    const TextBuffer validated(_data, text);
    auto staged = text.empty() ? std::optional<Presentation>{} : prepare(text);
    if (text == " ") {
        _caption = CaptionReveal(_data, " ");
        _full = _shown = std::move(*staged);
        _button->caption = " ";
        _button->bounds = _shown.bounds;
        _newTarget = false;
    } else {
        _caption.start(text, now, static_cast<std::uint32_t>(validated.graphemes() * 50));
        _start = now;
        _newTarget = !text.empty();
        if (staged) _full = std::move(*staged);
    }
    _button->tooltip = std::move(text);
}

void Tooltip::update(std::uint32_t now, bool enabled) {
    if (!_buttons->contains(_button)) { reset(); return; }
    if (!active() || (enabled && static_cast<std::int32_t>(now - _start) < 0)) return;
    _caption.update(now, enabled);
    // Native empty requests have zero rate and leave the visible caption alone.
    if (_button->tooltip.empty() || (!_newTarget && _caption.text() == _button->caption)) return;
    auto shown = prefix(_full, _caption.text());
    auto caption = _caption.text();
    _shown = std::move(shown);
    _button->caption.swap(caption);
    _button->bounds = _shown.bounds;
    _newTarget = false;
}

void Tooltip::reset() {
    _caption = CaptionReveal(_data);
    _button.reset();
    _full = _shown = prepare("");
    _newTarget = false;
}
bool Tooltip::active() const { return _buttons->contains(_button) && _caption.active(); }

TooltipView::TooltipView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _background(theme.color("Background").rgb()),
      _foreground(theme.color("DefaultText").rgb()), _text(renderer, fonts.cascade(FontRole::Small)) {}

void TooltipView::draw(const ButtonManager &buttons) {
    const auto *bar = buttons._tooltipBar.get();
    if (!bar || !buttons.contains(bar->_button)) return;
    const bool enabled = SDL_RenderClipEnabled(_renderer); SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer; SDL_Rect previous; bool enabled;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &previous : nullptr); }
    } restore{_renderer, previous, enabled};
    const auto &b = bar->_shown.bounds;
    auto clip = b;
    if (enabled && !SDL_GetRectIntersection(&clip, &previous, &clip)) clip = {0, 0, 0, 0};
    check(SDL_SetRenderClipRect(_renderer, &clip));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
    const SDL_FRect fill{static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w), static_cast<float>(b.h)};
    check(SDL_RenderFillRect(_renderer, &fill));
    if (bar->_shown.shaped) {
        const auto &box = *bar->_shown.shaped;
        int baseline = *box.baseline;
        for (const auto &line : box.lines) {
            const int x = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
            _text.drawShaped(line.shaped.runs, x, baseline, _foreground);
            baseline += box.lineHeight;
        }
    } else {
        int baseline = b.y + 10;
        for (const auto &line : bar->_shown.legacy) {
            _text.drawLegacy(line, b.x + 10, baseline, _foreground);
            baseline += 15;
        }
    }
}

} // namespace HackerElite
