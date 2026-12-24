// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "ui/pane_presentation.h"
#include <functional>
#include <optional>

struct SDL_Renderer;

namespace HackerElite {
class ButtonManager;
struct CatalogLoginData;
class MessageBox;
class ViewForm;

class StatusPane final : public PanePresentation {
public:
    using IsCurrent = std::function<bool()>;
    StatusPane(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
               HudStatusState snapshot, IsCurrent current, std::uint32_t now);
    ~StatusPane() override;
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void update(std::uint32_t now);
    void preflight(HudStatusRatings ratings);
    void draw() override;
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    const std::optional<PlaySound> &closeSound() const { return _closeSound; }
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    std::unique_ptr<ViewForm> compose(HudStatusRatings ratings, std::optional<PlaySound> &cue);
    bool registered() const;
    void failure(const std::exception &why);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    HudStatusState _snapshot;
    IsCurrent _current;
    std::uint32_t _now;
    std::unique_ptr<ViewForm> _view;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::weak_ptr<Button> _dialog;
    bool _close = false, _failed = false;
};
} // namespace HackerElite
