// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;
class PasswordScreenPage {
public:
    enum class Entry { Current, LanReset, Direct, RetainedLanLog };
    // Shared services, renderer and stable session outlive this embedded page.
    PasswordScreenPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                       Entry entry = Entry::Current);
    ~PasswordScreenPage();
    PasswordScreenPage(const PasswordScreenPage &) = delete;
    PasswordScreenPage &operator=(const PasswordScreenPage &) = delete;
    void start() noexcept;
    bool current() const noexcept;
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    std::optional<std::string> takeAttempt();
    std::optional<std::string> takeError();
    const std::vector<std::shared_ptr<Button>> &registrations() const;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
