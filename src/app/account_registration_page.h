// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;

class AccountRegistrationPage final : public PanePresentation {
public:
    enum class Request { Submit, Cancel, Continue };
    enum class Service { StockMarket, Bank };
    AccountRegistrationPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                            MessageBox &messages, const GameSession &session, Service service, bool confirmation);
    ~AccountRegistrationPage() override;
    void start();
    void event(const SDL_Event &event);
    void draw() override;
    bool current() const;
    bool animating() const override;
    bool confirmation() const;
    Service service() const;
    std::optional<Request> takeRequest();
    std::array<std::string, 3> fields() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
