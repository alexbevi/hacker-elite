// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "resources/resources.h"
#include "ui/message_box.h"

namespace HackerElite {
enum class HudAction { None, Hardware, Memory, Status, Finance, SendMail, Software };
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
    void setEventTime(std::uint32_t now) noexcept;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, bool animations = true);
    // Before first update, after destination preparation/publication. No Lua or allocation.
    void rebaseClock(std::uint32_t now) noexcept;
    void setSelection(HudAction action);
    bool animating() const;
    std::optional<HudAction> takeRequest();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    void cancel();

private:
    friend class HudToolbarView;
    struct State;
    std::shared_ptr<State> _state;
};
class HudToolbarView {
public:
    HudToolbarView(SDL_Renderer &renderer, const HudToolbar &toolbar);
    // Image-only controls. Restore the caller's clip; shared overlays draw later.
    void draw(const HudToolbar &toolbar);

private:
    SDL_Renderer *_renderer;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 6> _images;
};
} // namespace HackerElite
