// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/game_entry.h"
#include "game/game_session.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class Button;
class ButtonManager;
class MessageBox;
class PasswordScreenPage final : public PanePresentation {
public:
    enum class Source { Current, Direct, LanLogServer };
    struct PreparedModem { const LanNode &node; };
    using Entry = std::variant<Source, PreparedModem>;
    // Shared services, renderer and stable session outlive this embedded page.
    PasswordScreenPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                       Entry entry = Source::Current, const GameEntry::SelectView &select = {},
                       std::string_view operation = {});
    ~PasswordScreenPage() override;
    PasswordScreenPage(const PasswordScreenPage &) = delete;
    PasswordScreenPage &operator=(const PasswordScreenPage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    std::string_view routeName() const;
    TutorialRemotePage observation() const;
    bool current() const noexcept;
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<std::string> takeAttempt();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
