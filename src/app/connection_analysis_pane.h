// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/game_entry.h"
#include "app/view_diagram.h"
#include "audio/sound_command.h"
#include "game/world_security.h"
#include "app/local_pane.h"
#include <utility>

namespace HackerElite {
class GameSession;

class ConnectionAnalysisPane final : public LocalPane {
public:
    static constexpr std::string_view snapshot = "connection-systems";
    ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &views,
                           ButtonManager &buttons, MessageBox &messages, GameSession &session, std::uint32_t now,
                           std::string_view route, std::shared_ptr<const ContentSet> retainedContent = {});
    std::unique_ptr<ConnectionAnalysisPane> prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                                        const ContentSet &views, std::uint32_t now) const;

    std::string_view routeName() const { return _form->operation; }

    struct TargetRequest {
        std::string endpoint;
        std::size_t ordinal;
        SDL_Rect bounds;
    };
    std::optional<TargetRequest> takeTargetRequest() { return std::exchange(_targetRequest, {}); }
    Phase commandPhase() const override { return Phase::Shell; }
    std::optional<Command> takeCommand() override {
        if (std::exchange(_close, false)) return Close{};
        return {};
    }
    std::optional<std::string> takeError() override { return std::exchange(_error, {}); }
    std::string_view diagnosticSource() const override { return "desktop.connection-analysis"; }
    const std::optional<PlaySound> &closeSound() const override { return _closeSound; }
    void update(GameSession &session, std::uint32_t now);
    void draw() override { _diagram.draw(_now); }
    std::vector<std::shared_ptr<Button>> registrations() const override { return _frame.registrations(); }
    bool animating() const override { return _diagram.animating(); }

private:
    ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &views,
                           ButtonManager &buttons, MessageBox &messages, std::uint32_t now, std::string_view route,
                           std::shared_ptr<const ContentSet> retainedContent = {});
    void activate(const std::string &action, const Button &button);
    void compose(bool initial);
    bool acceptsDevices() const { return _scan.available && _scan.systems.size() <= _capacity; }

    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::shared_ptr<const ContentSet> _retainedContent;
    std::shared_ptr<GameEntry::Form> _form;
    ViewCanvas _frame;
    ViewDiagram _diagram;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::optional<TargetRequest> _targetRequest;
    struct Scan {
        std::vector<SecuritySystemState> systems;
        std::string target, name, phase, next;
        std::uint32_t started = 0, delay = 0;
        int monitor = 0, flagged = -1;
        bool available = false, deadlineRetained = false;
    } _scan;
    std::uint32_t _now;
    std::size_t _capacity = 0;
    bool _close = false;
};
}
