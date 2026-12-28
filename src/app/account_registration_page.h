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

class AccountRegistrationPage final : public PanePresentation {
public:
    enum class Request { Submit, Cancel, Continue };
    enum class Service { StockMarket, Bank };
    static constexpr std::string_view defaultOperation(Service service) {
        return service == Service::Bank ? "bank.registration" : "stock-market.registration";
    }
    AccountRegistrationPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                            MessageBox &messages, const GameSession &session, Service service, bool confirmation,
                            std::uint32_t now, const ContentSet *views, std::string_view operation);
    ~AccountRegistrationPage() override;
    void start();
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void reload(const ContentSet &content, std::uint32_t now);
    void reject(std::uint32_t now);
    std::optional<std::string> takeError();
    void draw() override;
    bool current() const;
    bool animating() const override;
    bool confirmation() const;
    Service service() const;
    std::string_view operation() const;
    TutorialRemotePage observation() const;
    std::optional<Request> takeRequest();
    std::array<std::string, 3> fields() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
