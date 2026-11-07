// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/public_server_controls.h"
#include "content/catalog_set.h"

#include "ui/message_box.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"

namespace HackerElite {
enum class MembershipDestination { Menu, Registration };

class PublicServerMembership {
private:
    friend class Desktop;
    std::unique_ptr<PublicServerControls> _controls;
public:
    // Catalogs/fonts outlive the page. Use on the owner thread.
    PublicServerMembership(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now);
    PublicServerMembership(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, ButtonManager &buttons,
        MessageBox &messages);
    ~PublicServerMembership();
    PublicServerMembership(const PublicServerMembership &) = delete;
    PublicServerMembership &operator=(const PublicServerMembership &) = delete;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    std::optional<MembershipDestination> takeRequest();
    std::optional<std::string> takeError();
    const std::string &text() const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    ButtonManager &buttons;
    MessageBox &messages;
private:
    PublicServerMembership(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, PublicServerPageHost host);
    friend class PublicServerMembershipView;
    struct State;
    std::shared_ptr<State> _state;
};

class PublicServerMembershipView {
public:
    // Renderer/fonts outlive the view. The caller presents the completed frame.
    PublicServerMembershipView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const PublicServerMembership &page);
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
