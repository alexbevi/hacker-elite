// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "game/game_session.h"
#include "ui/public_server_controls.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class HostRecordPage final : public PanePresentation {
public:
    HostRecordPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, GameSession &session, HostRecordView view, std::uint32_t now);
    ~HostRecordPage() override;
    HostRecordPage(const HostRecordPage &) = delete;
    HostRecordPage &operator=(const HostRecordPage &) = delete;
    void start() noexcept;
    void update(std::uint32_t now);
    void draw() override;
    bool takeMenuRequest();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;
private:
    struct State;
    std::shared_ptr<State> _state;
};
}
