// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_source.h"
#include "ui/message_box.h"
#include <functional>
#include <variant>
#include <vector>

namespace HackerElite {
class HudToolbar {
public:
    struct PackPane {
        std::string target;
        bool operator==(const PackPane &) const = default;
    };
    struct ClosePane {
        bool operator==(const ClosePane &) const = default;
    };
    using Request = std::variant<ClosePane, PackPane>;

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
    std::string_view selection() const;
    void setSelection(Request pane);
    enum class SelectionLoss { Reject, Clear };
    bool configureUpgrades(std::span<const std::string> owned, std::uint32_t now,
                           const std::function<void()> &publish = {}, SelectionLoss loss = SelectionLoss::Reject);
    bool takeLanViewRequest();
    bool animating() const;
    std::optional<Request> takeRequest();
    std::optional<std::string> takeError();
    void draw();
    void drawLanView(bool highlighted);
    void cancel();

private:
    friend class Desktop;
    bool ownsConnectionAnalysis(std::span<const std::string> upgrades) const;
    bool ownsLanView(std::span<const std::string> upgrades) const;
    HudToolbar(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
               int screenHeight, std::uint32_t now, ScriptCancellation cancellation);
    std::vector<std::shared_ptr<Button>> registrations() const;
    bool configureParts(std::vector<std::string> parts, std::uint32_t now, const std::function<void()> &publish,
                        ButtonManager::Replacement::Interaction interaction,
                        SelectionLoss loss = SelectionLoss::Reject);
    void reload(SDL_Renderer &renderer, ViewSource source, std::uint32_t now,
                std::span<const std::string> upgrades, bool lanHighlighted);
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
