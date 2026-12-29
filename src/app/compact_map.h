// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/map_route.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
class CompactMapView;
struct ViewSource;

enum class CompactMapAction { Expand, Disconnect };
class CompactMap {
public:
    static constexpr std::string_view snapshot = "compact-map";
    CompactMap(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
               ButtonManager &buttons, MessageBox &messages, const GameSession &session, const SessionState &initial,
               const Resources &resources, int screenWidth, std::string_view route, bool forceLocalized = false,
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
    // Requests recheck the bound publication revision, agent and captured route/connection state.
    std::optional<CompactMapAction> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::string_view routeName() const;
    const std::optional<PlaySound> &transitionSound() const noexcept;
    std::vector<std::shared_ptr<Button>> registrations() const;
    MapAnimation animation() const noexcept;
    void setAnimation(MapAnimation value) noexcept;
    std::unique_ptr<CompactMapView> reload(SDL_Renderer &renderer, const ViewSource &view, int screenWidth,
                                           std::uint32_t now);
    void publishDisconnect(const SessionState &candidate, const std::function<void()> &publish);
    void clearDisconnectCaption() noexcept;
    std::string connectionCaption(bool connected) const;
    void publishConnectionCaption(std::string caption) noexcept;
    friend class CompactMapView;
    struct State;
    std::shared_ptr<State> _state;
};
class CompactMapView {
public:
    CompactMapView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const CompactMap &map);
    void draw(const CompactMap &map);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    ImageTexture _image;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    TextRenderer _legacy;
    Rgb _foreground;
};
} // namespace HackerElite
