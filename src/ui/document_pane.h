// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/remote_text.h"
#include "ui/scroll_text.h"
#include <array>
#include <functional>

namespace HackerElite {
class DocumentPane {
public:
    struct Layout {
        std::string_view prefix;
        std::array<std::string_view, 3> headerIds;
        std::string_view bodyId;
        std::array<SDL_Rect, 3> headers;
        SDL_Rect body;
    };
    using HeaderText = RemoteText (*)(const IcuData &, const FontSet &, const CatalogSelection &, SDL_Rect, bool);
    enum class Action { Close, Reply, Delete, Abandon };

    DocumentPane(SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts, const Theme &theme,
                 ButtonManager &buttons, Layout layout, bool reference, HeaderText headerText = nullptr);
    ~DocumentPane();
    DocumentPane(const DocumentPane &) = delete;
    DocumentPane &operator=(const DocumentPane &) = delete;

    RemoteText prepareLabel(unsigned index, const CatalogSelection &text) const;
    void setLabel(unsigned index, const CatalogSelection &text);
    void setTooltip(unsigned index, std::string tooltip);
    void setScrollTooltips(ScrollBarText tips);
    void prepareCaption(unsigned index, CatalogSelection text, std::uint32_t now, std::uint32_t duration);
    void attach(const Resources &resources, const CatalogSelection &body, std::array<Action, 3> actions,
                const std::function<void(Action)> &activate, const char *controlConflict);
    void setLastActionLabel(RemoteText &&text);
    bool registered() const;
    std::vector<std::shared_ptr<Button>> registrations() const;
    void event(const SDL_Event &event);
    void draw();
    void updateCaptions(std::uint32_t now);
    bool animating() const;
    void stop();
    void cancel();

private:
    struct Caption {
        CatalogSelection target;
        std::unique_ptr<CaptionReveal> reveal;
        RemoteText shown;
    };
    RemoteText header(const CatalogSelection &value, SDL_Rect bounds) const;

    SDL_Renderer *_renderer;
    const IcuData *_data;
    const FontSet *_fonts;
    const Theme *_theme;
    ButtonManager *_buttons;
    Layout _layout;
    bool _reference;
    bool _cancelled = false;
    HeaderText _headerText;
    std::vector<std::shared_ptr<Button>> _controls;
    std::array<std::optional<RemoteText>, 4> _labels;
    std::array<std::string, 4> _tips;
    std::array<std::optional<Caption>, 3> _captions;
    ScrollBarText _scrollTips;
    std::unique_ptr<ScrollText> _scroll;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    Rgb _border;
};
} // namespace HackerElite
