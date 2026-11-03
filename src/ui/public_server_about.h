// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/message_box.h"
#include "ui/tooltip.h"

namespace HackerElite {

class PublicServerAbout {
public:
    // Owner thread. Shared content/fonts outlive this page and its scoped VM.
    PublicServerAbout(const IcuData &data, const ContentSet &content, std::string locale,
                      const FontSet &fonts, bool forceLocalized, std::uint32_t now, ScriptCancellation cancellation = {});
    ~PublicServerAbout();
    PublicServerAbout(const PublicServerAbout &) = delete;
    PublicServerAbout &operator=(const PublicServerAbout &) = delete;
    void event(SDL_Renderer &renderer, SDL_Event event, std::uint32_t now);
    void update(std::uint32_t now);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    const std::string &text() const;
    // Temporary destination feedback until the public-server menu lands.
    void reportMenuUnavailable(std::uint32_t now);
    ButtonManager buttons;
    MessageBox messages;
private:
    friend class PublicServerAboutView;
    struct State;
    std::shared_ptr<State> _state;
};

class PublicServerAboutView {
public:
    // Renderer/fonts outlive the view. Owns canvas clear/clip state, not presentation.
    PublicServerAboutView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const PublicServerAbout &page);
private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background, _foreground, _menuText;
    TextRenderer _small, _medium, _large;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
};
} // namespace HackerElite
