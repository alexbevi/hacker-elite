// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class HardwareMarketPage final : public RemotePageInput {
public:
    static constexpr std::string_view target = "hacker-elite:hardware-market";
    // The renderer, services and session outlive the embedded page.
    HardwareMarketPage(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::uint32_t now, const ContentSet &rules,
        std::function<void(SessionHardwarePurchase &)> publish);
    HardwareMarketPage(const HardwareMarketPage &) = delete;
    HardwareMarketPage &operator=(const HardwareMarketPage &) = delete;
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
