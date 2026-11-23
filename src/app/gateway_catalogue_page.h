// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "resources/gateway_definitions.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class GatewayCataloguePage {
public:
    using Purchase = std::function<void(SessionGatewayPurchase &)>;
    // Shared services, renderer and stable session outlive this embedded page.
    GatewayCataloguePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, const GatewayDefinitions &definitions,
                         std::uint32_t now, Purchase purchase);
    ~GatewayCataloguePage();
    GatewayCataloguePage(const GatewayCataloguePage &) = delete;
    GatewayCataloguePage &operator=(const GatewayCataloguePage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
