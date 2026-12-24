// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/form_screen.h"
#include "app/quicksave_bar.h"

namespace HackerElite {
class TerminalScreen final : public FormScreen {
public:
    TerminalScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, ViewForm::Model model);
    static ViewForm::Model report(const CatalogLoginData &shared, const SessionObituary &saved, std::uint32_t now);
    static ViewForm::Model ending(const CatalogLoginData &shared, const SessionText &reason, bool released,
                                  std::uint32_t now);
    static ViewForm::Model gatewayLoss(std::uint32_t now);
    void reload(const ContentSet &content, std::uint32_t now) override;
    void setQuicksaves(const QuicksaveSlots &slots) { _quicksaves.setSlots(slots); }
    std::optional<QuicksaveBar::RecoverySlot> takeQuicksaveRequest() { return _quicksaves.takeRecoveryRequest(); }

private:
    void drawOverlay() override { _quicksaves.draw(); }
    QuicksaveBar _quicksaves;
};
} // namespace HackerElite
