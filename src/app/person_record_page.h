// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/remote_page_input.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"

namespace HackerElite {
enum class PersonRecordKind { Academic, SocialSecurity };
class PersonRecordPage final : public RemotePageInput {
  public:
    // Shared services/session and the Desktop's retained scan clock outlive this page.
    PersonRecordPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                 GameSession &session, PersonRecordKind kind, std::uint32_t now, std::uint32_t &scanTick);
    ~PersonRecordPage() override;
    PersonRecordPage(const PersonRecordPage &) = delete;
    PersonRecordPage &operator=(const PersonRecordPage &) = delete;
    void start() noexcept;
    PersonRecordKind kind() const;
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
