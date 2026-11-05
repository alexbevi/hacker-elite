// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/public_server_controls.h"

#include "content/content_set.h"
#include "ui/message_box.h"
#include "ui/tooltip.h"
#include "ui/remote_text.h"

namespace HackerElite {

class PublicServerAbout {
private:
    friend class Desktop;
    std::unique_ptr<PublicServerControls> _controls;
public:
    // Owner thread. Shared content/fonts outlive this page and its scoped VM.
    PublicServerAbout(const IcuData &data, const ContentSet &content, std::string locale,
                      const FontSet &fonts, bool forceLocalized, std::uint32_t now, ScriptCancellation cancellation = {});
    PublicServerAbout(const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, ButtonManager &buttons,
        MessageBox &messages, ScriptCancellation cancellation = {});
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
    void setEventTime(std::uint32_t now) noexcept;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    ButtonManager &buttons;
    MessageBox &messages;
private:
    PublicServerAbout(const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, ScriptCancellation cancellation, PublicServerPageHost host);
    friend class PublicServerAboutView;
    struct State;
    std::shared_ptr<State> _state;
};

class PublicServerAboutView {
public:
    // Renderer/fonts outlive the view. Standalone views clear the canvas; embedded views preserve the Desktop.
    PublicServerAboutView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const PublicServerAbout &page);
private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background;
    RemoteTextPainter _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
};
} // namespace HackerElite
