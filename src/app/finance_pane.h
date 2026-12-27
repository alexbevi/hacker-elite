// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_list.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "app/local_pane.h"
#include <utility>

namespace HackerElite {
class FinancePane final : public LocalPane {
public:
    static constexpr std::string_view snapshot = "player-accounts";
    FinancePane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                ButtonManager &buttons, MessageBox &messages, const GameSession &session, std::uint32_t now,
                std::string_view route, ScriptCancellation cancellation = {},
                std::shared_ptr<const ContentSet> retainedContent = {});
    std::string_view routeName() const { return _form->operation; }
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void preflight(const SessionState &model);
    void draw() override;
    bool animating() const override { return _view.animating(); }
    std::vector<std::shared_ptr<Button>> registrations() const override { return _view.registrations(); }
    const std::optional<PlaySound> &closeSound() const override { return _closeSound; }
    Phase commandPhase() const override { return Phase::BeforeLayout; }
    std::optional<Command> takeCommand() override;
    std::optional<std::string> takeError() override { return std::exchange(_error, {}); }
    std::string_view diagnosticSource() const override { return "desktop.finance"; }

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
    std::optional<Command> _request;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    bool _failed = false;
    std::shared_ptr<const ContentSet> _retainedContent;
    std::shared_ptr<GameEntry::Form> _form;
    ViewList _view;
};
} // namespace HackerElite
