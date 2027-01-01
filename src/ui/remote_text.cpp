// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/remote_text.h"
#include "ui/legacy_text.h"
#include "debug/log.h"
#include <algorithm>

namespace HackerElite {
namespace {
using Style = RemoteTextStyle;
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
bool referenceText(const CatalogSelection &message) {
    return message.provider == "hacker-elite" && message.message.locale == "en" &&
           std::ranges::all_of(message.message.text, [](unsigned char c) { return c < 128; });
}

RemoteText prepareRemoteText(const IcuData &data, const FontSet &fonts, const CatalogSelection &selected, Style style,
                             SDL_Rect bounds, bool reference) {
    if (selected.message.text.size() > 65536)
        throw std::runtime_error("Public-server text exceeds 65536 bytes");
    const bool insetCaption = style == Style::InsetLarge || style == Style::InsetMedium;
    const bool large = style == Style::InsetLarge || style == Style::Title || style == Style::ClippedTitle ||
                       style == Style::MenuOption || style == Style::DimmedMenuOption || style == Style::MiniTitle ||
                       style == Style::OverlayTitle;
    const bool medium = style == Style::Subtitle || style == Style::InsetMedium;
    const auto role = large ? FontRole::Large : medium ? FontRole::Medium : FontRole::Small;
    const bool legacy = (reference || style == Style::InsetWrapped) && referenceText(selected);
    const bool local = insetCaption || style == Style::InsetWrapped || style == Style::LocalText ||
                       style == Style::MiniTitle || style == Style::ClippedText || style == Style::ClippedBody;
    const bool column = style == Style::Column || style == Style::DimmedColumn;
    const bool centered = style == Style::CenteredCaption;
    const bool centeredButton = style == Style::CenteredClippedButton;
    const bool status = style == Style::ClippedStatus;
    const bool label = column || style == Style::ClippedButton || centered || centeredButton;
    const bool panel = style == Style::PanelText;
    RemoteText value{selected.message.text, style, role, bounds, legacy, {}, {}};
    if ((centered || (legacy && label)) && value.text.find_first_of("\r\n\v\f") != std::string::npos)
        throw std::runtime_error("Expected a single line");
    if (status && splitTextLines(value.text).size() != 1)
        throw std::runtime_error("Status text requires a single line");
    if (legacy) {
        value.lines = status || panel || style == Style::GridCell || style == Style::InsetWrapped || style == Style::Body || style == Style::LocalText || style == Style::ClippedBody
                          ? wrapLegacyText(value.text, bounds.w, fonts.get(role))
                          : std::vector<std::string>{value.text};
        for (const auto &line : value.lines) {
            if (status || style == Style::InsetWrapped || label || panel) fonts.get(role).layoutLegacy(line);
            else fonts.get(role).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
        }
    } else {
        const auto region = style == Style::Body || status ? SDL_Rect{bounds.x + 10, bounds.y + 2, bounds.w - 20, bounds.h - 4}
                            : panel              ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 20, bounds.h}
                            : local              ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 10, bounds.h}
                                                 : bounds;
        value.shaped = insetCaption || label || style == Style::ClippedText || style == Style::ClippedTitle
            ? prepareTextLine(data,value.text,selected.message.locale,"remote.text",fonts,region,role)
            : prepareTextBox(data, value.text, selected.message.locale, "publicserver.text", fonts, region,
                                      role, style == Style::Button || style == Style::CenteredButton
                                          ? TextAlignment::Center : TextAlignment::Start);
        if (style == Style::ClippedButton || centered || centeredButton) value.shaped->alignment = TextAlignment::Center;
        const bool clipped = label || panel || style == Style::InsetWrapped || style == Style::ClippedText ||
                             style == Style::ClippedTitle || style == Style::ClippedBody;
        const bool tooTall = value.shaped->above + value.shaped->below > region.h;
        if (!insetCaption && !centered && !centeredButton && !status && (clipped ? tooTall : !textFits(*value.shaped))) {
            HE_DEBUG(1, Debug::Component::Graphics, "Remote text exceeds region style=%u locale=%s bounds=%d,%d,%d,%d lines=%zu",
                     static_cast<unsigned>(style), selected.message.locale.c_str(), region.x, region.y, region.w, region.h,
                     value.shaped->lines.size());
            throw std::runtime_error("Public-server text does not fit its region");
        }
        if (style == Style::Body || status)
            value.shaped->baseline = region.y + value.shaped->above;
        if (local || label || panel || style == Style::GridCell)
            value.shaped->baseline = bounds.y + std::max(10, value.shaped->above);
        if (centeredButton) {
            const int height = std::max(13, value.shaped->above + value.shaped->below);
            value.shaped->baseline = bounds.y + (bounds.h - height) / 2 +
                                     (height - value.shaped->above - value.shaped->below) / 2 + value.shaped->above;
        }
        if (centered)
            value.shaped->baseline = bounds.y + 2 + bounds.h / 2;
        if (insetCaption)
            value.shaped->baseline = bounds.y + 3 + bounds.h / 2;
        if (style == Style::ClippedTitle)
            value.shaped->baseline = bounds.y + 5 + bounds.h / 2;
    }
    if (value.shaped && style == Style::MenuLabel) {
        if (value.shaped->lines.size() != 1)
            throw std::runtime_error("Menu labels require a single line");
        // Fallback-font descenders must remain inside the fixed row.
        value.shaped->baseline =
            bounds.y + std::clamp(3 + bounds.h / 2, value.shaped->above, bounds.h - value.shaped->below);
    }
    return value;
}
void positionMeasuredLine(RemoteText &line, SDL_Rect bounds, int baseline, Rgb ink) {
    line.bounds = bounds;
    line.baseline = baseline;
    line.ink = ink;
    if (line.shaped) {
        line.shaped->bounds = bounds;
        line.shaped->baseline = baseline;
    }
}

