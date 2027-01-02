// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/form_screen.h"
#include <variant>

namespace HackerElite {
class PublicServerForm final : public FormScreen {
public:
    enum class Role { Page, Registration, GatewaySelection, GatewayExplanation };

private:
    const bool _defconMap;
    const Role _role;
    bool _submissionFailed = false;

public:
    static constexpr std::string_view pagePrefix = "public-server.";
    static constexpr auto about = "public-server.about";
    static constexpr auto menu = "public-server.menu";
    static constexpr auto membership = "public-server.membership";
    static bool acceptsPage(std::string_view source, std::string_view target);
    struct Route {
        std::string operation;
        Role role = Role::Page;
    };
    static constexpr auto registration = "public-server.registration";
    static constexpr auto gateway = "gateway.select";
    static constexpr auto selected = "gateway.selected";
    struct Connect { std::string operation; };
    struct Login {};
    using Destination = std::variant<Route, Login, AgentRegistration, GatewaySelection, Connect>;

    PublicServerForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                     std::uint32_t now, PublicServerPageHost host = {}, std::string operation = about,
                     ViewCanvas::Images *images = nullptr, std::shared_ptr<const ContentSet> retained = {},
                     Role role = Role::Page);
    std::string_view routeName() const { return form.operation(); }
    Role role() const { return _role; }
    void reload(const ContentSet &content, std::uint32_t now) override;
    std::optional<Destination> takeRequest(bool running, std::uint32_t now, bool registered = false);
};
} // namespace HackerElite
