// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"

namespace HackerElite {
enum class FinanceAction { Close, Account };
struct FinanceRequest {
    FinanceAction action;
    std::optional<FinancialAccountReference> account;
};
class FinancePane {
public:
    // Session, content, fonts and shared controls/dialogs outlive this local pane.
    FinancePane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                ButtonManager &buttons, MessageBox &messages, const GameSession &session, bool forceLocalized = false,
                ScriptCancellation cancellation = {});
    ~FinancePane();
    FinancePane(const FinancePane &) = delete;
    FinancePane &operator=(const FinancePane &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // The Desktop gates polling on positive game speed and services shared input/overlays.
    void update(std::uint32_t now);
    std::optional<FinanceRequest> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::vector<std::shared_ptr<Button>> registrations() const;
    friend class FinancePaneView;
    struct State;
    std::shared_ptr<State> _state;
};
class FinancePaneView {
public:
    FinancePaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    // Paint only the local panel; preserve the caller's clip and the surrounding Desktop.
    void draw(const FinancePane &pane);

private:
    friend class Desktop;
    // Validate/render a future account without changing the native polling clock.
    void preflight(const FinancePane &pane, const SessionState &model);
    void draw(const FinancePane &pane, const SessionState &model);
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    ButtonBackgrounds _backgrounds;
    TextRenderer _legacy, _shaped;
    ImageTexture _selected;
    Rgb _text, _border, _title, _background;
};
} // namespace HackerElite
