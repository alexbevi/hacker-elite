// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/message_box.h"

namespace HackerElite {
class BankTransferPage final : public RemotePageInput {
  public:
    static constexpr std::string_view target = "hacker-elite:bank-transfer";
    BankTransferPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<LoanOperation> loan = {},
                     const ContentSet *views = nullptr);
    ~BankTransferPage() override;
    BankTransferPage(const BankTransferPage &) = delete;
    BankTransferPage &operator=(const BankTransferPage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
  private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
