// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/quicksave_bar.h"
#include "ui/message_box.h"
#include <optional>

namespace HackerElite {
class DisavowedScreen {
public:
    enum class Kind { Disavowed, ConnectionLost, GrandTourVictory, ArcDefeat, AuthoredCampaign };
    // Shared services and renderer outlive the screen. Construction preflights
    // the delayed narrative and Return resources before terminal publication.
    DisavowedScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now,
                   std::optional<CatalogSelection> campaignNarrative = {}, Kind kind = Kind::Disavowed);
    Kind kind() const;
    ~DisavowedScreen();
    DisavowedScreen(const DisavowedScreen &) = delete;
    DisavowedScreen &operator=(const DisavowedScreen &) = delete;
    void start(std::uint32_t now) noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    bool takeReturnRequest();
    void setQuicksaves(const QuicksaveSlots &slots);
    std::optional<QuicksaveBar::RecoverySlot> takeQuicksaveRequest();
    void cancel();
    ButtonManager buttons;
    MessageBox messages;
private:
    struct State;
    std::shared_ptr<State> _state;
};
}
