// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_hud_state.h"
#include "game/task_registry.h"
#include "ui/public_server_controls.h"
#include "ui/scroll_text.h"

namespace HackerElite {
class GameSession;

class RevelationTrackerWindow {
public:
    RevelationTrackerWindow(SDL_Renderer &renderer, const IcuData &data, const CatalogSet &catalogs,
                            std::string locale, const FontSet &fonts, const Theme &theme, const Resources &resources,
                            ButtonManager &buttons, MessageBox &messages, GameSession &session,
                            TaskHandle task, std::uint32_t now, bool localized);

    TaskHandle task() const { return _task; }
    bool active() const;
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw();
    void raise();

private:
    CatalogSelection caption(std::string_view key) const;

    const CatalogSet &_catalogs;
    std::string _locale;
    bool _reference;
    GameSession &_session;
    TaskHandle _task;
    const std::uint32_t _listeningUntil;
    PublicServerControls _controls;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _painter;
    std::vector<std::pair<RemoteText, std::shared_ptr<Button>>> _labels;
    std::unique_ptr<ScrollText> _text;
    std::optional<RevelationTrackerReport> _displayed;
    bool _listening = true, _closeRequested = false;
};
} // namespace HackerElite
