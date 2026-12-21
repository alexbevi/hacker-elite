// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
class VoicePhonePage {
  public:
    enum class Phase { Ringing, Connecting, Speaking, HungUp, Complete };
    using Clock = std::function<double()>;
    // Shared services and the session outlive this embedded page.
    VoicePhonePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, const GameSession &session, const SessionState &snapshot,
                   std::uint32_t uiSeed, Clock clock = {});
    ~VoicePhonePage();
    VoicePhonePage(const VoicePhonePage &) = delete;
    VoicePhonePage &operator=(const VoicePhonePage &) = delete;
    void start() noexcept;
    void update();
    void draw();
    bool animating() const;
    Phase phase() const;
    std::optional<VoicePhoneObservation> observation() const;
    const VoicePhoneFacts &facts() const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    std::vector<SoundCommand> takeSoundCommands();

  private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
