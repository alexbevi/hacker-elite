// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
enum class ConsoleNavigation { Menu, Disconnect };
class ConsolePage final : public PanePresentation {
public:
    // Shared services, renderer and session outlive this embedded page.
    ConsolePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                MessageBox &messages, GameSession &session, std::uint32_t now,
                const RetainedLanMenuChoice *choice = nullptr);
    ~ConsolePage() override;
    ConsolePage(const ConsolePage &) = delete;
    ConsolePage &operator=(const ConsolePage &) = delete;
    void start() noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<ConsoleNavigation> takeRequest();
    std::optional<SessionConsoleChange> takeDisconnection();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
