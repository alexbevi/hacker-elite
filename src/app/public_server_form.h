// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_form.h"
#include "app/view_reload.h"
#include "ui/public_server_controls.h"
#include "ui/pane_presentation.h"
#include "ui/tooltip.h"
#include <utility>
#include <variant>

namespace HackerElite {
class PublicServerForm final : public PanePresentation {
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    const bool _defconMap;
    PublicServerControls _controls;
    std::optional<ViewForm::Event> _event;
    std::optional<std::string> _error;
    std::optional<TooltipView> _tooltips;
    std::optional<MessageBoxView> _dialogs;
    ViewReload _reload;
    bool _submissionFailed = false;

    void fail(const std::exception &error, std::uint32_t now);

public:
    static constexpr auto about = "public-server.about";
    static constexpr auto menu = "public-server.menu";
    static constexpr auto membership = "public-server.membership";
    static bool acceptsPage(std::string_view source, std::string_view target);
    struct Route {
        std::string operation;
    };
    static constexpr auto registration = "public-server.registration";
    static constexpr auto gateway = "gateway.select";
    static constexpr auto selected = "gateway.selected";
    struct Connect {};
    struct Login {};
    using Destination = std::variant<Route, Login, AgentRegistration, GatewaySelection, Connect>;

    PublicServerForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                     std::uint32_t now, PublicServerPageHost host = {}, std::string operation = about,
                     ViewCanvas::Images *images = nullptr);
    void reload(const ContentSet &content, std::uint32_t now);
    bool developmentInput(const SDL_Event &event, SDL_WindowID window, std::uint32_t now,
                          std::unique_ptr<const ContentSet> &accepted);
    void event(const SDL_Event &event) {
        if (messages.visible()) buttons.event(_renderer, event);
        else form.event(event);
    }
    void update(std::uint32_t now, bool animateButtons = true);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override { return form.registrations(); }
    LoginInput *input() const { return form.input(); }
    std::optional<Destination> takeRequest(bool running, std::uint32_t now, bool registered = false);
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }
    ButtonManager &buttons;
    MessageBox &messages;
    ViewForm form;
};
} // namespace HackerElite
