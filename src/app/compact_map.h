// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/map_route.h"
#include "ui/message_box.h"
#include <functional>

namespace HackerElite {
struct ViewSource;

enum class CompactMapAction { Expand, Disconnect };
class CompactMap {
public:
    static constexpr std::string_view snapshot = "compact-map";
    CompactMap(SDL_Renderer &renderer, const ViewSource &source, ButtonManager &buttons, MessageBox &messages,
               const GameSession &session, const SessionState &initial, int screenWidth, std::string_view route,
               ScriptCancellation cancellation = {});
    ~CompactMap();
    CompactMap(const CompactMap &) = delete;
    CompactMap &operator=(const CompactMap &) = delete;
    // After destination preflight and session publication. Scalar-only, without allocation.
    void start() noexcept;
    // The desktop routes shared input and services shared overlays once.
    void setEventTime(std::uint32_t now) noexcept;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    // Requests recheck the bound publication revision, agent and captured route/connection state.
    std::optional<CompactMapAction> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    const std::optional<PlaySound> &transitionSound() const noexcept;
    std::vector<std::shared_ptr<Button>> registrations() const;
    MapAnimation animation() const noexcept;
    void setAnimation(MapAnimation value) noexcept;
    void reload(SDL_Renderer &renderer, const ViewSource &view, int screenWidth, std::uint32_t now,
                std::string_view operation, std::shared_ptr<const ContentSet> retainedContent);
    void publishDisconnect(const SessionState &candidate, const std::function<void()> &publish);
    void clearDisconnectCaption() noexcept;
    std::string connectionCaption(bool connected) const;
    void publishConnectionCaption(std::string caption) noexcept;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
