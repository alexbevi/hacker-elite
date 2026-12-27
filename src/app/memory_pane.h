// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_list.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "app/local_pane.h"
#include <utility>

namespace HackerElite {
struct MemoryViewState {
    int offset = 0, hoveredGroup = 0;
};

class MemoryPane final : public LocalPane {
public:
    static constexpr std::string_view snapshot = "gateway-files";
    MemoryPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
               ButtonManager &buttons, MessageBox &messages, GameSession &session, MemoryViewState initial,
               std::uint32_t now, std::string_view route, ScriptCancellation cancellation = {},
               std::shared_ptr<const ContentSet> retainedContent = {});
    std::unique_ptr<MemoryPane> prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                              const ContentSet &content, std::uint32_t now) const;
    std::string_view routeName() const { return _form->operation; }
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void event(const SDL_Event &event);
    void draw() override;
    bool takeCloseRequest() { return live() && std::exchange(_requested, false); }
    std::optional<Command> takeCommand() override {
        if (takeCloseRequest()) return Close{};
        return {};
    }
    std::optional<std::string> takeError() override { return std::exchange(_error, {}); }
    std::string_view diagnosticSource() const override { return "desktop.memory"; }
    const std::optional<PlaySound> &closeSound() const override { return _closeSound; }
    void cancel();

private:
    friend class Desktop;
    bool live() const;
    bool registered() const;
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(const FileBank &preview, const std::function<void()> &publish);
    void compose(FileBank bank, int offset, const std::function<void()> &publish = {});
    void activate(const std::string &action, int value);
    void target(int row);
    void failure(const std::exception &why);
    MemoryViewState viewState() const { return {_view->offset(), _hovered}; }
    std::vector<std::shared_ptr<Button>> registrations() const override { return _view->registrations(); }

    GameSession &_session;
    ButtonManager &_buttons;
    MessageBox &_messages;
    ScriptCancellation _cancellation;
    std::uint64_t _revision;
    std::string _agent;
    std::uint32_t _now;
    FileBank _bank;
    int _hovered;
    bool _requested = false, _failed = false;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::shared_ptr<const ContentSet> _retainedContent;
    std::shared_ptr<GameEntry::Form> _form;
    std::unique_ptr<ViewList> _view;
};
} // namespace HackerElite
