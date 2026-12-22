// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class CriminalRecordPage final : public PanePresentation {
  public:
    // Services/session outlive this page; its native scan clock starts at zero.
    CriminalRecordPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, std::uint32_t now);
    ~CriminalRecordPage() override;
    CriminalRecordPage(const CriminalRecordPage &) = delete;
    CriminalRecordPage &operator=(const CriminalRecordPage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    bool takeMenuRequest();
    bool takeTaskRevealRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
