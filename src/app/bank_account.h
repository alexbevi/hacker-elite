// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/bank_menu.h"
#include "app/view_source.h"
#include "game/game_session.h"

namespace HackerElite {
class BankAccountPage final : public PanePresentation {
public:
    static constexpr std::string_view operation = "bank.account-overview";
    BankAccountPage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                    GameSession &session, std::uint32_t now, std::optional<FinancialAccountReference> remote = {},
                    ScriptCancellation cancellation = {}, const ContentSet *views = nullptr);
    BankAccountPage(const BankAccountPage &) = delete;
    BankAccountPage &operator=(const BankAccountPage &) = delete;
    void reload(const ContentSet &content, std::uint32_t now);
    void advance(std::uint32_t now);
    TutorialRemotePage observation() const;
    bool event(const SDL_Event &event);
    std::optional<BankAction> takeRequest();
    std::optional<std::string> takeError(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);

private:
    struct Display;
    struct Amounts { std::int32_t balance, loan, rate; };
    const SessionState *live() const;
    bool registered() const;
    Amounts read();
    std::uint32_t compose(Display &display, Amounts amounts, std::uint32_t now);
    std::shared_ptr<Display> prepare(const ContentSet &content, std::uint32_t now);
    bool activate(const Engine::Input &input, bool repeated = false);
    void fail(const std::exception &failure);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    ScriptCancellation _cancellation;
    std::uint64_t _revision, _epoch;
    std::string _agent, _owner;
    SessionText _bank;
    FinancialAccountReference _account;
    std::optional<RemotePrincipal> _principal;
    bool _repay = false, _borrow = false, _failed = false;
    Amounts _amounts{};
    std::uint32_t _lastPoll, _interval = 0;
    std::optional<BankAction> _request;
    std::optional<std::string> _error;
    std::shared_ptr<Display> _display;
};
} // namespace HackerElite
