// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class FileServerPage {
  public:
    // Shared services, renderer and session outlive this embedded page.
    // Pending authentication is borrowed during construction only. Until start,
    // drawing preflights presentation; callbacks still require the committed grant.
    FileServerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   GameSession &session, std::uint32_t now, const SessionAuthentication *pending = nullptr);
    ~FileServerPage();
    FileServerPage(const FileServerPage &) = delete;
    FileServerPage &operator=(const FileServerPage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(std::string_view address, const FileBank &preview, const std::function<void()> &publish);
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
