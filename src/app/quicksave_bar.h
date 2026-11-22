// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/catalog_login_options.h"
#include "ui/button_background.h"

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
    std::optional<unsigned> takeRequest();
    std::optional<RecoverySlot> takeRecoveryRequest();
    void draw();

private:
    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    Placement _placement;
    ButtonBackgrounds _backgrounds;
    std::array<std::shared_ptr<Button>, QuicksaveSlots{}.size()> _controls;
    QuicksaveSlots _slots{};
    std::optional<unsigned> _request;
};
}