RemoteText prepareMeasuredLine(const IcuData &data, const FontSet &fonts, const CatalogSelection &selected,
                               FontRole role, int minimumHeight, int legacyBaseline, bool referenceEnglish) {
    return prepareMeasuredLine(data, fonts, selected.message.text, selected.message.locale, role,
                               minimumHeight, legacyBaseline, referenceEnglish && referenceText(selected));
}

RemoteText prepareMeasuredLine(const IcuData &data, const FontSet &fonts, const std::string &text,
                               const std::string &locale, FontRole role, int minimumHeight, int legacyBaseline,
                               bool legacy) {
    if (text.size() > 65536)
        throw std::runtime_error("Measured text exceeds 65536 bytes");
    RemoteText line{text, RemoteTextStyle::Text, role, {0, 0, 0, minimumHeight}, legacy, {}, {}};
    int baseline = legacyBaseline;
    if (legacy) {
        if (splitTextLines(text).size() != 1)
            throw std::runtime_error("Measured text requires one line");
        const auto &font = fonts.get(role);
        font.shapeRun(text, {TextDirection::LeftToRight, "Latn", "en"});
        line.bounds.w = font.layoutLegacy(text).width;
        if (!text.empty())
            line.lines.push_back(text);
    } else {
        line.shaped = prepareTextLine(data, text, locale, "measured.line", fonts, line.bounds, role);
        const auto &measured = line.shaped->lines.front();
        line.bounds.w = measured.right - measured.left;
        const int inkHeight = line.shaped->above + line.shaped->below;
        line.bounds.h = std::max(minimumHeight, inkHeight);
        baseline = (line.bounds.h - inkHeight) / 2 + line.shaped->above;
    }
    positionMeasuredLine(line, line.bounds, baseline, {255, 255, 255});
    return line;
}

