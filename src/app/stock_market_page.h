// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "game/tutorial_progression.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;

class StockMarketPage final : public PanePresentation {
public:
    static constexpr std::string_view operation = "stock-market.quotes";
    using TradePublisher = std::function<void(SessionStockTrade &)>;
    StockMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                    MessageBox &messages, GameSession &session, TradePublisher publishTrade,
                    std::uint32_t now, const ContentSet *views);
    ~StockMarketPage() override;
    StockMarketPage(const StockMarketPage &) = delete;
    StockMarketPage &operator=(const StockMarketPage &) = delete;
    void start() noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void reload(const ContentSet &content, std::uint32_t now);
    void draw() override;
    bool animating() const override;
    TutorialRemotePage observation() const;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
