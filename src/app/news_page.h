// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/button_manager.h"

namespace HackerElite {
class MessageBox;
class NewsPage {
public:
    NewsPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
             MessageBox &messages, GameSession &session);
    NewsPage(const NewsPage &) = delete;
    NewsPage &operator=(const NewsPage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    bool animating() const;
    void draw();
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
