// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/game_entry.h"
#include "app/view_diagram.h"
#include "audio/sound_command.h"
#include "game/world_security.h"
#include "ui/pane_presentation.h"
#include <utility>

namespace HackerElite {
class GameSession;

class ConnectionAnalysisPane final : public PanePresentation {
public:
    ConnectionAnalysisPane(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, GameSession &session, std::uint32_t now);

    struct TargetRequest {
        std::string endpoint;
        std::size_t ordinal;
        SDL_Rect bounds;
    };
    std::optional<TargetRequest> takeTargetRequest() { return std::exchange(_targetRequest, {}); }
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }
    bool takeCloseRequest() { return std::exchange(_close, false); }
    const auto &closeSound() const { return _closeSound; }
    void update(GameSession &session, std::uint32_t now);
    void draw() override { _diagram.draw(_now); }
    std::vector<std::shared_ptr<Button>> registrations() const override { return _frame.registrations(); }
    bool animating() const override { return _diagram.animating(); }

private:
    void activate(const std::string &action, const Button &button);
    void compose(bool initial);
    bool acceptsDevices() const { return _available && _systems.size() <= _capacity; }

    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::shared_ptr<GameEntry::Form> _form;
    ViewCanvas _frame;
    ViewDiagram _diagram;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::optional<TargetRequest> _targetRequest;
    std::vector<SecuritySystemState> _systems;
    std::string _target, _name, _phase, _next;
    std::uint32_t _started = 0, _delay = 0, _now = 0;
    int _monitor = 0, _flagged = -1;
    std::size_t _capacity = 0;
    bool _available = false, _close = false;
};
}
