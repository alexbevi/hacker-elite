// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/form_screen.h"
#include "app/quicksave_bar.h"

namespace HackerElite {
class ObituaryScreen final : public FormScreen {
public:
    ObituaryScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const SessionObituary &obituary,
                   std::uint32_t now);
    void setQuicksaves(const QuicksaveSlots &slots) { _quicksaves.setSlots(slots); }
    std::optional<QuicksaveBar::RecoverySlot> takeQuicksaveRequest() { return _quicksaves.takeRecoveryRequest(); }

private:
    void drawOverlay() override { _quicksaves.draw(); }
    QuicksaveBar _quicksaves;
};
} // namespace HackerElite
