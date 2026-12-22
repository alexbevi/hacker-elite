// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_hud_state.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"

#include <functional>

namespace HackerElite {
class StatusPane {
public:
    using IsCurrent = std::function<bool()>;
    // Shared presentation services and any borrows in isCurrent outlive the pane.
    StatusPane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
               ButtonManager &buttons, MessageBox &messages, const HudStatusState &snapshot,
               IsCurrent isCurrent, std::uint32_t now, bool forceLocalized = false);
    ~StatusPane();
    StatusPane(const StatusPane &) = delete;
    StatusPane &operator=(const StatusPane &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // Caption animation follows the UI clock, including while game time is paused.
    void update(std::uint32_t now);
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    friend class StatusPaneView;
    std::vector<std::shared_ptr<Button>> registrations() const;
    struct State;
    std::shared_ptr<State> _state;
};
class StatusPaneView {
public:
    StatusPaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const StatusPane &pane);

private:
    friend class Desktop;
    // Validate future ratings; an open native Status pane keeps its entry snapshot.
    void preflight(const StatusPane &pane, HudStatusRatings model);
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    Rgb _border;
};
} // namespace HackerElite
