// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "app/quicksave_bar.h"
#include "ui/message_box.h"

namespace HackerElite {
class ObituaryScreen {
  public:
    // Renderer and shared services outlive the screen. The report is copied.
    ObituaryScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const SessionObituary &obituary,
                   std::uint32_t now);
    ~ObituaryScreen();
    ObituaryScreen(const ObituaryScreen &) = delete;
    ObituaryScreen &operator=(const ObituaryScreen &) = delete;
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    bool takeMakersRequest();
    void setQuicksaves(const QuicksaveSlots &slots);
    std::optional<QuicksaveBar::RecoverySlot> takeQuicksaveRequest();
    ButtonManager buttons;
    MessageBox messages;

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
