// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "content/view_route.h"
#include "game/game_session.h"
#include "game/tutorial_progression.h"
#include "ui/message_box.h"

namespace HackerElite {
enum class ConsoleNavigation { Menu, Disconnect };
class ConsolePage final : public RemotePageInput {
public:
    static std::string_view operation() { return remoteOperationName(RemoteOperation::OpenConsole); }
    // Shared services, renderer and session outlive this embedded page.
    ConsolePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                MessageBox &messages, GameSession &session, std::uint32_t now,
                const ContentSet &views, ViewRoute route, const RetainedLanMenuChoice *choice = nullptr);
    ~ConsolePage() override;
    ConsolePage(const ConsolePage &) = delete;
    ConsolePage &operator=(const ConsolePage &) = delete;
    void start() noexcept;
    void reload(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    TutorialRemotePage observation() const;
    std::optional<ConsoleNavigation> takeRequest();
    std::optional<SessionConsoleChange> takeDisconnection();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
