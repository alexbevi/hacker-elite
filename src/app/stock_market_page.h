// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "game/game_session.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;

class StockMarketPage {
public:
    using TradePublisher = std::function<void(SessionStockTrade &)>;
    StockMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                    MessageBox &messages, GameSession &session, TradePublisher publishTrade);
    ~StockMarketPage();
    StockMarketPage(const StockMarketPage &) = delete;
    StockMarketPage &operator=(const StockMarketPage &) = delete;
    void start() noexcept;
    void event(const SDL_Event &event);
    void update();
    void draw();
    bool animating() const;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    const std::vector<std::shared_ptr<Button>> &registrations() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
