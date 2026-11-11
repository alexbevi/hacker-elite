// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/image_texture.h"

namespace HackerElite {
inline constexpr std::array internalServicesOperations{
    RemoteOperation::ReadNews,         RemoteOperation::ListMissions,    RemoteOperation::PurchaseSoftware,
    RemoteOperation::PurchaseHardware, RemoteOperation::ExchangeGateway, RemoteOperation::ReadRankings,
    RemoteOperation::ReadHelp,         RemoteOperation::AdministerHost};
struct InternalMenuAccess {
    RemotePrincipal principal;
    std::array<bool, internalServicesOperations.size()> permitted;
};
class InternalServicesPage {
  public:
    // Embedded remote page. Shared services, renderer and stable session outlive it.
    // No access means UserID; menu access is preflight data, never an active grant.
    InternalServicesPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, const SessionState &snapshot, std::uint32_t now,
                         std::optional<InternalMenuAccess> access = {});
    ~InternalServicesPage();
    InternalServicesPage(const InternalServicesPage &) = delete;
    InternalServicesPage &operator=(const InternalServicesPage &) = delete;
    void start() noexcept;
    bool isUserId() const;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    void invalidCredentials(std::uint32_t now);
    std::optional<AgentRegistration> takeCredentials();
    std::optional<RemoteOperation> takeRequest();
    std::optional<std::string> takeError();
    const std::vector<std::shared_ptr<Button>> &registrations() const;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
