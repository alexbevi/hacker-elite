// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "app/catalog_login_options.h"
#include "ui/message_box.h"

namespace HackerElite {
enum class HudAction { None, Hardware, Memory, Status, Finance, SendMail, Software, ConnectionAnalysis };
enum class HudUpgrade { ConnectionAnalysis, LanView };
class HudToolbar {
public:
    // The desktop owns shared controls/dialogs and selected content. Preparation
    // changes no session; the consumer opens a destination before acknowledging it.
    HudToolbar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
               MessageBox &messages, int screenHeight, std::uint32_t now, ScriptCancellation cancellation = {});
    ~HudToolbar();
    HudToolbar(const HudToolbar &) = delete;
    HudToolbar &operator=(const HudToolbar &) = delete;
    // The desktop routes shared pointer input once and services shared overlays.
    void event(SDL_Renderer &renderer, const SDL_Event &event);
    void update(std::uint32_t now, bool animations = true);
    // Before first update, after destination preparation/publication. No allocation.
    void rebaseClock(std::uint32_t now) noexcept;
    static HudAction destination(std::string_view name);
    static std::string_view name(HudAction action);
    std::string_view selection() const;
    void setSelection(HudAction action);
    void installUpgrade(HudUpgrade upgrade, std::uint32_t now);
    void removeUpgrade(HudUpgrade upgrade);
    bool takeLanViewRequest();
    bool animating() const;
    std::optional<HudAction> takeRequest();
    std::optional<std::string> takeError();
    void draw();
    void drawLanView(bool highlighted);
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
