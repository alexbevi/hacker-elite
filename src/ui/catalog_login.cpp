// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/catalog_login.h"
#include "ui/tooltip.h"
#include "ui/button_manager.h"
#include "i18n/text_buffer.h"

#include <algorithm>

namespace HackerElite {
namespace {

void check(bool result) {
    if (!result) throw std::runtime_error(std::string("Catalog login: ") + SDL_GetError());
}

} // namespace

CatalogLogin::CatalogLogin(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
                           const FontSet &fonts, bool forceLocalized, std::optional<CatalogSelection> help)
    : _data(data), _fonts(&fonts) {
    constexpr std::string_view keys[] = {"login.new-user.label", "login.retire.label", "login.options.label", "login.exit.label",
        "login.roster.title", "login.help.body", "login.panel.heading", "login.username.label", "login.password.label", "login.proceed.label"};
    std::vector<CatalogSelection> messages;
    _referenceEnglish = !forceLocalized && locale == "en";
    for (const auto key : keys) {
        auto selected = key == std::string_view("login.help.body") && help ? *help
            : catalogs.lookup(locale, std::string("org.hackerelite.base:") + std::string(key));
        _referenceEnglish = _referenceEnglish && selected.provider == "org.hackerelite.base" && selected.message.locale == "en"
            && std::all_of(selected.message.text.begin(), selected.message.text.end(), [](unsigned char c) { return c < 128; });
        messages.push_back(std::move(selected));
    }
    _help = messages[5];
    _shownHelp = _help.message.text;
    _helpOffsets = TextBuffer(data, _shownHelp).byteOffsets();
    // This is the verified Linux reference footer, independent of pack/engine release versions.
    _reference.version = "1.55";
    for (std::size_t i = 0; i < 4; ++i) _reference.sidebar[i] = messages[i].message.text;
    _reference.rosterTitle = messages[4].message.text;
    if (_referenceEnglish) {
        const auto parts = splitTextLines(messages[5].message.text);
        if (parts.size() != 3) _referenceEnglish = false;
        else for (std::size_t i = 0; i < 3; ++i)
            _reference.help[i] = messages[5].message.text.substr(parts[i].first, parts[i].last - parts[i].first);
    }
    if (_referenceEnglish) {
        const auto validate = [&](std::string_view text, FontRole role) {
            fonts.get(role).shapeRun(text, {TextDirection::LeftToRight, "Latn", "en"});
        };
        for (const auto &text : _reference.sidebar) validate(text, FontRole::Large);
        validate(_reference.rosterTitle, FontRole::Large);
        for (const auto &text : _reference.help) validate(text, FontRole::Small);
        validate(_reference.version, FontRole::Small);
        return;
    }
    const auto add = [&](std::size_t message, SDL_Rect bounds, FontRole maximum, TextAlignment alignment) {
        try {
            for (auto role = static_cast<int>(maximum); role >= 0; --role) {
                auto box = prepareTextBox(data, messages[message].message.text, messages[message].message.locale, std::string(keys[message]), fonts, bounds, static_cast<FontRole>(role), alignment);
                if (textFits(box)) { _boxes.push_back(std::move(box)); return; }
            }
        } catch (const std::exception &error) {
            throw std::runtime_error(std::string(keys[message]) + ": " + error.what());
        }
        throw std::runtime_error(std::string(keys[message]) + ": text/ink does not fit the login region at 7..12pt");
    };
    for (std::size_t i = 0; i < 4; ++i) add(i, {700, 432 + static_cast<int>(i) * 40, 248, 32}, FontRole::Large, TextAlignment::Right);
    add(4, {56, 424, 280, 40}, FontRole::Large, TextAlignment::Start);
    add(5, {300, 220, 424, 180}, FontRole::Small, TextAlignment::Start);
    const auto &helpBox = _boxes[5];
    _helpLineHeight = helpBox.lineHeight;
    const auto height = static_cast<int>((helpBox.lines.size() - 1) * helpBox.lineHeight) + helpBox.above + helpBox.below;
    _helpBaseline = helpBox.bounds.y + (helpBox.bounds.h - height) / 2 + helpBox.above;
    add(6, {374, 434, 276, 28}, FontRole::Medium, TextAlignment::Center);
    add(7, {374, 470, 276, 14}, FontRole::Small, TextAlignment::Start);
    add(8, {374, 514, 276, 14}, FontRole::Small, TextAlignment::Start);
    add(9, {518, 568, 126, 16}, FontRole::Medium, TextAlignment::Center);
    const CatalogSelection version{{_reference.version, "Reference build datum", "en", false}, {}, {}};
    auto footer = prepareTextBox(data, version.message.text, version.message.locale, "reference.version", fonts, {984, 753, 40, 15}, FontRole::Small, TextAlignment::Start);
    if (!textFits(footer)) throw std::runtime_error("Reference version does not fit the footer");
    _boxes.push_back(std::move(footer));
}

void CatalogLogin::setHelpPrefix(std::string_view prefix) {
    if (!_help.message.text.starts_with(prefix) || !std::binary_search(_helpOffsets.begin(), _helpOffsets.end(), prefix.size()))
        throw std::invalid_argument("Login help prefix must end at a target grapheme boundary");
    if (prefix == _shownHelp) return;
    std::string shown(prefix); // A caller may borrow the current box/line text.
    if (_referenceEnglish) {
        const auto parts = splitTextLines(prefix);
        std::array<std::string, 3> lines;
        for (std::size_t i = 0; i < parts.size(); ++i) lines[i] = prefix.substr(parts[i].first, parts[i].last - parts[i].first);
        _reference.help = std::move(lines);
    } else {
        auto selected = _help;
        selected.message.text = prefix;
        const auto &old = _boxes[5];
        auto partial = prepareTextBox(_data, selected.message.text, selected.message.locale, old.id, *_fonts, old.bounds, old.role, old.alignment);
        partial.lineHeight = _helpLineHeight;
        partial.baseline = _helpBaseline;
        if (!textFits(partial) || partial.above + partial.below > _helpLineHeight || _helpBaseline - partial.above < old.bounds.y
            || _helpBaseline + (partial.lines.size() - 1) * _helpLineHeight + partial.below > static_cast<unsigned>(old.bounds.y + old.bounds.h))
            throw std::runtime_error("login.help.body: revealed text/ink does not fit the login region");
        _boxes[5] = std::move(partial);
    }
    _shownHelp = std::move(shown);
}

CatalogLoginPreview::CatalogLoginPreview(SDL_Renderer &renderer, const LoginAssets &assets, const CatalogLogin &scene)
    : _renderer(&renderer), _assets(&assets), _scene(&scene) {
    if (scene.referenceEnglish()) { _reference = std::make_unique<LoginPreview>(renderer, assets); return; }
    for (std::size_t i = 0; i < _images.size(); ++i) _images[i] = std::make_unique<ImageTexture>(renderer, assets.images[i]);
    if (assets.pointerImages) for (std::size_t i = 0; i < 4; ++i) for (std::size_t j = 0; j < 2; ++j)
        _pointerImages[i][j] = std::make_unique<ImageTexture>(renderer, (*assets.pointerImages)[i][j]);
    for (std::size_t i = 0; i < _text.size(); ++i)
        _text[i] = std::make_unique<TextRenderer>(renderer, assets.fonts.cascade(static_cast<FontRole>(i)));
}

void CatalogLoginPreview::draw(const ButtonManager *buttons, TooltipView *tooltips) {
    if (_reference) { _reference->draw(_scene->referenceText(), buttons, tooltips); return; }
    const auto background = _assets->theme.color("Background").rgb();
    const auto foreground = _assets->theme.color("DefaultText").rgb();
    const auto title = _assets->theme.color("TitleText").rgb();
    const auto field = _assets->theme.color("PasswordBoxBackground").rgb();
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(_renderer));
    if (buttons && tooltips) tooltips->draw(*buttons);
    const SDL_Rect logo{342, 75, 425, 60};
    check(SDL_SetRenderClipRect(_renderer, &logo));
    _images[0]->draw(logo.x, logo.y, ImageDrawMode::Opaque);
    for (std::size_t i = 1; i < _images.size(); ++i) {
        const SDL_Rect clip{960, 432 + static_cast<int>(i - 1) * 40, 32, 32};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        const ImageTexture *texture = _images[i].get();
        if (buttons) {
            const auto state = buttons->state(buttons->get(loginImageControls[i - 1]));
            if (state != ButtonState::Normal && _pointerImages[i - 1][state == ButtonState::Pressed ? 1 : 0])
                texture = _pointerImages[i - 1][state == ButtonState::Pressed ? 1 : 0].get();
        }
        texture->draw(clip.x, clip.y, ImageDrawMode::Opaque);
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    const auto rectangle = [&](SDL_FRect box, Rgb fill, Rgb border) {
        check(SDL_SetRenderDrawColor(_renderer, fill.r, fill.g, fill.b, 255));
        check(SDL_RenderFillRect(_renderer, &box));
        check(SDL_SetRenderDrawColor(_renderer, border.r, border.g, border.b, 255));
        check(SDL_RenderRect(_renderer, &box));
    };
    rectangle({362, 424, 300, 180}, background, title);
    rectangle({374, 486, 276, 18}, field, foreground);
    rectangle({374, 530, 276, 18}, field, foreground);
    rectangle({512, 562, 138, 28}, field, foreground);
    for (const auto &box : _scene->boxes()) {
        check(SDL_SetRenderClipRect(_renderer, &box.bounds));
        const auto height = static_cast<int>((box.lines.size() - 1) * box.lineHeight) + box.above + box.below;
        int baseline = box.baseline.value_or(box.bounds.y + (box.bounds.h - height) / 2 + box.above);
        for (const auto &line : box.lines) {
            int x = box.bounds.x - line.left;
            if (box.alignment == TextAlignment::Center) x += (box.bounds.w - (line.right - line.left)) / 2;
            else if (box.alignment == TextAlignment::Right || line.rightToLeft) x = box.bounds.x + box.bounds.w - line.right;
            _text[static_cast<std::size_t>(box.role)]->drawShaped(line.shaped.runs, x, baseline,
                box.id == "login.help.body" || box.id == "reference.version" ? foreground : title);
            baseline += box.lineHeight;
        }
    }
    check(SDL_SetRenderClipRect(_renderer, nullptr));
}

} // namespace HackerElite
