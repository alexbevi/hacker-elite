// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/message_box.h"

namespace HackerElite {
class BankTransferPage {
  public:
    // Shared services, session and renderer outlive this embedded page.
    BankTransferPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<LoanOperation> loan = {});
    ~BankTransferPage();
    BankTransferPage(const BankTransferPage &) = delete;
    BankTransferPage &operator=(const BankTransferPage &) = delete;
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
