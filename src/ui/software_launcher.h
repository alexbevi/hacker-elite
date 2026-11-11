// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
class SoftwareLauncher {
public:
    struct Selection {
        std::string title;
        float version;
    };
    // The owner executes a canonical installed selection before menu retirement.
    // False retains the unsupported-software notice.
    using Launch = std::function<bool(const Selection &)>;
    // Shared services and the renderer outlive this HUD-owned overlay.
    SoftwareLauncher(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                     const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                     GameSession &session, std::uint32_t now, bool forceLocalized = false,
                     ScriptCancellation cancellation = {}, Launch launch = {});
    ~SoftwareLauncher();
    SoftwareLauncher(const SoftwareLauncher &) = delete;
    SoftwareLauncher &operator=(const SoftwareLauncher &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // Observe blank release only. Desktop still dispatches shared input once.
    void event(const SDL_Event &event, std::uint32_t now);
    // Motion follows UI time; the version-menu deadline pauses with the session.
    void update(std::uint32_t now);
    void draw();
    void raise();
    bool animating() const;
    bool visible() const;
    std::optional<std::string> takeError();
    std::vector<SoundCommand> takeSoundCommands();
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
