// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/session_state.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"
#include <functional>

namespace HackerElite {
enum class BankAction { Account, Statement, Transfer, Unavailable, Leave, ReturnToMenu, Borrow, Repay };
struct BankMenuAccess {
    bool readAccount = true, manageAccount = true, readStatement = true;
    std::function<bool()> current;
};
class BankMenu final : public PanePresentation {
public:
    static constexpr std::string_view target = "hacker-elite:bank-menu";
    BankMenu(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
             const SessionHost &bank, std::uint32_t now, BankMenuAccess access = {}, const ContentSet *views = nullptr);
    BankMenu(const BankMenu &) = delete;
    BankMenu &operator=(const BankMenu &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<BankAction> takeRequest();
    std::optional<std::string> takeError(std::uint32_t now);
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);

private:
    struct State;
    std::shared_ptr<State> prepare(const ContentSet &content, std::uint32_t now);
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::string _address;
    SessionText _owner;
    std::uint32_t _start;
    BankMenuAccess _access;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
