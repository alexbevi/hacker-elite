// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class MissionContactPage final : public PanePresentation {
  public:
    // Services and session outlive the page. Construction preflights a pending
    // start; start() follows runtime publication and captures its epoch.
    MissionContactPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, std::uint32_t id,
                       MissionContactOutcome eligibility, std::uint32_t now);
    ~MissionContactPage() override;
    MissionContactPage(const MissionContactPage &) = delete;
    MissionContactPage &operator=(const MissionContactPage &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<MissionContactQuestion> takeQuestionRequest();
    // Queue/text preflight precedes publication. Terminal outcomes are handled
    // by Desktop's replacement of this page with the mission board.
    void answer(MissionContactQuestion question, SessionContactChange &change,
                const std::function<void()> &publish);
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