RemoteTextPainter::RemoteTextPainter(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _foreground(theme.color("DefaultText").rgb()),
      _menuText(theme.color("MenuText").rgb()), _titleText(theme.color("TitleText").rgb()), _dimmedText(theme.color("DimmedText").rgb()),
      _small(renderer, fonts.cascade(FontRole::Small)), _medium(renderer, fonts.cascade(FontRole::Medium)),
      _large(renderer, fonts.cascade(FontRole::Large)) {}
void RemoteTextPainter::draw(const RemoteText &part, std::uint8_t opacity, const SDL_Rect *viewport,
                             SDL_Point origin) {
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    if (clipped)
        check(SDL_GetRenderClipRect(_renderer, &previous));
    struct RestoreClip {
        SDL_Renderer *renderer;
        const SDL_Rect *previous;
        ~RestoreClip() { SDL_SetRenderClipRect(renderer, previous); }
    } restore{_renderer, clipped ? &previous : nullptr};

    const auto applyClip = [&](const SDL_Rect *bounds) {
        SDL_Rect shifted{};
        if (bounds) {
            shifted = {bounds->x + origin.x, bounds->y + origin.y, bounds->w, bounds->h};
            bounds = &shifted;
        }
        SDL_Rect intersection{};
        if (viewport && bounds) {
            if (!SDL_GetRectIntersection(viewport, bounds, &intersection)) return false;
            bounds = &intersection;
        } else if (viewport) {
            bounds = viewport;
        }
        check(SDL_SetRenderClipRect(_renderer, bounds));
        return true;
    };
    auto &text = part.role == FontRole::Large ? _large : part.role == FontRole::Medium ? _medium : _small;
    const bool dimmed = part.style == Style::DimmedMenuOption || part.style == Style::DimmedColumn;
    const auto color = part.ink ? *part.ink : dimmed ? _dimmedText : part.style == Style::MiniTitle ? _titleText
                       : (part.style == Style::Location || part.style == Style::OverlayTitle ||
                          part.style == Style::MenuLabel)
                           ? Rgb{255, 255, 255}
                       : part.style == Style::Title || part.style == Style::ClippedTitle || part.style == Style::MenuOption ? _menuText
                                                                                       : _foreground;
    if (const auto &placement = part.linePlacement) {
        if (!applyClip(placement->clip ? &*placement->clip : nullptr)) return;
        const int x = origin.x + placement->origin.x;
        const int y = origin.y + placement->origin.y;
        if (part.legacy) text.drawLegacy(part.text, x, y, color, opacity);
        else if (part.shaped) {
            const auto &line = part.shaped->lines.front();
            const auto pen = part.shaped->alignment == TextAlignment::PenOrigin ? x : x - line.left;
            text.drawShaped(line.shaped.runs, pen, y, color, opacity);
        }
        return;
    }

    const bool centered = part.style == Style::CenteredCaption;
    const bool clippedButton = part.style == Style::ClippedButton || part.style == Style::CenteredClippedButton;
    const bool centeredButton = part.style == Style::CenteredButton;
    const bool button = part.style == Style::Button || centeredButton || clippedButton || centered;
    const bool column = part.style == Style::Column || part.style == Style::DimmedColumn;
    const bool insetCaption = part.style == Style::InsetLarge || part.style == Style::InsetMedium;
    const bool inset = insetCaption || part.style == Style::ClippedStatus || part.style == Style::PanelText || part.style == Style::InsetWrapped || part.style == Style::Body ||
                       part.style == Style::LocalText || part.style == Style::ClippedText || part.style == Style::ClippedBody ||
                       part.style == Style::MiniTitle;
    if (part.legacy) {
        const bool unclipped = part.legacyOverflow || part.style == Style::MenuOption || part.style == Style::DimmedMenuOption ||
                               part.style == Style::MiniTitle || part.style == Style::OverlayTitle ||
                               part.style == Style::MenuLabel;
        if (!applyClip(unclipped ? nullptr : &part.bounds)) return;
        int baseline = part.baseline ? *part.baseline
                       : insetCaption || part.style == Style::MenuLabel ? part.bounds.y + 3 + part.bounds.h / 2
                       : part.style == Style::Location    ? part.bounds.y + 12
                       : inset || column || part.style == Style::GridCell ? part.bounds.y + 10
                       : button                            ? part.bounds.y + part.bounds.h / 2 + 2
                       : part.style == Style::MenuOption || part.style == Style::DimmedMenuOption ? part.bounds.y + 20
                                                          : part.bounds.y + 5 + part.bounds.h / 2;
        for (const auto &line : part.lines) {
            int x = part.bounds.x + (inset ? 10 : 0);
            if (button) {
                const int width = _fonts->get(part.role).layoutLegacy(line).width;
                x += clippedButton || centered || centeredButton ? part.bounds.w / 2 - width / 2
                                                                : (part.bounds.w - width) / 2;
            }
            text.drawLegacy(line, x + origin.x, baseline + origin.y, color, opacity);
            baseline += 15;
        }
    } else if (part.shaped) {
        const auto &box = *part.shaped;
        int baseline = box.baseline.value_or(
            box.bounds.y +
            (box.bounds.h - box.above - box.below - static_cast<int>(box.lines.size() - 1) * box.lineHeight) / 2 +
            box.above);
        if (!applyClip(part.style == Style::ClippedStatus ? &part.bounds : &box.bounds)) return;
        for (const auto &line : box.lines) {
            int x = box.bounds.x - line.left;
            if (box.alignment == TextAlignment::PenOrigin)
                x = box.bounds.x;
            else if (centered)
                x += box.bounds.w / 2 - (line.right - line.left) / 2;
            else if (box.alignment == TextAlignment::Center)
                x += (box.bounds.w - (line.right - line.left)) / 2;
            else if (box.alignment == TextAlignment::Right || line.rightToLeft)
                x = box.bounds.x + box.bounds.w - line.right;
            text.drawShaped(line.shaped.runs, x + origin.x, baseline + origin.y, color, opacity);
            baseline += box.lineHeight;
        }
    }
}
} // namespace HackerElite
