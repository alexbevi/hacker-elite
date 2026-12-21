// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "resources/resources.h"
#include "ui/image_texture.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
enum class BankAction { Account, Statement, Transfer, LoansUnavailable, Leave, ReturnToMenu, Borrow, Repay };
using BankMenuImages = std::array<std::shared_ptr<const Image>, 3>;
struct BankMenuAccess {
    std::array<bool, 5> permitted{true, true, true, true, true};
    std::function<bool()> current;
};
class BankMenu {
public:
    // Shared services and resources outlive this embedded remote page.
    BankMenu(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
             ButtonManager &buttons, MessageBox &messages, const Resources &resources,
             const SessionText &bankOwner, std::uint32_t now, bool localized = false,
             std::shared_ptr<const BankMenuImages> images = {}, ScriptCancellation cancellation = {},
             BankMenuAccess access = {});
    ~BankMenu();
    BankMenu(const BankMenu &) = delete;
    BankMenu &operator=(const BankMenu &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now);
    bool animating() const;
    std::optional<BankAction> takeRequest();
    std::optional<std::string> takeError();
    const std::vector<std::shared_ptr<Button>> &registrations() const;
    std::shared_ptr<const BankMenuImages> images() const;
    void cancel();

private:
    friend class Desktop;
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now);
    friend class BankMenuView;
    struct State;
    std::shared_ptr<State> _state;
};
class BankMenuView {
public:
    BankMenuView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const BankMenu &menu);
    // Paint the remote page without clearing the Desktop or servicing shared overlays.
    void draw(const BankMenu &menu);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    RemoteTextPainter _text;
    std::array<std::unique_ptr<ImageTexture>, 3> _icons;
    std::unique_ptr<ImageTexture> _dimmed;
};
} // namespace HackerElite
