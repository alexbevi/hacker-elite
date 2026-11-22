// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"

namespace HackerElite {
enum class PublicServiceKind { InterNic, Bank, Company, LanRouter, AccessTerminal, StockMarket, FixedNotice, Introversion };
std::optional<PublicServiceKind> publicServiceKind(const SessionState &state, std::string_view address);
enum class PublicServiceRequest { Menu, Browse, About, Manage, Password, Logs, Records, Unavailable, Administration, LanAuthenticate, LanNodePassword, LanResume,
                                  LanEnableLocks, LanDisableLocks, LanEnableBridge, LanDisableBridge, StockLogin, StockRegister, ProjectTopic };
class PublicServicePage {
public:
    enum class Entry { Initial, Menu, Administration };
    struct AdministrationAccess { RemotePrincipal principal; bool logsPermitted = false, recordsPermitted = false; };
    struct ProjectAccess { RemotePrincipal principal; bool topicsPermitted; std::string topic; };
    inline static constexpr std::array projectTopics{"overview", "review", "field-teams", "network", "multiplayer", "other"};
    // Shared services, renderer and stable session outlive this embedded page.
    PublicServicePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                      MessageBox &messages, GameSession &session, const SessionState &snapshot,
                      std::uint32_t now, Entry entry = Entry::Initial,
                      std::optional<AdministrationAccess> access = {}, std::optional<ProjectAccess> project = {});
    ~PublicServicePage();
    PublicServicePage(const PublicServicePage &) = delete;
    PublicServicePage &operator=(const PublicServicePage &) = delete;
    void start() noexcept;
    PublicServiceKind kind() const;
    bool currentLan() const;
    void parkLan(bool keepViewOpen = false);
    void resumeLan();
    void openLanView();
    void resetLanView();
    bool isWelcome() const;
    bool isAdministration() const;
    bool isProjectTopic() const;
    std::string_view requestedProjectTopic() const;
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    void setEventTime(std::uint32_t now) noexcept;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    std::optional<PublicServiceRequest> takeRequest();
    std::optional<std::string> takeError();
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    const std::vector<std::shared_ptr<Button>> &registrations() const;
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
