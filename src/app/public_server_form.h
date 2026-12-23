// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_form.h"
#include "app/view_reload.h"
#include "ui/public_server_controls.h"
#include "ui/tooltip.h"
#include <utility>

namespace HackerElite {
class PublicServerForm {
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    PublicServerControls _controls;
    std::optional<ViewForm::Event> _event;
    std::optional<std::string> _error;
    std::optional<TooltipView> _tooltips;
    std::optional<MessageBoxView> _dialogs;
    ViewReload _reload;

    void fail(const std::exception &error, std::uint32_t now);

public:
    static constexpr auto about = "public-server.about";
    static constexpr auto menu = "public-server.menu";
    enum class Destination { About, Menu, Membership, Login };

    PublicServerForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                     std::uint32_t now, PublicServerPageHost host = {}, std::string operation = about,
                     ViewCanvas::Images *images = nullptr);
    bool developmentInput(const SDL_Event &event, SDL_WindowID window, std::uint32_t now,
                          std::unique_ptr<const ContentSet> &accepted);
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t) {
        if (messages.visible()) buttons.event(renderer, event);
        else form.event(event);
    }
    void update(std::uint32_t now, bool animateButtons = true);
    void draw();
    bool animating() const;
    std::optional<Destination> takeRequest(bool running, std::uint32_t now);
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }
    void show(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        _controls.show(title, body, now);
    }

    ButtonManager &buttons;
    MessageBox &messages;
    ViewForm form;
};
} // namespace HackerElite
