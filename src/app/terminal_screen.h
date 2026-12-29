// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/form_screen.h"
#include "app/quicksave_bar.h"

namespace HackerElite {
class TerminalScreen final : public FormScreen {
public:
    enum class Kind { SavedReport, FatalEnding, GatewayLoss };
    TerminalScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, Kind kind, ViewForm::Model model);
    Kind kind() const { return _kind; }
    static ViewForm::Model report(const CatalogLoginData &shared, const SessionObituary &saved, std::uint32_t now);
    static ViewForm::Model liveEnding(const CatalogLoginData &shared, std::string operation, const SessionText *reason,
                                     bool released, std::uint32_t now);
    static bool showLiveRecovery(const ContentSet &content, std::string_view operation, bool eligible);
    void reload(const ContentSet &content, std::uint32_t now) override;
    void setLiveRecoverySlots(QuicksaveSlots slots, bool show);
    void setQuicksaves(const QuicksaveSlots &slots) { _quicksaves.setSlots(slots); }
    std::optional<QuicksaveBar::RecoverySlot> takeQuicksaveRequest() { return _quicksaves.takeRecoveryRequest(); }

private:
    void drawOverlay() override { _quicksaves.draw(); }
    Kind _kind;
    QuicksaveBar _quicksaves;
    std::optional<QuicksaveSlots> _liveRecoverySlots;
};
} // namespace HackerElite
