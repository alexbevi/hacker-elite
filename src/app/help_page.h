// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_command.h"
#include "app/view_source.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
class HelpPage final : public RemotePageInput {
  public:
    static constexpr std::string_view target = "hacker-elite:help";
    enum class Kind { Root, Menu, Document };
    // Shared services, renderer and session outlive this embedded page tree.
    HelpPage(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
             GameSession &session, std::uint32_t now);
    ~HelpPage() override;
    HelpPage(const HelpPage &) = delete;
    HelpPage &operator=(const HelpPage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    Kind kind() const;
    bool takeMenuRequest();
    std::optional<PreparedSessionCommand> takeMailRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
