// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"

namespace HackerElite {
class BankRecordPage {
public:
    // Shared services/session outlive the page and its captured, noneditable display.
    BankRecordPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, GameSession &session, BankRecordView view, std::uint32_t now);
    ~BankRecordPage();
    BankRecordPage(const BankRecordPage &) = delete;
    BankRecordPage &operator=(const BankRecordPage &) = delete;
    void start() noexcept;
    void update(std::uint32_t now);
    void draw();
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
