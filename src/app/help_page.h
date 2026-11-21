// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_command.h"
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class HelpPage {
  public:
    enum class Kind { Root, Menu, Document };
    // Shared services, renderer and session outlive this embedded page tree.
    HelpPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
             GameSession &session, std::uint32_t now);
    ~HelpPage();
    HelpPage(const HelpPage &) = delete;
    HelpPage &operator=(const HelpPage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    Kind kind() const;
    bool takeMenuRequest();
    std::optional<PreparedSessionCommand> takeMailRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
