// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"
#include "game/session_hud_state.h"

namespace HackerElite {
class HudHeader {
public:
    using SetSpeed = std::function<void(unsigned)>;
    HudHeader(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
              MessageBox &messages, SetSpeed setSpeed, const HudHeaderState &initial,
              ScriptCancellation cancellation = {});
    ~HudHeader();
    HudHeader(const HudHeader &) = delete;
    HudHeader &operator=(const HudHeader &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, const HudHeaderState &published);
    void draw();
    void cancel();
    bool takeLogoffRequest();
    std::optional<std::string> takeError();

private:
    friend class Desktop;
    static constexpr std::string_view operation = "hud.header";
    HudHeader(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
              SetSpeed setSpeed, const HudHeaderState &initial, ScriptCancellation cancellation, std::uint32_t now);
    void reload(SDL_Renderer &renderer, ViewSource source, const HudHeaderState &published, std::uint32_t now);
    std::span<const std::shared_ptr<Button>> registrations() const;
    void restore(std::uint32_t now, unsigned speed);
    struct LocationPresentation {
        std::string address;
        std::optional<ViewCanvas::Caption> caption;
    };
    LocationPresentation prepareLocation(std::string_view location) const;
    void publishLocation(LocationPresentation value) noexcept;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
