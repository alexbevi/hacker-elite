// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "ui/button_manager.h"
#include <functional>

namespace HackerElite {
class MessageBox;
class QuicksaveBar {
public:
    enum class Placement { Desktop, Recovery };
    struct RecoverySlot {
        unsigned slot;
        QuicksaveInfo info;
    };
    QuicksaveBar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                 MessageBox &messages, Placement placement);
    ~QuicksaveBar();
    QuicksaveBar(const QuicksaveBar &) = delete;
    QuicksaveBar &operator=(const QuicksaveBar &) = delete;
    void setSlots(const QuicksaveSlots &slots);
    void reload(const ContentSet &content, std::uint32_t now, const std::function<void()> &reloadPage);
    std::optional<unsigned> takeRequest();
    std::optional<RecoverySlot> takeRecoveryRequest();
    void draw();

private:
    struct Display;
    void replace(const ContentSet &content, const QuicksaveSlots &slots, std::uint32_t now,
                 const std::function<void()> &reloadPage = {});
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Placement _placement;
    std::shared_ptr<Display> _display;
};
}
