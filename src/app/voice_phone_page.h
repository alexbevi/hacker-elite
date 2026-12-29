// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/game_entry.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"
#include <functional>

namespace HackerElite {
class VoicePhonePage final : public OnDemandPanePresentation {
  public:
    static constexpr std::string_view call = "phone.call";
    enum class Phase { Ringing, Connecting, Speaking, HungUp, Complete };
    using Clock = std::function<double()>;
    // Shared services and the session outlive this embedded page.
    VoicePhonePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, const GameSession &session, const SessionState &snapshot,
                   std::uint32_t uiSeed, Clock clock = {}, const ContentSet *views = nullptr,
                   std::string_view operation = call);
    ~VoicePhonePage() override;
    VoicePhonePage(const VoicePhonePage &) = delete;
    VoicePhonePage &operator=(const VoicePhonePage &) = delete;
    void start() noexcept;
    std::string_view operation() const;
    void reload(const ContentSet &content, std::uint32_t now);
    void update(std::uint32_t now = static_cast<std::uint32_t>(SDL_GetTicks()));
    void draw() override;
    bool animating() const override;
    std::optional<int> nextWakeDelay() const override;
    bool takeRedrawRequest() override;
    Phase phase() const;
    TutorialRemotePage tutorialObservation() const;
    std::optional<VoicePhoneObservation> observation() const;
    const VoicePhoneFacts &facts() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    std::vector<SoundCommand> takeSoundCommands() override;

  private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
