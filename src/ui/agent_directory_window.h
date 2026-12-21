// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "ui/task_window.h"
#include "game/task_registry.h"
#include "ui/button_background.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"

namespace HackerElite {
class GameSession;

class AgentDirectoryWindow : public TaskWindow {
public:
    AgentDirectoryWindow(SDL_Renderer &renderer, const IcuData &data, const CatalogSet &catalogs,
                         const std::string &locale, const FontSet &fonts, const Theme &theme,
                         ButtonManager &buttons, MessageBox &messages, GameSession &session,
                         TaskHandle task, bool localized);

    TaskHandle task() const override { return _task; }
    bool active() const override;
    void update();
    void draw() override;
    void raise() override;

private:
    static constexpr std::size_t pageSize = 8;
    void updatePage();

    SDL_Renderer &_renderer;
    GameSession &_session;
    TaskHandle _task;
    PublicServerControls _controls;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    std::vector<std::pair<RemoteText, std::shared_ptr<Button>>> _labels;
    std::vector<std::array<RemoteText, 2>> _rows;
    std::array<std::array<std::shared_ptr<Button>, 2>, pageSize> _cells;
    std::shared_ptr<Button> _previous, _next;
    std::size_t _offset = 0;
    bool _closeRequested = false;
};
} // namespace HackerElite
