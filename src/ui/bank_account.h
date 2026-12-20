// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "ui/button_background.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"

namespace HackerElite {
class BankAccountPage {
public:
    // Shared services and the stable session outlive this embedded remote page.
    BankAccountPage(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                    ButtonManager &buttons, MessageBox &messages, GameSession &session, std::uint32_t now,
                    bool localized = false, ScriptCancellation cancellation = {},
                    std::optional<FinancialAccountReference> remote = {});
    ~BankAccountPage();
    BankAccountPage(const BankAccountPage &) = delete;
    BankAccountPage &operator=(const BankAccountPage &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now);
    void escape();
    bool takeMenuRequest();
    std::optional<LoanOperation> takeLoanRequest();
    std::optional<std::string> takeError();
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    void cancel();

private:
    friend class Desktop;
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    friend class BankAccountView;
    struct State;
    std::shared_ptr<State> _state;
};
class BankAccountView {
public:
    BankAccountView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    // Paint only the remote page; Desktop services shared input and overlays.
    void draw(const BankAccountPage &page);

private:
    SDL_Renderer *_renderer;
    RemoteTextPainter _text;
    ButtonBackgrounds _backgrounds;
    TextRenderer _legacy;
    Rgb _foreground;
};
} // namespace HackerElite
