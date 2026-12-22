// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class MissionBoardPage final : public RemotePageInput {
  public:
    // Shared services, renderer and stable session outlive this embedded page.
    MissionBoardPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, std::uint32_t now);
    ~MissionBoardPage() override;
    MissionBoardPage(const MissionBoardPage &) = delete;
    MissionBoardPage &operator=(const MissionBoardPage &) = delete;
    void start() noexcept;
    // Observe scrollbar grabs before Desktop dispatches shared controls once.
    // True consumes Escape, which requests return to the current host's menu.
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    bool takeMenuRequest();
    std::optional<std::uint32_t> takeAcceptRequest();
    std::optional<std::uint32_t> takeContactRequest();
    void showContactOutcome(MissionContactOutcome outcome);
    // Invokes publication only after preparing the board's replacement view.
    void accept(std::uint32_t id, const std::function<void(SessionMissionAdmission &)> &publish);
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
