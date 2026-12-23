// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "resources/gateway_definitions.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class GatewayCataloguePage final : public RemotePageInput {
public:
    static constexpr std::string_view target = "hacker-elite:gateway-catalogue";
    using Purchase = std::function<void(SessionGatewayPurchase &)>;
    // Shared services, renderer and stable session outlive this embedded page.
    GatewayCataloguePage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, std::uint32_t now,
                         const ContentSet &rules, const GatewayDefinitions &definitions, Purchase purchase);
    ~GatewayCataloguePage() override;
    GatewayCataloguePage(const GatewayCataloguePage &) = delete;
    GatewayCataloguePage &operator=(const GatewayCataloguePage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
