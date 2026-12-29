// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/catalog_login.h"
#include "app/view_tooltip.h"
#include "ui/tooltip.h"
#include "ui/button_manager.h"
#include "ui/view_image.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool result) {
    if (!result) throw std::runtime_error(std::string("Catalog login: ") + SDL_GetError());
}

std::vector<std::string> lines(std::string_view text) {
    std::vector<std::string> result;
    for (const auto &part : splitTextLines(text))
        result.emplace_back(text.substr(part.first, part.last - part.first));
    return result;
}
} // namespace

void CatalogLogin::addText(Caption caption, const CatalogSelection &message, std::string key, TextAlignment alignment) {
    if (_referenceEnglish) {
        caption.lines = lines(message.message.text);
        for (const auto &line : caption.lines)
            _fonts->get(caption.role).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
    } else {
        try {
            for (auto role = static_cast<int>(caption.role); role >= 0; --role) {
                auto box = prepareTextBox(_data, message.message.text, message.message.locale, key, *_fonts,
                                          caption.bounds, static_cast<FontRole>(role), alignment);
                if (textFits(box)) {
                    _boxes.push_back(std::move(box));
                    break;
                }
            }
        } catch (const std::exception &error) {
            throw std::runtime_error(key + ": " + error.what());
        }
        if (_boxes.size() == _captions.size())
            throw std::runtime_error(key + ": text/ink does not fit the login region at 7..12pt");
    }
    _captions.push_back(std::move(caption));
}

void CatalogLogin::setHelpPrefix(std::string_view prefix) {
    if (!_help.message.text.starts_with(prefix) || !std::binary_search(_helpOffsets.begin(), _helpOffsets.end(), prefix.size()))
        throw std::invalid_argument("Login help prefix must end at a target grapheme boundary");
    if (prefix == _shownHelp) return;
    std::string shown(prefix);
    if (_referenceEnglish) {
        _captions[*_helpIndex].lines = lines(prefix);
    } else {
        auto &old = _boxes[*_helpIndex];
        auto partial = prepareTextBox(_data, shown, _help.message.locale, old.id, *_fonts, old.bounds, old.role, old.alignment);
        partial.lineHeight = old.lineHeight;
        partial.baseline = _helpBaseline;
        if (!textFits(partial) || partial.above + partial.below > old.lineHeight || _helpBaseline - partial.above < old.bounds.y
            || _helpBaseline + (partial.lines.size() - 1) * old.lineHeight + partial.below > static_cast<unsigned>(old.bounds.y + old.bounds.h))
            throw std::runtime_error(old.id + ": revealed text/ink does not fit the login region");
        old = std::move(partial);
    }
    _shownHelp = std::move(shown);
}

TooltipLayout CatalogLogin::tooltipLayout() const {
    return selectTooltipLayout(_content, "login", 1024, 768);
}

CatalogLoginPreview::CatalogLoginPreview(SDL_Renderer &renderer, const LoginAssets &assets, const CatalogLogin &scene)
    : _renderer(&renderer), _theme(&assets.theme), _scene(&scene) {
    std::size_t bytes = 0;
    for (const auto &item : scene.areas()) {
        for (const auto &name : item.images) {
            if (name.empty() || _images.contains(name)) continue;
            auto image = loadViewImage(assets.graphics, name, 85, _images.size(), bytes, 24);
            _images.emplace(name, std::make_unique<ImageTexture>(renderer, image));
        }
    }
    for (std::size_t i = 0; i < _text.size(); ++i)
        _text[i] = std::make_unique<TextRenderer>(renderer, assets.fonts.cascade(static_cast<FontRole>(i)));
}

void CatalogLoginPreview::draw(const ButtonManager *buttons, TooltipView *tooltips) {
    const auto color = [&](std::string_view key) {
        const auto ink = _theme->color(key).rgb();
        check(SDL_SetRenderDrawColor(_renderer, ink.r, ink.g, ink.b, 255));
    };
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    color("Background");
    check(SDL_RenderClear(_renderer));
    if (buttons && tooltips) tooltips->draw(*buttons);
    for (const auto &item : _scene->areas()) {
        const auto &b = item.bounds;
        auto state = ButtonState::Normal;
        if (buttons && item.mode == CatalogLogin::Area::Mode::Button)
            state = buttons->state(buttons->get(item.id));
        if (!item.images[0].empty()) {
            check(SDL_SetRenderClipRect(_renderer, &b));
            const auto &name = item.images[static_cast<std::size_t>(state)];
            _images.at(name.empty() ? item.images[0] : name)->draw(b.x, b.y, ImageDrawMode::Opaque);
            check(SDL_SetRenderClipRect(_renderer, nullptr));
        } else if (item.fill) {
            const auto &fill = *item.fill;
            SDL_FRect box{float(b.x), float(b.y), float(b.w - fill.trim), float(b.h)};
            color(fill.color);
            check(SDL_RenderFillRect(_renderer, &box));
            if (!fill.hover || state != ButtonState::Normal) {
                box.w = float(b.w);
                color(fill.border);
                check(SDL_RenderRect(_renderer, &box));
            }
        }
    }
    for (std::size_t i = 0; i < _scene->_captions.size(); ++i) {
        const auto &caption = _scene->_captions[i];
        const auto ink = _theme->color(caption.ink).rgb();
        if (_scene->referenceEnglish()) {
            check(SDL_SetRenderClipRect(_renderer, caption.spacing ? &caption.bounds : nullptr));
            auto baseline = caption.bounds.y + caption.baseline;
            for (const auto &line : caption.lines) {
                _text[static_cast<std::size_t>(caption.role)]->drawLegacy(line, caption.bounds.x + caption.inset, baseline, ink);
                baseline += caption.spacing;
            }
            continue;
        }
        const auto &box = _scene->boxes()[i];
        check(SDL_SetRenderClipRect(_renderer, &box.bounds));
        const auto height = static_cast<int>(box.lines.size() - 1) * box.lineHeight + box.above + box.below;
        int baseline = box.baseline.value_or(box.bounds.y + (box.bounds.h - height) / 2 + box.above);
        for (const auto &line : box.lines) {
            int x = box.bounds.x - line.left;
            if (box.alignment == TextAlignment::Center) x += (box.bounds.w - (line.right - line.left)) / 2;
            else if (box.alignment == TextAlignment::Right || line.rightToLeft) x = box.bounds.x + box.bounds.w - line.right;
            _text[static_cast<std::size_t>(box.role)]->drawShaped(line.shaped.runs, x, baseline, ink);
            baseline += box.lineHeight;
        }
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
}
} // namespace HackerElite
