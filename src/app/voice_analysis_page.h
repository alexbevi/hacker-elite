// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"

namespace HackerElite {
class VoiceAnalysisPage {
  public:
    enum class Phase { Awaiting, Playing, Granted, Denied };
    // The renderer, shared services and session outlive the page and prepared playback.
    VoiceAnalysisPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                      MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                      std::uint32_t uiSeed, VoiceAnalyserClock clock = {});
    ~VoiceAnalysisPage();
    VoiceAnalysisPage(const VoiceAnalysisPage &) = delete;
    VoiceAnalysisPage &operator=(const VoiceAnalysisPage &) = delete;
    void start() noexcept;
    bool current() const noexcept;
    Phase phase() const;
    bool animating() const;
    void update(std::uint32_t now);
    void draw();
    std::unique_ptr<VoiceAnalyserCommit> preparePlayback(VoicePlaybackAction action, std::string_view sampleName);
    bool takeAccessRequest();
    std::optional<SessionAuthentication> authenticate() const;
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
