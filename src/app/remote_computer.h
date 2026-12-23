// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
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
std::string remoteSiteName(RemoteComputerKind kind);
std::optional<RemoteComputerKind> remoteComputerKind(const SessionState &state, std::string_view address);
std::optional<RemoteComputerKind> connectedRemoteComputerKind(const GameSession &session, const SessionState &state);
std::span<const RemoteOperation> remoteComputerOperations(RemoteComputerKind kind, bool versionReportAvailable);
std::span<const RemoteOperation> remoteAdministrationOperations(RemoteComputerKind kind);
struct RemoteMenuAccess {
    std::optional<RemotePrincipal> principal;
    std::vector<bool> permitted;
    std::optional<std::uint64_t> grantEpoch{};
};
class RemoteComputerPage final : public PanePresentation {
  public:
    enum class Entry { UserId, Welcome, Administration, CampaignVersions, Security, Rankings };
    struct Report {
        struct Version {
            SessionText label;
            std::optional<float> value;
        };
        using Versions = std::vector<Version>;
        std::variant<AgentRankings, Versions> rows;
    };
    static constexpr std::string_view menuTarget = "hacker-elite:remote-menu";
    static bool isReportEntry(Entry entry);
    static std::string_view targetFor(Entry entry, bool hasAccess);
    // Shared services, renderer and stable session outlive this embedded page.
    // Menu access is presentation preflight data, never an active grant.
    RemoteComputerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                       std::optional<RemoteMenuAccess> access = {}, Entry entry = Entry::UserId,
                       std::optional<Report> report = {}, const ContentSet *views = nullptr);
    ~RemoteComputerPage() override;
    RemoteComputerPage(const RemoteComputerPage &) = delete;
    RemoteComputerPage &operator=(const RemoteComputerPage &) = delete;
    void start() noexcept;
    bool isUserId() const;
    bool isWelcome() const;
    bool isAdministration() const;
    bool isMainMenu() const;
    bool isSecurity() const;
    bool isReport() const;
    std::string_view viewTarget() const;
    void reloadView(const ContentSet &content, std::uint32_t now);
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    void invalidCredentials(std::uint32_t now);
    std::optional<AgentRegistration> takeCredentials();
    std::optional<RemoteOperation> takeRequest();
    std::optional<RetainedLanMenuChoice> retainedChoice(RemoteOperation operation) const;
    bool takeUserIdRequest();
    bool takeMainMenuRequest();
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
