// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "resources/resources.h"
#include "ui/message_box.h"
#include "ui/button_background.h"

namespace HackerElite {
enum class HudAction { None, Hardware, Memory, Status, Finance, SendMail, Software, ConnectionAnalysis };
class HudToolbar {
public:
    // The desktop owns shared controls/dialogs and selected content. Preparation
    // changes no session; the consumer opens a destination before acknowledging it.
    HudToolbar(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
               const Resources &resources, int screenHeight, std::uint32_t now, ScriptCancellation cancellation = {});
    ~HudToolbar();
    HudToolbar(const HudToolbar &) = delete;
    HudToolbar &operator=(const HudToolbar &) = delete;
    // The desktop routes shared pointer input once and services shared overlays.
    void event(SDL_Renderer &renderer, const SDL_Event &event);
    void update(std::uint32_t now, bool animations = true);
    // Before first update, after destination preparation/publication. No allocation.
    void rebaseClock(std::uint32_t now) noexcept;
    void setSelection(HudAction action);
    void installConnectionAnalysis(const ContentSet &content, std::string_view locale, std::uint32_t now);
    bool animating() const;
    std::optional<HudAction> takeRequest();
    void cancel();

private:
    friend class HudToolbarView;
    struct State;
    std::shared_ptr<State> _state;
};
class HudToolbarView {
public:
    HudToolbarView(SDL_Renderer &renderer, const HudToolbar &toolbar, const Theme &theme);
    // Image-only controls. Restore the caller's clip; shared overlays draw later.
    void draw(const HudToolbar &toolbar);

private:
    SDL_Renderer *_renderer;
    ButtonBackgrounds _backgrounds;
    Rgb _analysisInk;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 6> _images;
};
} // namespace HackerElite
