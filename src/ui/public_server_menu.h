// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/public_server_controls.h"
#include "content/catalog_set.h"

#include "ui/message_box.h"
#include "ui/tooltip.h"
#include "ui/remote_text.h"
#include "ui/image_texture.h"
#include "resources/resources.h"

namespace HackerElite {
using PublicServerMenuImages = std::array<std::shared_ptr<const Image>,3>;
enum class PublicServerDestination { About, Membership };
class PublicServerMenu {
private:
    friend class Desktop;
    std::unique_ptr<PublicServerControls> _controls;
public:
    // Shared catalogs/fonts/resources outlive this page.
    PublicServerMenu(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, const Resources *resources,
        std::shared_ptr<const PublicServerMenuImages> images = {});
    PublicServerMenu(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, const Resources *resources,
        ButtonManager &buttons, MessageBox &messages,
        std::shared_ptr<const PublicServerMenuImages> images = {});
    ~PublicServerMenu();
    PublicServerMenu(const PublicServerMenu &) = delete;
    PublicServerMenu &operator=(const PublicServerMenu &) = delete;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, bool animateButtons = true);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    std::optional<PublicServerDestination> takeRequest();
    std::optional<std::string> takeError();
    // Share accepted CPU images across page replacement; no renderer ownership.
    std::shared_ptr<const PublicServerMenuImages> images() const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    ButtonManager &buttons;
    MessageBox &messages;
private:
    PublicServerMenu(const IcuData &data, const CatalogSet &catalogs, std::string locale,
        const FontSet &fonts, bool forceLocalized, std::uint32_t now, const Resources *resources,
        std::shared_ptr<const PublicServerMenuImages> images, PublicServerPageHost host);
    friend class PublicServerMenuView;
    struct State;
    std::shared_ptr<State> _state;
};
class PublicServerMenuView {
public:
    // Renderer/fonts outlive the view. Candidate images upload before replacement.
    PublicServerMenuView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const PublicServerMenu &menu);
    void draw(const PublicServerMenu &menu);
private:
    void prepareImages(const PublicServerMenu &menu);
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background;
    RemoteTextPainter _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
    std::array<std::shared_ptr<const Image>,3> _images;
    std::array<std::unique_ptr<ImageTexture>,3> _textures;
};
} // namespace HackerElite
