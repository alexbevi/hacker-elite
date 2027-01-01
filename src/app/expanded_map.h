// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/map_route.h"
#include "ui/message_box.h"
#include "ui/theme.h"
#include <functional>

namespace HackerElite {
enum class ExpandedMapAction { Close, Connect, Disconnect };
class ExpandedMap {
public:
    static constexpr std::string_view snapshot = "expanded-map";
    // Shared services/renderer outlive this prepared owner. UI seed is independent
    // of gameplay RNG. Construction prepares text, images, labels and controls.
    ExpandedMap(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                GameSession &session, const SessionState &initial, const Resources &resources, int screenWidth,
                std::uint32_t uiSeed, std::string_view route, bool forceLocalized = false,
                ScriptCancellation cancellation = {}, std::shared_ptr<const ContentSet> retainedContent = {});
    ~ExpandedMap();
    ExpandedMap(const ExpandedMap &) = delete;
    ExpandedMap &operator=(const ExpandedMap &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    // Convenience dispatch for isolated use. Desktop will dispatch its shared manager once.
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    // Capture/recheck route, visible input and session publication before delivery.
    // Requests do not mutate state. Save publishes a checked in-memory snapshot.
    std::optional<ExpandedMapAction> takeRequest();
    std::vector<SoundCommand> takeSoundCommands();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::string_view routeName() const;
    const std::optional<PlaySound> &transitionSound() const noexcept;
    std::vector<std::shared_ptr<Button>> registrations() const;
    MapAnimation animation() const noexcept;
    void setAnimation(MapAnimation value) noexcept;
    void prepareResume(const SessionState &model, const std::function<void()> &publish = {});
    void reload(const std::shared_ptr<const ContentSet> &content, const Theme &theme, const Resources &resources,
                std::uint32_t now, std::string_view route);
    void clearStatus() noexcept;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
