// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/game_entry.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/message_box.h"

namespace HackerElite {
class CompanyContactPage final : public RemotePageInput {
public:
    struct Request { std::optional<CompanyContactRole> add; };
    struct AddButtons { std::array<bool, 2> visible; };
    // Shared services, renderer and session outlive this embedded page.
    CompanyContactPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, const GameSession &session, const SessionState &snapshot, std::uint32_t now,
        std::optional<AddButtons> retainedButtons, std::string_view operation, const GameEntry::SelectView &select);
    ~CompanyContactPage() override;
    CompanyContactPage(const CompanyContactPage &) = delete;
    CompanyContactPage &operator=(const CompanyContactPage &) = delete;
    void start() noexcept;
    bool current() const;
    std::string_view routeName() const;
    TutorialRemotePage observation() const;
    void reload(const ContentSet &content, std::uint32_t now);
    bool animating() const override;
    std::optional<std::string> takeError();
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    std::optional<Request> takeRequest();
    const CompanyContacts &contacts() const;
    AddButtons afterAdding(CompanyContactRole role) const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    void showError(std::uint32_t now);
private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
