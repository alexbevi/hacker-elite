// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class HardwareMarketPage final : public RemotePageInput {
public:
    // The renderer, services and session outlive the embedded page.
    HardwareMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::function<void(SessionHardwarePurchase &)> publish);
    HardwareMarketPage(const HardwareMarketPage &) = delete;
    HardwareMarketPage &operator=(const HardwareMarketPage &) = delete;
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
