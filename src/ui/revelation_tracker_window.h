// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/task_registry.h"
#include "ui/public_server_controls.h"
#include "ui/scroll_text.h"

namespace HackerElite {
struct CatalogLoginData;
class GameSession;

class RevelationTrackerWindow {
public:
    RevelationTrackerWindow(SDL_Renderer &renderer, const CatalogLoginData &shared,
                            ButtonManager &buttons, MessageBox &messages, GameSession &session,
                            TaskHandle task, std::uint32_t now);

    TaskHandle task() const { return _task; }
    bool active() const;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw();
    void raise();

private:
    struct Infection {
        std::string address;
        std::optional<std::uint32_t> date;
        bool operator==(const Infection &) const = default;
    };

    struct Report {
        std::vector<Infection> infections;
        bool hasTrackedAddresses = false;
        bool operator==(const Report &) const = default;
    };

    const CatalogLoginData &_shared;
    GameSession &_session;
    TaskHandle _task;
    const std::uint32_t _listeningUntil;
    PublicServerControls _controls;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    std::vector<std::pair<RemoteText, std::shared_ptr<Button>>> _labels;
    std::unique_ptr<ScrollText> _text;
    std::optional<Report> _displayed;
    bool _listening = true, _closeRequested = false;
};
} // namespace HackerElite
