// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/cypher_grid.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
struct HighSecurityStatus {
    std::vector<SessionSecurityChallenge> requirements;
    std::vector<bool> satisfied;
    std::vector<RemoteText> captions;
    std::vector<std::string> buttonCaptions;
};
class HighSecurityPage final : public PanePresentation {
  public:
    enum class Kind { Parent, Cypher, AdministrationCypher };
    enum class Request { Password, Cypher, Proceed, Target, Voice };
    HighSecurityPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, GameSession &session, const SessionState &snapshot, Kind kind,
                     std::uint32_t now, std::uint32_t uiSeed, CypherGrid::Clock clock = {});
    ~HighSecurityPage() override;
    HighSecurityPage(const HighSecurityPage &) = delete;
    HighSecurityPage &operator=(const HighSecurityPage &) = delete;
    void start() noexcept;
    Kind kind() const;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<Request> takeRequest();
    std::shared_ptr<HighSecurityPresentation> presentation() const;
    std::shared_ptr<DecypherGrid> decypherGrid() const;
    std::optional<SessionAuthentication> authenticateCypher();
    // C++ tool mechanism only; clicking the grid never locks cells.
    void lockCypher(unsigned count);
    unsigned unlocked() const;
    HighSecurityStatus prepareStatus(const SessionState &snapshot) const;
    void publishStatus(HighSecurityStatus status) noexcept;
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
