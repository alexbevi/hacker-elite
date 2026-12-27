// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_list.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/pane_presentation.h"
#include <utility>

namespace HackerElite {
struct FinanceAccountAction {
    enum class Kind { Select, Dial };
    Kind kind;
    FinancialAccountReference account;
};

class FinancePane final : public PanePresentation {
public:
    struct Close {};
    using Request = std::variant<FinanceAccountAction, Close>;
    static constexpr std::string_view operation = "pane.finance";
    FinancePane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                ButtonManager &buttons, MessageBox &messages, const GameSession &session, std::uint32_t now,
                ScriptCancellation cancellation = {}, std::string_view route = operation);
    std::string_view routeName() const { return _form->operation; }
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void preflight(const SessionState &model);
    void draw() override;
    bool animating() const override { return _view.animating(); }
    std::vector<std::shared_ptr<Button>> registrations() const override { return _view.registrations(); }
    const std::optional<PlaySound> &closeSound() const { return _closeSound; }
    std::optional<Request> takeRequest();
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }

private:
    friend class Desktop;
    std::unique_ptr<FinancePane> prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                               const ContentSet &content, std::uint32_t now) const;
    bool live() const;
    bool registered() const;
    void checkControls() const;
    void compose(const SessionState &model, bool initial, bool preview);
    void activate(const std::string &action, int row);
    void failure(const std::exception &why);

    const GameSession &_session;
    ButtonManager &_buttons;
    MessageBox &_messages;
    ScriptCancellation _cancellation;
    std::uint64_t _revision;
    std::string _agent;
    std::uint32_t _now, _start = 0;
    std::optional<std::uint32_t> _delay;
    std::vector<FinancialAccountReference> _accounts;
    std::vector<std::int32_t> _balances;
    std::optional<Request> _request;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    bool _failed = false;
    std::shared_ptr<GameEntry::Form> _form;
    ViewList _view;
};
} // namespace HackerElite
