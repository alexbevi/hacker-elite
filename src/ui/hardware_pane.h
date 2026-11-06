// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/gateway_definitions.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"

namespace HackerElite {
enum class HardwareAction { Close, Layout };
class HardwarePane {
public:
    // ICU data, definition, session, content, fonts, controls and dialogs outlive this pane.
    HardwarePane(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                 ButtonManager &buttons, MessageBox &messages, GameSession &session,
                 const GatewayDefinition &definition, std::uint32_t now, bool forceLocalized = false,
                 ScriptCancellation cancellation = {});
    ~HardwarePane();
    HardwarePane(const HardwarePane &) = delete;
    HardwarePane &operator=(const HardwarePane &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    // Caption animation follows the UI clock, including while game time is paused.
    void update(std::uint32_t now);
    std::optional<HardwareAction> takeRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    friend class HardwarePaneView;
    std::vector<std::shared_ptr<Button>> registrations() const;
    struct State;
    std::shared_ptr<State> _state;
};
class HardwarePaneView {
public:
    HardwarePaneView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const HardwarePane &pane);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    Rgb _border;
};
} // namespace HackerElite
