// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_hud_state.h"
#include "resources/resources.h"
#include "scripts/program.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
class HudHeader {
public:
    using SetSpeed = std::function<void(unsigned)>;

    // The owner applies a speed request synchronously or throws before publication.
    HudHeader(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
              ButtonManager &buttons, MessageBox &messages, SetSpeed setSpeed, const HudHeaderState &initial,
              const Resources &resources, bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~HudHeader();
    HudHeader(const HudHeader &) = delete;
    HudHeader &operator=(const HudHeader &) = delete;
    // Route shared pointer input once at the desktop boundary. Dialog animation
    // and tooltip updates remain the shared desktop owner's responsibility.
    void setEventTime(std::uint32_t now) noexcept;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, const HudHeaderState &published);
    void cancel();
    bool takeLogoffRequest();
    std::optional<std::string> takeError();

private:
    friend class Desktop;
    void showPause(std::uint32_t now);
    struct LocationPresentation {
        RemoteText label;
        std::string address, caption;
    };
    LocationPresentation prepareLocation(std::string_view location) const;
    void publishLocation(LocationPresentation value) noexcept;
    friend class HudHeaderView;
    struct State;
    std::shared_ptr<State> _state;
};
class HudHeaderView {
public:
    HudHeaderView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const HudHeader &header);
    // Draw only this component and restore the caller's clip. The desktop draws
    // its shared tooltip/dialog layers after all panes and controls.
    void draw(const HudHeader &header);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 5> _images;
    RemoteTextPainter _text;
    ButtonBackgrounds _backgrounds;
    TextRenderer _legacy;
    Rgb _foreground;
};
} // namespace HackerElite
