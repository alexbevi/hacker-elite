// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/game_entry.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class VoiceAnalysisPage final : public PanePresentation {
  public:
    enum class Phase { Awaiting, Playing, Granted, Denied };
    // The renderer, shared services and session outlive the page and prepared playback.
    VoiceAnalysisPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                      MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                      std::uint32_t uiSeed, VoiceAnalyserClock clock = {}, const GameEntry::SelectView &select = {},
                       std::string_view operation = {});
    ~VoiceAnalysisPage() override;
    VoiceAnalysisPage(const VoiceAnalysisPage &) = delete;
    VoiceAnalysisPage &operator=(const VoiceAnalysisPage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    std::optional<std::string> takeError();
    bool current() const noexcept;
    Phase phase() const;
    std::string_view routeName() const;
    TutorialRemotePage observation() const;
    bool animating() const override;
    void update(std::uint32_t now);
    void draw() override;
    std::unique_ptr<VoiceAnalyserCommit> preparePlayback(VoicePlaybackAction action, std::string_view sampleName);
    bool takeAccessRequest();
    std::optional<SessionAuthentication> authenticate() const;
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
