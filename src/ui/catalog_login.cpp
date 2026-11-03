// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/catalog_login.h"
#include "i18n/text_buffer.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {

void check(bool result) {
    if (!result) throw std::runtime_error(std::string("Catalog login: ") + SDL_GetError());
}

std::int64_t floorPixel(std::int64_t value) { return value / 64 - (value % 64 < 0); }
int pixel(std::int64_t value) {
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw std::runtime_error("Text ink exceeds the coordinate limit");
    return static_cast<int>(value);
}

struct Part { std::size_t first, last, end; };

std::vector<Part> hardLines(std::string_view text) {
    std::vector<Part> result;
    std::size_t first = 0;
    for (std::size_t i = 0; i < text.size();) {
        std::size_t length = 0;
        if (text[i] == '\r') length = text.substr(i, 2) == "\r\n" ? 2 : 1;
        else if (text[i] == '\n' || text[i] == '\v' || text[i] == '\f') length = 1;
        else if (text.substr(i, 2) == "\xc2\x85") length = 2;
        else if (text.substr(i, 3) == "\xe2\x80\xa8" || text.substr(i, 3) == "\xe2\x80\xa9") length = 3;
        if (!length) { ++i; continue; }
        if (result.size() == 127) throw std::runtime_error("Login caption exceeds 128 hard lines");
        result.push_back({first, i, i + length});
        i += length;
        first = i;
    }
    result.push_back({first, text.size(), text.size()});
    return result;
}

LoginTextBox prepare(const IcuData &data, const CatalogSelection &selected, std::string id,
                     const FontSet &fonts, SDL_Rect bounds, FontRole role, TextAlignment alignment) {
    const auto &value = selected.message;
    const TextBuffer validated(data, value.text);
    const auto parts = hardLines(value.text);
    LoginTextBox box{std::move(id), value.text, value.locale, bounds, role, alignment, {}, 0, 0, 1, {}};
    const auto &cascade = fonts.cascade(role);
    std::vector<bool> used(cascade.size(), false);
    std::size_t glyphs = 0;
    for (const auto &part : parts) {
        const TextParagraph paragraph(data, value.text.substr(part.first, part.last - part.first), ParagraphDirection::AutoLeftToRight);
        auto lines = paragraph.wrap(cascade, value.locale, (bounds.w - 4) * 64);
        if (lines.size() > 4096 - box.lines.size()) throw std::runtime_error("Login caption exceeds 4096 wrapped lines");
        for (auto &line : lines) {
            std::int64_t x = 0, y = 0, left = 0, right = (line.advanceX + 63) / 64;
            line.first += part.first;
            line.last += part.first;
            line.contentLast += part.first;
            for (auto &run : line.runs) {
                run.source.first += part.first;
                run.source.last += part.first;
                for (auto &position : run.shaped.glyphs) {
                    if (++glyphs > 262144) throw std::runtime_error("Login caption exceeds 262144 glyphs");
                    position.cluster += static_cast<std::uint32_t>(part.first);
                    used[run.font] = true;
                    const auto &glyph = cascade.get(run.font).glyphByIndex(position.index);
                    if (glyph.width && glyph.height) {
                        const auto l = floorPixel(x + position.xOffset) + glyph.left;
                        const auto t = floorPixel(-y - position.yOffset) - glyph.top;
                        left = std::min(left, l);
                        right = std::max(right, l + glyph.width);
                        box.above = std::max(box.above, pixel(-t));
                        box.below = std::max(box.below, pixel(t + glyph.height));
                    }
                    x += position.xAdvance;
                    y += position.yAdvance;
                }
            }
            box.lines.push_back({std::move(line), pixel(left), pixel(right), (paragraph.baseLevel() & 1) != 0});
        }
        box.lines.back().shaped.last = part.end;
    }
    used[0] = true; // Empty lines retain the primary face's baseline/line metrics.
    for (std::size_t i = 0; i < used.size(); ++i) {
        if (!used[i]) continue;
        const auto &metrics = cascade.get(i).metrics();
        box.above = std::max(box.above, pixel(static_cast<std::int64_t>(std::ceil(metrics.ascent))));
        box.below = std::max(box.below, pixel(static_cast<std::int64_t>(std::ceil(-metrics.descent))));
        box.lineHeight = std::max(box.lineHeight, pixel(static_cast<std::int64_t>(std::ceil(metrics.height))));
    }
    box.lineHeight = std::max(box.lineHeight, pixel(std::int64_t{box.above} + box.below));
    return box;
}

