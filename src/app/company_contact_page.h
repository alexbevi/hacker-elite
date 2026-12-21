// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"

namespace HackerElite {
class CompanyContactPage {
public:
    enum class Request { Back, DirectorPhone, AdministratorPhone };
    struct AddButtons { std::array<bool, 2> visible; };
    // Shared services, renderer and session outlive this embedded page.
    CompanyContactPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, const GameSession &session, const SessionState &snapshot, std::uint32_t now,
        std::optional<AddButtons> retainedButtons = {});
    ~CompanyContactPage();
    CompanyContactPage(const CompanyContactPage &) = delete;
    CompanyContactPage &operator=(const CompanyContactPage &) = delete;
    void start() noexcept;
    bool current() const;
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    std::optional<Request> takeRequest();
    const CompanyContacts &contacts() const;
    AddButtons afterAdding(CompanyContactRole role) const;
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    void showError(std::uint32_t now);
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
