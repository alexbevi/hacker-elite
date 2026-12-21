// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;

class AccountRegistrationPage {
public:
    enum class Request { Submit, Cancel, Continue };
    enum class Service { StockMarket, Bank };
    AccountRegistrationPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                            MessageBox &messages, const GameSession &session, Service service, bool confirmation);
    ~AccountRegistrationPage();
    void start();
    void event(const SDL_Event &event);
    void draw();
    bool current() const;
    bool animating() const;
    bool confirmation() const;
    Service service() const;
    std::optional<Request> takeRequest();
    std::array<std::string, 3> fields() const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
