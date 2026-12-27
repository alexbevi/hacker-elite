// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "ui/message_box.h"
#include <variant>

namespace HackerElite {
enum class HudAction { None, Software, ConnectionAnalysis };
enum class HudUpgrade { ConnectionAnalysis, LanView };
class HudToolbar {
public:
    struct PackPane {
        std::string target;
        bool operator==(const PackPane &) const = default;
    };
    using Request = std::variant<HudAction, PackPane>;

    static constexpr std::string_view operation = "hud.toolbar";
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
    Request resolve(std::string_view destination) const;
    bool bindsForm(std::string_view target) const;
    static HudAction destination(std::string_view name);
    static std::string_view name(HudAction action);
    std::string_view selection() const;
    void setSelection(Request pane);
    void installUpgrade(HudUpgrade upgrade, std::uint32_t now);
    void removeUpgrade(HudUpgrade upgrade);
    bool takeLanViewRequest();
    bool animating() const;
    std::optional<Request> takeRequest();
    std::optional<std::string> takeError();
    void draw();
    void drawLanView(bool highlighted);
    void cancel();

private:
    friend class Desktop;
    HudToolbar(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
               int screenHeight, std::uint32_t now, ScriptCancellation cancellation);
    std::vector<std::shared_ptr<Button>> registrations() const;
    void reload(SDL_Renderer &renderer, ViewSource source, std::uint32_t now, bool analysisOwned, bool lanOwned,
                bool lanHighlighted);
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
