// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "game/tutorial_progression.h"
#include "ui/image_texture.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
enum class RemoteComputerKind {
    Uplink,
    TestMachine,
    CompanyInternal,
    Mainframe,
    LanMainServer,
    FileServer,
    PlotPersonal,
    Academic,
    SocialSecurity,
    Criminal,
    Bank,
    StockMarket
};
std::string_view remoteSiteKey(RemoteComputerKind kind);
inline std::string remoteSiteName(RemoteComputerKind kind) {
    return std::string(remoteSiteKey(kind));
}
std::string remoteTitleArgument(RemoteComputerKind kind, const SessionState &world, std::string_view address);
std::optional<RemoteComputerKind> remoteComputerKind(const ContentSet &content, const SessionState &state, std::string_view address);
std::optional<RemoteComputerKind> connectedRemoteComputerKind(const ContentSet &content, const GameSession &session,
                                                              const SessionState &state);
class RemoteComputerPage final : public PanePresentation {
  public:
    enum class Entry { UserId, Welcome };
    struct Screen {
        static Screen connect(const ContentSet &content, const GameSession &session, const SessionState &snapshot, std::string_view operation);
        static Screen login(const ContentSet &content, const GameSession &session, const SessionState &snapshot);
        Entry entry;
        RemoteComputerKind kind;
        std::string operation;

      private:
        Screen(Entry role, RemoteComputerKind site, std::string operation);
    };
    // Shared services, renderer and stable session outlive this embedded page.
    RemoteComputerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                       Screen screen,
                       const ContentSet *views = nullptr);
    ~RemoteComputerPage() override;
    RemoteComputerPage(const RemoteComputerPage &) = delete;
    RemoteComputerPage &operator=(const RemoteComputerPage &) = delete;
    void start() noexcept;
    bool isUserId() const;
    bool isWelcome() const;
    TutorialRemotePage observation() const;
    std::string_view routeName() const;
    void reload(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    void invalidCredentials(std::uint32_t now);
    std::optional<AgentRegistration> takeCredentials();
    std::optional<std::string> takeUserIdRequest();
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