bool fits(const LoginTextBox &box) {
    if (std::int64_t{box.lineHeight} * static_cast<std::int64_t>(box.lines.size() - 1) + box.above + box.below > box.bounds.h) return false;
    return std::all_of(box.lines.begin(), box.lines.end(), [&](const auto &line) {
        return !line.shaped.overflow && std::int64_t{line.right} - line.left <= box.bounds.w;
    });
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
        const auto parts = hardLines(messages[5].message.text);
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
                auto box = prepare(data, messages[message], std::string(keys[message]), fonts, bounds, static_cast<FontRole>(role), alignment);
                if (fits(box)) { _boxes.push_back(std::move(box)); return; }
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
    auto footer = prepare(data, version, "reference.version", fonts, {984, 753, 40, 15}, FontRole::Small, TextAlignment::Start);
    if (!fits(footer)) throw std::runtime_error("Reference version does not fit the footer");
    _boxes.push_back(std::move(footer));
}

void CatalogLogin::setHelpPrefix(std::string_view prefix) {
    if (!_help.message.text.starts_with(prefix) || !std::binary_search(_helpOffsets.begin(), _helpOffsets.end(), prefix.size()))
        throw std::invalid_argument("Login help prefix must end at a target grapheme boundary");
    if (prefix == _shownHelp) return;
    std::string shown(prefix); // A caller may borrow the current box/line text.
    if (_referenceEnglish) {
        const auto parts = hardLines(prefix);
        std::array<std::string, 3> lines;
        for (std::size_t i = 0; i < parts.size(); ++i) lines[i] = prefix.substr(parts[i].first, parts[i].last - parts[i].first);
        _reference.help = std::move(lines);
    } else {
        auto selected = _help;
        selected.message.text = prefix;
        const auto &old = _boxes[5];
        auto partial = prepare(_data, selected, old.id, *_fonts, old.bounds, old.role, old.alignment);
        partial.lineHeight = _helpLineHeight;
        partial.baseline = _helpBaseline;
        if (!fits(partial) || partial.above + partial.below > _helpLineHeight || _helpBaseline - partial.above < old.bounds.y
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
    for (std::size_t i = 0; i < _text.size(); ++i)
        _text[i] = std::make_unique<TextRenderer>(renderer, assets.fonts.cascade(static_cast<FontRole>(i)));
}

void CatalogLoginPreview::draw() {
    if (_reference) { _reference->draw(_scene->referenceText()); return; }
    const auto background = _assets->theme.color("Background").rgb();
    const auto foreground = _assets->theme.color("DefaultText").rgb();
    const auto title = _assets->theme.color("TitleText").rgb();
    const auto field = _assets->theme.color("PasswordBoxBackground").rgb();
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer, background.r, background.g, background.b, 255));
    check(SDL_RenderClear(_renderer));
    const SDL_Rect logo{342, 75, 425, 60};
    check(SDL_SetRenderClipRect(_renderer, &logo));
    _images[0]->draw(logo.x, logo.y, ImageDrawMode::Opaque);
    for (std::size_t i = 1; i < _images.size(); ++i) {
        const SDL_Rect clip{960, 432 + static_cast<int>(i - 1) * 40, 32, 32};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        _images[i]->draw(clip.x, clip.y, ImageDrawMode::Opaque);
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
